/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Properties of grids and transforms.
 *
 * Their values are lists of any length. They are checked here, and kept as
 * text in the style. The layout reads the text again.
 */

#include <math.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/colour.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"
#include "parse/properties/value_text.h"

/** What a number stands for */
enum kind {
	KIND_NONE = 0,
	KIND_NUMBER = 1 << 0,
	KIND_LENGTH = 1 << 1,
	KIND_PERCENT = 1 << 2,
	KIND_FLEX = 1 << 3,
	KIND_ANGLE = 1 << 4,
	KIND_LP = KIND_LENGTH | KIND_PERCENT
};

/** What a track size may be */
enum track_kind {
	TRACK_BAD,
	TRACK_FIXED,
	TRACK_ANY
};

/** Keywords that are written in small letters */
static const char *const keywords[] = {
	"none", "auto", "min-content", "max-content", "span", "row", "column",
	"dense", "left", "right", "top", "bottom", "center", "auto-fill",
	"auto-fit", "x", "y", "z", "auto-flow", "initial", "inherit", "unset",
	"revert", "default", "subgrid", "masonry"
};

/** Units and what they measure */
static const struct {
	const char *name;
	enum kind kind;
} units[] = {
	{ "px", KIND_LENGTH }, { "em", KIND_LENGTH }, { "rem", KIND_LENGTH },
	{ "%", KIND_PERCENT }, { "fr", KIND_FLEX }, { "vw", KIND_LENGTH },
	{ "vh", KIND_LENGTH }, { "vmin", KIND_LENGTH },
	{ "vmax", KIND_LENGTH }, { "vi", KIND_LENGTH }, { "vb", KIND_LENGTH },
	{ "ex", KIND_LENGTH }, { "ch", KIND_LENGTH }, { "lh", KIND_LENGTH },
	{ "rlh", KIND_LENGTH }, { "cap", KIND_LENGTH }, { "ic", KIND_LENGTH },
	{ "rex", KIND_LENGTH }, { "rch", KIND_LENGTH },
	{ "rcap", KIND_LENGTH }, { "ric", KIND_LENGTH },
	{ "in", KIND_LENGTH }, { "cm", KIND_LENGTH }, { "mm", KIND_LENGTH },
	{ "q", KIND_LENGTH }, { "pt", KIND_LENGTH }, { "pc", KIND_LENGTH },
	{ "cqw", KIND_LENGTH }, { "cqh", KIND_LENGTH }, { "cqi", KIND_LENGTH },
	{ "cqb", KIND_LENGTH }, { "cqmin", KIND_LENGTH },
	{ "cqmax", KIND_LENGTH }, { "rlh", KIND_LENGTH },
	{ "deg", KIND_ANGLE }, { "grad", KIND_ANGLE }, { "rad", KIND_ANGLE },
	{ "turn", KIND_ANGLE }
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

/* exported function documented in value_text.h */
void css__text_add(struct text *t, const char *s, size_t length)
{
	char *data;

	if (t->failed)
		return;
	if (t->length + length + 1 > t->size) {
		data = realloc(t->data, (t->length + length + 1) * 2);
		if (data == NULL) {
			t->failed = true;
			return;
		}
		t->data = data;
		t->size = (t->length + length + 1) * 2;
	}
	memcpy(t->data + t->length, s, length);
	t->length += length;
	t->data[t->length] = '\0';
}

/** Add a string to a text. */
static void put(struct text *t, const char *s)
{
	css__text_add(t, s, strlen(s));
}

/** Add a string to a list of words, with a space before it if needed. */
static void put_word(struct text *t, const char *s)
{
	if (t->length > 0 && strchr(" ([", t->data[t->length - 1]) == NULL)
		put(t, " ");
	put(t, s);
}

/** Whether a character can be in an identifier. */
static bool is_name(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
			(c >= '0' && c <= '9') || c == '-' || c == '_' ||
			(c & 0x80) != 0;
}

/** Whether a character is a digit. */
static bool is_digit(char c)
{
	return c >= '0' && c <= '9';
}

/* exported function documented in value_text.h */
bool css__text_end(const char **from, const char *end)
{
	while (*from < end && (**from == ' ' || **from == '\t' ||
			**from == '\n' || **from == '\r' || **from == '\f'))
		(*from)++;
	return *from == end;
}

/** Read one character that is not part of a word. */
static bool take(const char **from, const char *end, char c)
{
	if (css__text_end(from, end) || **from != c)
		return false;
	(*from)++;
	return true;
}

/* exported function documented in value_text.h */
bool css__text_word(const char **from, const char *end, char word[64])
{
	const char *p = *from;
	size_t length = 0, i;

	if (css__text_end(&p, end) || is_name(*p) == false || is_digit(*p) ||
			(*p == '-' && (p + 1 == end || is_digit(p[1]) ||
			is_name(p[1]) == false)))
		return false;
	for (; p < end && is_name(*p); p++)
		if (length < 63)
			word[length++] = *p;
	word[length] = '\0';
	if (p < end && *p == '(')
		return false;
	for (i = 0; i < COUNT(keywords); i++)
		if (strcasecmp(word, keywords[i]) == 0)
			strcpy(word, keywords[i]);
	*from = p;
	return true;
}

/** Read a keyword if it is the next word. */
static bool take_word(const char **from, const char *end, const char *wanted)
{
	const char *p = *from;
	char word[64];

	if (css__text_word(&p, end, word) == false ||
			strcasecmp(word, wanted) != 0)
		return false;
	*from = p;
	return true;
}

/** Read the name of a function and its bracket. */
static bool take_function(const char **from, const char *end, char name[64])
{
	const char *p = *from;
	size_t length = 0;

	if (css__text_end(&p, end))
		return false;
	for (; p < end && is_name(*p) && length < 63; p++)
		name[length++] = *p >= 'A' && *p <= 'Z' ? *p + 32 : *p;
	name[length] = '\0';
	if (length == 0 || p == end || *p != '(')
		return false;
	*from = p + 1;
	return true;
}

/** Whether a word can not be the name of a line. */
static bool is_reserved(const char *word)
{
	static const char *const reserved[] = { "auto", "span", "initial",
		"inherit", "unset", "revert", "default", "revert-layer" };
	size_t i;

	for (i = 0; i < COUNT(reserved); i++)
		if (strcasecmp(word, reserved[i]) == 0)
			return true;
	return false;
}

/** Write a number in its shortest form. */
static void put_number(struct text *out, double value, const char *unit)
{
	char s[48];
	size_t length;

	snprintf(s, sizeof(s), "%.6f", value);
	length = strlen(s);
	while (s[length - 1] == '0')
		length--;
	if (s[length - 1] == '.')
		length--;
	s[length] = '\0';
	put_word(out, strcmp(s, "-0") == 0 ? "0" : s);
	put(out, unit);
}

/** Write the result of an expression as calc(). */
static void put_math(struct text *out, double value, enum unit type)
{
	const char *unit = type == UNIT_PX ? "px" : type == UNIT_DEG ? "deg" :
			type == UNIT_MS ? "s" : type == UNIT_HZ ? "hz" :
			type == UNIT_DPI ? "dppx" : "";

	if (type == UNIT_MS)
		value /= 1000;
	if (type == UNIT_DPI)
		value /= 96;
	put_word(out, "calc(");
	if (isfinite(value)) {
		put_number(out, value, unit);
	} else {
		put(out, isnan(value) ? "NaN" : value < 0 ? "-infinity" :
				"infinity");
		if (*unit != '\0') {
			put(out, " * 1");
			put(out, unit);
		}
	}
	put(out, ")");
}

/** Find what a function like calc() gives, or KIND_NONE if it is wrong. */
static enum kind math(const char **from, const char *end, struct text *out);

/** Read the sum in a function like calc(). */
static enum kind math_sum(const char **from, const char *end, struct text *out);

/** Whether the text continues with a digit. */
static bool starts_number(const char *p, const char *end)
{
	if (p < end && (*p == '+' || *p == '-'))
		p++;
	if (p < end && *p == '.')
		p++;
	return p < end && is_digit(*p);
}

/**
 * Read a number with its unit.
 *
 * \param from   Updated to the end of the number
 * \param end    End of the text
 * \param value  Updated to the number
 * \param unit   Updated to the unit in small letters
 * \return what it is, KIND_NONE if it is wrong
 */
static enum kind number(const char **from, const char *end, double *value,
		char unit[8])
{
	const char *p = *from;
	char s[48];
	size_t length = 0, i;

	if (css__text_end(&p, end) || starts_number(p, end) == false)
		return KIND_NONE;
	if (*p == '+' || *p == '-')
		s[length++] = *p++;
	while (p < end && (is_digit(*p) || (*p == '.' &&
			memchr(s, '.', length) == NULL && p + 1 < end &&
			is_digit(p[1])))) {
		if (length < sizeof(s) - 8)
			s[length++] = *p;
		p++;
	}
	if (p < end && (*p == 'e' || *p == 'E') && starts_number(p + 1, end) &&
			p[1] != '.') {
		s[length++] = *p++;
		s[length++] = *p++;
		while (p < end && is_digit(*p)) {
			if (length < sizeof(s) - 1)
				s[length++] = *p;
			p++;
		}
	}
	s[length] = '\0';
	*value = strtod(s, NULL);
	length = 0;
	if (p < end && *p == '%')
		unit[length++] = *p++;
	else
		for (; p < end && is_name(*p) && length < 7; p++)
			unit[length++] = *p >= 'A' && *p <= 'Z' ?
					*p + 32 : *p;
	unit[length] = '\0';
	*from = p;
	if (length == 0)
		return KIND_NUMBER;
	for (i = 0; i < COUNT(units); i++)
		if (strcmp(unit, units[i].name) == 0)
			return units[i].kind;
	return KIND_NONE;
}

/** Read one value in a function like calc(). */
static enum kind math_value(const char **from, const char *end,
		struct text *out)
{
	double value;
	char unit[8];
	enum kind kind;

	if (take(from, end, '(')) {
		put_word(out, "(");
		kind = math_sum(from, end, out);
		put(out, ")");
		return take(from, end, ')') ? kind : KIND_NONE;
	}
	if (css__text_end(from, end) == false && starts_number(*from, end)) {
		kind = number(from, end, &value, unit);
		put_number(out, value, unit);
		return kind;
	}
	return math(from, end, out);
}

/** Read a product in a function like calc(). */
static enum kind math_product(const char **from, const char *end,
		struct text *out)
{
	enum kind kind = math_value(from, end, out), next;

	while (kind != KIND_NONE && css__text_end(from, end) == false &&
			(**from == '*' || **from == '/')) {
		bool times = *(*from)++ == '*';

		put(out, times ? " *" : " /");
		next = math_value(from, end, out);
		if (next == KIND_NONE || (times == false &&
				next != KIND_NUMBER) || (kind != KIND_NUMBER &&
				next != KIND_NUMBER))
			return KIND_NONE;
		if (kind == KIND_NUMBER)
			kind = next;
	}
	return kind;
}

/* documented above */
static enum kind math_sum(const char **from, const char *end, struct text *out)
{
	enum kind kind = math_product(from, end, out), next;

	while (kind != KIND_NONE && css__text_end(from, end) == false &&
			(**from == '+' || **from == '-')) {
		put(out, *(*from)++ == '+' ? " +" : " -");
		next = math_product(from, end, out);
		if (next == KIND_NONE || (next != kind &&
				((next | kind) & ~KIND_LP) != 0))
			return KIND_NONE;
		kind |= next;
	}
	return kind;
}

/* documented above */
static enum kind math(const char **from, const char *end, struct text *out)
{
	char name[64];
	enum kind kind = KIND_NONE, next;
	const char *start = *from;
	double value;
	enum unit type;
	int count = 0;

	if (css__text_end(&start, end) == false && css__math_text(&start, end,
			&value, &type)) {
		*from = start;
		put_math(out, value, type);
		return type == UNIT_PX ? KIND_LENGTH : type == UNIT_DEG ?
				KIND_ANGLE : type == UNIT_CALC_NUMBER ?
				KIND_NUMBER : KIND_NONE;
	}
	if (take_function(from, end, name) == false ||
			(strcmp(name, "calc") != 0 && strcmp(name, "min") != 0 &&
			strcmp(name, "max") != 0 && strcmp(name, "clamp") != 0 &&
			strcmp(name, "sign") != 0 && strcmp(name, "abs") != 0))
		return KIND_NONE;
	put_word(out, name);
	put(out, "(");
	do {
		if (count > 0)
			put(out, ", ");
		next = math_sum(from, end, out);
		if (next == KIND_NONE || (count > 0 && next != kind &&
				((next | kind) & ~KIND_LP) != 0))
			return KIND_NONE;
		kind |= next;
		count++;
	} while (take(from, end, ','));
	put(out, ")");
	if (take(from, end, ')') == false || (count != 1 &&
			(strcmp(name, "calc") == 0 || strcmp(name, "sign") ==
			0 || strcmp(name, "abs") == 0)) || (count != 3 &&
			strcmp(name, "clamp") == 0))
		return KIND_NONE;
	if (strcmp(name, "sign") != 0)
		return kind;
	return kind & KIND_PERCENT ? KIND_NONE : KIND_NUMBER;
}

/**
 * Read a number, a length and so on, and write it.
 *
 * \param from  Updated to the end of the value
 * \param end   End of the text
 * \param kinds What the value may be
 * \param min   Smallest number
 * \param out   Text to write to
 * \return what it is, KIND_NONE if it is wrong
 *
 * A zero without a unit is a length or an angle if a number can not be there.
 */
static enum kind amount(const char **from, const char *end, int kinds,
		double min, struct text *out)
{
	const char *p = *from;
	struct text t = { 0 };
	double value;
	char unit[8];
	enum kind kind;

	if (css__text_end(&p, end))
		return KIND_NONE;
	if (starts_number(p, end)) {
		kind = number(&p, end, &value, unit);
		if (kind == KIND_NUMBER && (kinds & KIND_NUMBER) == 0 &&
				value == 0 && kinds & (KIND_LENGTH |
				KIND_ANGLE)) {
			kind = kinds & KIND_LENGTH ? KIND_LENGTH : KIND_ANGLE;
			strcpy(unit, kinds & KIND_LENGTH ? "px" : "deg");
		}
		if ((kind & kinds) == 0 || value < min)
			return KIND_NONE;
		put_number(out, value, unit);
	} else {
		kind = math(&p, end, &t);
		if (kind != KIND_NONE && (kind & ~kinds) == 0)
			put_word(out, t.data);
		else
			kind = KIND_NONE;
		out->failed = out->failed || t.failed;
		free(t.data);
	}
	if (kind != KIND_NONE)
		*from = p;
	return kind;
}

/** Any number is allowed. */
#define ANY (-1e30)

/** Read one side of a track size. */
static enum track_kind breadth(const char **from, const char *end, bool flex,
		struct text *out)
{
	static const char *const words[] = { "auto", "min-content",
		"max-content" };
	enum kind kind;
	size_t i;

	for (i = 0; i < COUNT(words); i++) {
		if (take_word(from, end, words[i])) {
			put_word(out, words[i]);
			return TRACK_ANY;
		}
	}
	kind = amount(from, end, KIND_LP | (flex ? KIND_FLEX : 0), 0, out);
	return kind == KIND_NONE ? TRACK_BAD : kind == KIND_FLEX ? TRACK_ANY :
			TRACK_FIXED;
}

/** Read a track size. */
static enum track_kind track(const char **from, const char *end,
		struct text *out)
{
	const char *p = *from;
	char name[64];
	enum track_kind least, most;

	if (take_function(&p, end, name) && strcmp(name, "minmax") == 0) {
		put_word(out, "minmax(");
		least = breadth(&p, end, false, out);
		if (least == TRACK_BAD || take(&p, end, ',') == false)
			return TRACK_BAD;
		put(out, ", ");
		most = breadth(&p, end, true, out);
		if (most == TRACK_BAD || take(&p, end, ')') == false)
			return TRACK_BAD;
		put(out, ")");
		*from = p;
		return least == TRACK_FIXED || most == TRACK_FIXED ?
				TRACK_FIXED : TRACK_ANY;
	}
	p = *from;
	if (take_function(&p, end, name) && strcmp(name, "fit-content") == 0) {
		put_word(out, "fit-content(");
		if (amount(&p, end, KIND_LP, 0, out) == KIND_NONE ||
				take(&p, end, ')') == false)
			return TRACK_BAD;
		put(out, ")");
		*from = p;
		return TRACK_ANY;
	}
	return breadth(from, end, true, out);
}

/** Read a name that an author chose, with its capitals. */
static bool own_name(const char **from, const char *end, char *name)
{
	size_t length;

	if (css__text_word(from, end, name) == false)
		return false;
	length = strlen(name);
	if (is_reserved(name) == false)
		memcpy(name, *from - length, length);
	return true;
}

/** Read the names of a line, if there are any. */
static bool line_names(const char **from, const char *end, struct text *out)
{
	const char *p;
	char word[64];

	if (take(from, end, '[') == false)
		return true;
	p = *from;
	if (take(&p, end, ']')) {
		*from = p;
		return true;
	}
	put_word(out, "[");
	while (own_name(from, end, word)) {
		if (is_reserved(word))
			return false;
		put_word(out, word);
	}
	put(out, "]");
	return take(from, end, ']');
}

/** Read a repeat() of tracks. */
static bool repeat(const char **from, const char *end, bool *automatic,
		bool *all_fixed, struct text *out)
{
	const char *p = *from;
	enum track_kind kind;
	double value;
	char unit[8], s[24];
	bool fixed = true;
	int count = 0;

	put_word(out, "repeat(");
	if (take_word(&p, end, "auto-fill") || take_word(&p, end, "auto-fit")) {
		if (*automatic)
			return false;
		*automatic = true;
		fixed = false;
		put(out, p[-1] == 'l' || p[-1] == 'L' ? "auto-fill" :
				"auto-fit");
	} else {
		if (number(&p, end, &value, unit) != KIND_NUMBER || value < 1 ||
				value != (int)value)
			return false;
		snprintf(s, sizeof(s), "%d", (int)value);
		put(out, s);
	}
	if (take(&p, end, ',') == false)
		return false;
	put(out, ", ");
	while (true) {
		if (line_names(&p, end, out) == false)
			return false;
		if (take(&p, end, ')'))
			break;
		kind = track(&p, end, out);
		if (kind == TRACK_BAD || (kind != TRACK_FIXED && !fixed))
			return false;
		if (kind != TRACK_FIXED)
			*all_fixed = false;
		count++;
	}
	put(out, ")");
	*from = p;
	return count > 0;
}

/** Read the names of lines, with those that are empty. */
static bool subgrid_lines(const char **from, const char *end, struct text *out)
{
	const char *p;

	while (css__text_end(from, end) == false && **from == '[') {
		p = *from + 1;
		if (take(&p, end, ']')) {
			put_word(out, "[]");
			*from = p;
		} else if (line_names(from, end, out) == false) {
			return false;
		}
	}
	return true;
}

/** Read what follows subgrid in grid-template-columns and -rows. */
static bool subgrid(const char **from, const char *end, struct text *out)
{
	bool automatic = false;
	double value;
	char unit[8], s[24], name[64];
	const char *p;
	size_t length;

	put(out, "subgrid");
	while (true) {
		if (subgrid_lines(from, end, out) == false)
			return false;
		p = *from;
		if (css__text_end(&p, end) || *p == '/')
			return true;
		if (take_function(&p, end, name) == false ||
				strcmp(name, "repeat") != 0)
			return false;
		put_word(out, "repeat(");
		if (take_word(&p, end, "auto-fill")) {
			if (automatic)
				return false;
			automatic = true;
			put(out, "auto-fill");
		} else {
			if (number(&p, end, &value, unit) != KIND_NUMBER ||
					value < 1 || value != (int)value)
				return false;
			snprintf(s, sizeof(s), "%d", (int)value);
			put(out, s);
		}
		put(out, ",");
		length = out->length;
		if (take(&p, end, ',') == false ||
				subgrid_lines(&p, end, out) == false ||
				length == out->length ||
				take(&p, end, ')') == false)
			return false;
		put(out, ")");
		*from = p;
	}
}

/** Read the tracks of grid-template-columns or grid-template-rows. */
static bool tracks(const char **from, const char *end, struct text *out)
{
	bool automatic = false, fixed = true;
	enum track_kind kind;
	const char *p;
	char name[64];
	int count = 0;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	if (take_word(from, end, "subgrid"))
		return subgrid(from, end, out);
	while (true) {
		if (line_names(from, end, out) == false)
			return false;
		if (css__text_end(from, end) || **from == '/')
			break;
		p = *from;
		if (take_function(&p, end, name) &&
				strcmp(name, "repeat") == 0) {
			*from = p;
			if (repeat(from, end, &automatic, &fixed, out) == false)
				return false;
		} else {
			kind = track(from, end, out);
			if (kind == TRACK_BAD)
				return false;
			if (kind != TRACK_FIXED)
				fixed = false;
		}
		count++;
	}
	return count > 0 && (automatic == false || fixed);
}

/** Read grid-auto-columns or grid-auto-rows. */
static bool auto_tracks(const char **from, const char *end, struct text *out)
{
	do {
		if (track(from, end, out) == TRACK_BAD)
			return false;
	} while (css__text_end(from, end) == false && **from != '/');
	return true;
}

/** Read grid-auto-flow. */
static bool auto_flow(const char **from, const char *end, struct text *out)
{
	bool dense = take_word(from, end, "dense");
	bool column = take_word(from, end, "column");
	bool row = column == false && take_word(from, end, "row");

	if (dense == false)
		dense = take_word(from, end, "dense");
	if (dense == false && column == false && row == false)
		return false;
	put(out, column ? dense ? "column dense" : "column" :
			dense ? "dense" : "row");
	return true;
}

/** Most columns of grid-template-areas */
#define MAX_COLUMNS 256

/** Read one string of grid-template-areas and count its cells. */
static int area_row(const char **from, const char *end, struct text *out)
{
	const char *p = *from, *start;
	int cells = 0;
	char quote;

	if (css__text_end(&p, end) || (*p != '"' && *p != '\''))
		return 0;
	quote = *p++;
	put_word(out, "\"");
	while (true) {
		while (p < end && (*p == ' ' || *p == '\t' || *p == '\n'))
			p++;
		if (p == end)
			return 0;
		if (*p == quote)
			break;
		start = p;
		if (cells++ > 0)
			put(out, " ");
		if (*p == '.') {
			while (p < end && *p == '.')
				p++;
			put(out, ".");
			continue;
		}
		while (p < end && is_name(*p))
			p++;
		if (p == start)
			return 0;
		css__text_add(out, start, p - start);
	}
	put(out, "\"");
	*from = p + 1;
	return cells > MAX_COLUMNS ? 0 : cells;
}

/** Whether each area of a list of strings is a rectangle. */
static bool areas_are_boxes(const char *s, int columns)
{
	const char *cell[MAX_COLUMNS], *above[MAX_COLUMNS], *p, *q, *r;
	size_t length;
	int i, j, first, row = 0;

	for (p = strchr(s, '"'); p != NULL; p = strchr(p + 1, '"'), row++) {
		p++;
		for (i = 0; i < columns; i++) {
			cell[i] = p;
			p += strcspn(p, " \"");
			if (*p == ' ')
				p++;
		}
		for (i = 0; i < columns; i = j) {
			length = strcspn(cell[i], " \"");
			for (j = i + 1; j < columns && strcspn(cell[j],
					" \"") == length && memcmp(cell[i],
					cell[j], length) == 0; j++)
				;
			if (*cell[i] == '.')
				continue;
			for (r = s, first = -1; r < cell[i]; r = q) {
				r += strspn(r, " \"");
				q = r + strcspn(r, " \"");
				if (r < cell[i] && (size_t)(q - r) == length &&
						memcmp(r, cell[i], length) ==
						0) {
					first = 0;
					break;
				}
			}
			if (first < 0)
				continue;
			if (row == 0)
				return false;
			for (first = 0; first < columns; first++) {
				bool same = strcspn(above[first], " \"") ==
						length && memcmp(above[first],
						cell[i], length) == 0;
				if (same != (first >= i && first < j))
					return false;
			}
		}
		memcpy(above, cell, sizeof(cell[0]) * columns);
	}
	return true;
}

/** Read grid-template-areas. */
static bool areas(const char **from, const char *end, struct text *out)
{
	int columns, next;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	columns = area_row(from, end, out);
	if (columns == 0)
		return false;
	while (css__text_end(from, end) == false && **from != '/') {
		next = area_row(from, end, out);
		if (next != columns)
			return false;
	}
	return out->failed || areas_are_boxes(out->data, columns);
}

/** Read the place of one side of a grid item. */
static bool grid_line(const char **from, const char *end, struct text *out)
{
	bool span = false, has_number = false, first = true;
	char word[64], name[64] = "", unit[8];
	const char *p;
	double value = 0;

	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	while (css__text_end(from, end) == false && **from != '/') {
		p = *from;
		if (starts_number(p, end)) {
			if (has_number || number(from, end, &value, unit) !=
					KIND_NUMBER || value != (int)value ||
					value == 0)
				return false;
			has_number = true;
			if (memchr(p, '.', *from - p) != NULL)
				return false;
		} else if (own_name(from, end, word) == false) {
			return false;
		} else if (strcasecmp(word, "span") == 0) {
			if (span || (first == false &&
					css__text_end(from, end) == false &&
					**from != '/'))
				return false;
			span = true;
		} else if (name[0] != '\0' || is_reserved(word)) {
			return false;
		} else {
			strcpy(name, word);
		}
		first = false;
	}
	if (has_number == false && name[0] == '\0')
		return false;
	if (span && has_number && value < 1)
		return false;
	if (span)
		put_word(out, "span");
	if (has_number && (span == false || value != 1 || name[0] == '\0'))
		put_number(out, value, "");
	if (name[0] != '\0')
		put_word(out, name);
	return true;
}

/** Functions of transform with the kinds of their arguments */
static const struct {
	const char *name;
	int least;
	int most;
	int kinds;
	int last;
} functions[] = {
	{ "matrix", 6, 6, KIND_NUMBER, KIND_NUMBER },
	{ "matrix3d", 16, 16, KIND_NUMBER, KIND_NUMBER },
	{ "translate", 1, 2, KIND_LP, KIND_LP },
	{ "translatex", 1, 1, KIND_LP, KIND_LP },
	{ "translatey", 1, 1, KIND_LP, KIND_LP },
	{ "translatez", 1, 1, KIND_LENGTH, KIND_LENGTH },
	{ "translate3d", 3, 3, KIND_LP, KIND_LENGTH },
	{ "scale", 1, 2, KIND_NUMBER | KIND_PERCENT,
		KIND_NUMBER | KIND_PERCENT },
	{ "scalex", 1, 1, KIND_NUMBER | KIND_PERCENT,
		KIND_NUMBER | KIND_PERCENT },
	{ "scaley", 1, 1, KIND_NUMBER | KIND_PERCENT,
		KIND_NUMBER | KIND_PERCENT },
	{ "scalez", 1, 1, KIND_NUMBER | KIND_PERCENT,
		KIND_NUMBER | KIND_PERCENT },
	{ "scale3d", 3, 3, KIND_NUMBER | KIND_PERCENT,
		KIND_NUMBER | KIND_PERCENT },
	{ "rotate", 1, 1, KIND_ANGLE, KIND_ANGLE },
	{ "rotatex", 1, 1, KIND_ANGLE, KIND_ANGLE },
	{ "rotatey", 1, 1, KIND_ANGLE, KIND_ANGLE },
	{ "rotatez", 1, 1, KIND_ANGLE, KIND_ANGLE },
	{ "rotate3d", 4, 4, KIND_NUMBER, KIND_ANGLE },
	{ "skew", 1, 2, KIND_ANGLE, KIND_ANGLE },
	{ "skewx", 1, 1, KIND_ANGLE, KIND_ANGLE },
	{ "skewy", 1, 1, KIND_ANGLE, KIND_ANGLE },
	{ "perspective", 1, 1, KIND_LENGTH, KIND_LENGTH }
};

/** Write the usual form of the name of a function of transform. */
static void put_function(struct text *out, const char *name)
{
	size_t length = strlen(name);
	char last = name[length - 1];

	put_word(out, "");
	css__text_add(out, name, length - 1);
	if (length > 4 && strcmp(name, "matrix") != 0 &&
			(last == 'x' || last == 'y' || last == 'z'))
		last -= 32;
	css__text_add(out, &last, 1);
	put(out, "(");
}

/** Read transform. */
static bool transform(const char **from, const char *end, struct text *out)
{
	char name[64];
	size_t i;
	int count;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	do {
		if (take_function(from, end, name) == false)
			return false;
		for (i = 0; i < COUNT(functions); i++)
			if (strcmp(functions[i].name, name) == 0)
				break;
		if (i == COUNT(functions))
			return false;
		put_function(out, name);
		count = 0;
		if (strcmp(name, "perspective") == 0 &&
				take_word(from, end, "none")) {
			put(out, "none");
			count = 1;
		}
		while (take(from, end, ')') == false) {
			if (count == functions[i].most)
				return false;
			if (count > 0) {
				if (take(from, end, ',') == false)
					return false;
				put(out, ", ");
			}
			count++;
			if (amount(from, end, count == functions[i].most ?
					functions[i].last : functions[i].kinds,
					strcmp(name, "perspective") == 0 ? 0 :
					ANY, out) == KIND_NONE)
				return false;
		}
		if (count < functions[i].least)
			return false;
		put(out, ")");
	} while (css__text_end(from, end) == false);
	return true;
}

/** Read a place in a box with two or three parts. */
static bool place_of_origin(const char **from, const char *end, int most,
		struct text *out)
{
	struct text part[3] = { { 0 } };
	int axis[2] = { 0, 0 }, count = 0, i;
	char word[64];
	bool ok = true;

	while (ok && count < most && css__text_end(from, end) == false) {
		if (count < 2 && css__text_word(from, end, word)) {
			axis[count] = strcmp(word, "left") == 0 ||
					strcmp(word, "right") == 0 ? 1 :
					strcmp(word, "top") == 0 ||
					strcmp(word, "bottom") == 0 ? 2 :
					strcmp(word, "center") == 0 ? 3 : 4;
			ok = axis[count] != 4;
			put(&part[count], word);
		} else {
			ok = amount(from, end, count == 2 ? KIND_LENGTH :
					KIND_LP, ANY, &part[count]) !=
					KIND_NONE;
		}
		count++;
	}
	if (count == 0 || (count > 1 && ((axis[0] == axis[1] &&
			(axis[0] == 1 || axis[0] == 2)) ||
			(axis[0] == 2 && axis[1] == 0) ||
			(axis[0] == 0 && axis[1] == 1))))
		ok = false;
	if (ok && count == 1) {
		if (axis[0] == 2) {
			put(out, "center ");
			put(out, part[0].data);
		} else {
			put(out, part[0].data);
			put(out, " center");
		}
	} else if (ok) {
		i = axis[0] == 2 || axis[1] == 1 ? 1 : 0;
		put(out, part[i].data);
		put_word(out, part[1 - i].data);
		if (count == 3 && strcmp(part[2].data, "0px") != 0)
			put_word(out, part[2].data);
	}
	for (i = 0; i < 3; i++)
		free(part[i].data);
	return ok;
}

/** Read transform-origin. */
static bool origin(const char **from, const char *end, struct text *out)
{
	return place_of_origin(from, end, 3, out);
}

/** Read translate. */
static bool translate(const char **from, const char *end, struct text *out)
{
	struct text part[3] = { { 0 } };
	int count = 0, i;
	bool ok = true;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	while (ok && count < 3 && css__text_end(from, end) == false) {
		ok = amount(from, end, count == 2 ? KIND_LENGTH : KIND_LP, ANY,
				&part[count]) != KIND_NONE;
		count++;
	}
	if (ok && count == 3 && strcmp(part[2].data, "0px") == 0)
		count = 2;
	if (ok && count == 2 && strcmp(part[1].data, "0px") == 0)
		count = 1;
	for (i = 0; i < 3; i++) {
		if (ok && i < count)
			put_word(out, part[i].data);
		free(part[i].data);
	}
	return ok && count > 0;
}

/** Write an axis of three numbers as its letter if it has one. */
static void name_axis(char *axis, struct text *angle)
{
	double v[3];
	int i;

	if (axis == NULL || sscanf(axis, "%lf %lf %lf", &v[0], &v[1], &v[2]) !=
			3)
		return;
	for (i = 0; i < 3; i++)
		if (v[i] != 0 && v[(i + 1) % 3] == 0 && v[(i + 2) % 3] == 0)
			break;
	if (i == 3 || (v[i] < 0 && starts_number(angle->data, angle->data +
			angle->length) == false))
		return;
	axis[0] = "xyz"[i];
	axis[1] = '\0';
	if (v[i] > 0)
		return;
	if (angle->data[0] == '-') {
		memmove(angle->data, angle->data + 1, angle->length);
		angle->length--;
	} else {
		struct text turned = { 0 };

		put(&turned, "-");
		put(&turned, angle->data);
		free(angle->data);
		*angle = turned;
	}
}

/** Read rotate. */
static bool rotate(const char **from, const char *end, struct text *out)
{
	struct text angle = { 0 }, axis = { 0 };
	const char *before = *from, *start, *last;
	char word[64] = "";
	bool ok = true, has_angle;
	int i;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	last = start = *from;
	has_angle = amount(from, end, KIND_ANGLE, ANY, &angle) != KIND_NONE;
	for (; start < *from; start++)
		if (*start != ' ')
			last = start;
	if (has_angle && *last >= '0' && *last <= '9') {
		free(angle.data);
		memset(&angle, 0, sizeof(angle));
		has_angle = false;
		*from = before;
	}
	if (css__text_word(from, end, word)) {
		ok = strcmp(word, "x") == 0 || strcmp(word, "y") == 0 ||
				strcmp(word, "z") == 0;
		put(&axis, word);
	} else if (css__text_end(from, end) == false) {
		for (i = 0; ok && i < 3; i++)
			ok = amount(from, end, KIND_NUMBER, ANY, &axis) !=
					KIND_NONE;
	}
	if (ok && has_angle == false)
		has_angle = amount(from, end, KIND_ANGLE, ANY, &angle) !=
				KIND_NONE;
	if (ok && has_angle && angle.data != NULL) {
		name_axis(axis.data, &angle);
		if (axis.data != NULL && strcmp(axis.data, "z") != 0)
			put_word(out, axis.data);
		put_word(out, angle.data);
	}
	free(axis.data);
	free(angle.data);
	return ok && has_angle;
}

/** Read scale. */
static bool scale(const char **from, const char *end, struct text *out)
{
	struct text part[3] = { { 0 } };
	enum kind kind = KIND_NUMBER;
	double value;
	char unit[8];
	int count = 0, i;
	bool ok;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	while (kind != KIND_NONE && count < 3 && css__text_end(from, end) ==
			false) {
		if (starts_number(*from, end)) {
			kind = number(from, end, &value, unit);
			if (kind == KIND_NUMBER || kind == KIND_PERCENT)
				put_number(&part[count], kind == KIND_PERCENT ?
						value / 100 : value, "");
			else
				kind = KIND_NONE;
		} else {
			kind = amount(from, end, KIND_NUMBER | KIND_PERCENT,
					ANY, &part[count]);
		}
		count++;
	}
	ok = kind != KIND_NONE && count > 0;
	for (i = 0; i < count; i++)
		ok = ok && part[i].data != NULL && part[i].failed == false;
	if (ok && count == 3 && strcmp(part[2].data, "1") == 0)
		count = 2;
	if (ok && count == 2 && strcmp(part[0].data, part[1].data) == 0)
		count = 1;
	for (i = 0; ok && i < count; i++)
		put_word(out, part[i].data);
	for (i = 0; i < 3; i++)
		free(part[i].data);
	return ok;
}

/** Read aspect-ratio: auto, a ratio, or both in any order. */
static bool aspect_ratio(const char **from, const char *end, struct text *out)
{
	double part[2] = { 0, 1 };
	bool has_auto = take_word(from, end, "auto"), has_ratio = false;
	char unit[8];

	if (css__text_end(from, end) == false) {
		if (number(from, end, &part[0], unit) != KIND_NUMBER ||
				part[0] < 0)
			return false;
		has_ratio = true;
		if (take(from, end, '/') && (number(from, end, &part[1],
				unit) != KIND_NUMBER || part[1] < 0))
			return false;
		if (has_auto == false)
			has_auto = take_word(from, end, "auto");
	}
	if (has_auto)
		put(out, "auto");
	if (has_ratio) {
		put_number(out, part[0], "");
		put_word(out, "/");
		put_number(out, part[1], "");
	}
	return has_auto || has_ratio;
}

/** Read contain: a keyword, or parts that are written in their order. */
static bool contain(const char **from, const char *end, struct text *out)
{
	static const char *const words[] = { "size", "inline-size", "layout",
		"style", "paint" };
	unsigned int found = 0, i;

	if (take_word(from, end, "none"))
		put(out, "none");
	else if (take_word(from, end, "strict"))
		put(out, "strict");
	else if (take_word(from, end, "content"))
		put(out, "content");
	if (out->length > 0)
		return true;
	while (css__text_end(from, end) == false) {
		for (i = 0; i < COUNT(words) && ((found & 1u << i) != 0 ||
				take_word(from, end, words[i]) == false); i++)
			;
		if (i == COUNT(words))
			return false;
		found |= 1u << i;
	}
	if ((found & 3) == 3)
		return false;
	if (found == 29 || found == 28) {
		put(out, found == 29 ? "strict" : "content");
		return true;
	}
	for (i = 0; i < COUNT(words); i++)
		if ((found & 1u << i) != 0)
			put_word(out, words[i]);
	return found != 0;
}

/** Read contain-intrinsic-width: none or a length, with auto before it. */
static bool intrinsic(const char **from, const char *end, struct text *out)
{
	if (take_word(from, end, "auto"))
		put(out, "auto");
	if (take_word(from, end, "none")) {
		put_word(out, "none");
		return true;
	}
	return amount(from, end, KIND_LENGTH, 0, out) != KIND_NONE;
}

/** Properties with one keyword, and their keywords */
static const struct {
	enum css_properties_e prop;
	const char *words;
} choices[] = {
	{ CSS_PROP_OBJECT_FIT,
		"fill contain cover none scale-down" },
	{ CSS_PROP_OVERFLOW_WRAP,
		"normal break-word anywhere" },
	{ CSS_PROP_WORD_BREAK,
		"normal break-all keep-all break-word auto-phrase" },
	{ CSS_PROP_POINTER_EVENTS,
		"auto none all visible visiblepainted visiblefill "
		"visiblestroke painted fill stroke bounding-box" },
	{ CSS_PROP_MIX_BLEND_MODE,
		"normal multiply screen overlay darken lighten color-dodge "
		"color-burn hard-light soft-light difference exclusion hue "
		"saturation color luminosity plus-lighter" },
	{ CSS_PROP_ISOLATION,
		"auto isolate" },
	{ CSS_PROP_BACKGROUND_BLEND_MODE,
		"normal multiply screen overlay darken lighten color-dodge "
		"color-burn hard-light soft-light difference exclusion hue "
		"saturation color luminosity" },
	{ CSS_PROP_MASK_MODE,
		"match-source alpha luminance" },
	{ CSS_PROP_MASK_COMPOSITE,
		"add subtract intersect exclude" },
	{ CSS_PROP_MASK_ORIGIN,
		"border-box padding-box content-box fill-box stroke-box "
		"view-box" },
	{ CSS_PROP_MASK_CLIP,
		"border-box padding-box content-box fill-box stroke-box "
		"view-box no-clip border-area text" },
	{ CSS_PROP_APPEARANCE,
		"none auto button textfield searchfield menulist "
		"menulist-button textarea checkbox radio listbox meter "
		"progress-bar slider-horizontal" },
	{ CSS_PROP_WHITE_SPACE_COLLAPSE,
		"collapse preserve preserve-breaks break-spaces" },
	{ CSS_PROP_TEXT_WRAP_MODE,
		"wrap nowrap" },
	{ CSS_PROP_TEXT_ORIENTATION,
		"mixed upright sideways" },
	{ CSS_PROP_TEXT_WRAP_STYLE,
		"auto balance stable pretty" },
	{ CSS_PROP_TEXT_ALIGN,
		"start end left right center justify match-parent "
		"-libcss-left -libcss-center -libcss-right" },
	{ CSS_PROP_TEXT_ALIGN_LAST,
		"auto start end left right center justify match-parent" },
	{ CSS_PROP_TEXT_JUSTIFY,
		"auto none inter-word inter-character" },
	{ CSS_PROP_LINE_BREAK,
		"auto loose normal strict anywhere" },
	{ CSS_PROP_HYPHENS,
		"manual none auto" },
	{ CSS_PROP_TEXT_DECORATION_STYLE,
		"solid double dotted dashed wavy" },
	{ CSS_PROP_TEXT_DECORATION_SKIP_INK,
		"auto none all" },
	{ CSS_PROP_CONTENT_VISIBILITY,
		"visible auto hidden" },
	{ CSS_PROP_TEXT_BOX_TRIM,
		"none trim-start trim-end trim-both" },
	{ CSS_PROP_SCROLL_BEHAVIOR,
		"auto smooth" },
	{ CSS_PROP_BACKFACE_VISIBILITY,
		"visible hidden" },
	{ CSS_PROP_TRANSFORM_STYLE,
		"flat preserve-3d" },
	{ CSS_PROP_TRANSFORM_BOX,
		"content-box border-box fill-box stroke-box view-box" },
	{ CSS_PROP_SCROLLBAR_WIDTH,
		"auto thin none" },
	{ CSS_PROP_IMAGE_ORIENTATION,
		"from-image none" },
	{ CSS_PROP_USER_SELECT,
		"auto text none contain all" },
	{ CSS_PROP_FIELD_SIZING,
		"fixed content" },
	{ CSS_PROP_BASELINE_SOURCE,
		"auto first last" },
	{ CSS_PROP_RESIZE,
		"none both horizontal vertical block inline" },
	{ CSS_PROP_FONT_KERNING,
		"auto normal none" },
	{ CSS_PROP_FONT_OPTICAL_SIZING,
		"auto none" },
	{ CSS_PROP_FONT_VARIANT_CAPS,
		"normal small-caps all-small-caps petite-caps all-petite-caps "
		"unicase titling-caps" },
	{ CSS_PROP_FONT_VARIANT_POSITION,
		"normal sub super" },
	{ CSS_PROP_FONT_VARIANT_EMOJI,
		"normal text emoji unicode" },
	{ CSS_PROP_FONT_STRETCH,
		"normal ultra-condensed extra-condensed condensed "
		"semi-condensed semi-expanded expanded extra-expanded "
		"ultra-expanded" },
	{ CSS_PROP_FONT_SYNTHESIS_WEIGHT,
		"auto none" },
	{ CSS_PROP_FONT_SYNTHESIS_STYLE,
		"auto none oblique-only" },
	{ CSS_PROP_FONT_SYNTHESIS_SMALL_CAPS,
		"auto none" },
	{ CSS_PROP_FONT_SYNTHESIS_POSITION,
		"auto none" }
};

/** Read one keyword of a property. */
static bool choice(enum css_properties_e prop, const char **from,
		const char *end, struct text *out)
{
	const char *s, *next;
	char word[64];
	size_t i, length;

	if (css__text_word(from, end, word) == false)
		return false;
	for (i = 0; i < COUNT(choices) && choices[i].prop != prop; i++)
		;
	if (i == COUNT(choices))
		return false;
	for (s = choices[i].words; *s != '\0'; s = next) {
		length = strcspn(s, " ");
		next = s + length + (s[length] == ' ');
		if (length == strlen(word) && strncasecmp(s, word, length) ==
				0) {
			css__text_add(out, s, length);
			return true;
		}
	}
	return false;
}

/** Read a list with one keyword of a property for each layer. */
static bool choices_of_layers(enum css_properties_e prop, const char **from,
		const char *end, struct text *out)
{
	do {
		if (out->length > 0)
			put(out, ", ");
		if (choice(prop, from, end, out) == false)
			return false;
	} while (take(from, end, ','));
	return true;
}

/** Read line-clamp: none or a number of lines. */
static bool line_clamp(const char **from, const char *end, struct text *out)
{
	double value;
	char unit[8];

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	if (number(from, end, &value, unit) != KIND_NUMBER || value < 1 ||
			value != (int) value)
		return false;
	put_number(out, value, "");
	return true;
}

/**
 * Read words of a set in any order, and write them in the order of the set.
 *
 * \param from  Updated to the end of the words
 * \param end   End of the text
 * \param set   The words with a space between them
 * \param out   Text to write to
 * \return a bit for each word, 0 if there was none
 */
static unsigned int word_set(const char **from, const char *end,
		const char *set, struct text *out)
{
	const char *p, *s, *next;
	unsigned int found = 0, i;
	size_t length;
	char word[64];
	bool any;

	do {
		p = *from;
		any = false;
		if (css__text_word(&p, end, word) == false)
			break;
		for (s = set, i = 0; *s != '\0' && any == false; s = next, i++) {
			length = strcspn(s, " ");
			next = s + length + (s[length] == ' ');
			any = length == strlen(word) && strncasecmp(s, word,
					length) == 0 && (found >> i & 1) == 0;
			if (any)
				found |= 1u << i;
		}
		if (any)
			*from = p;
	} while (any);
	for (s = set, i = 0; *s != '\0'; s = next, i++) {
		length = strcspn(s, " ");
		next = s + length + (s[length] == ' ');
		if ((found >> i & 1) == 0)
			continue;
		if (out->length > 0)
			put(out, " ");
		css__text_add(out, s, length);
	}
	return found;
}

/** Whether a set of words has at most one of some of them. */
static bool one_of(unsigned int found, unsigned int mask)
{
	found &= mask;
	return (found & (found - 1)) == 0;
}

/** Read text-decoration-line. */
static bool decoration_line(const char **from, const char *end,
		struct text *out)
{
	static const char *const alone[] = { "none", "spelling-error",
		"grammar-error" };
	size_t i;

	for (i = 0; i < COUNT(alone); i++)
		if (take_word(from, end, alone[i])) {
			put(out, alone[i]);
			return true;
		}
	return word_set(from, end, "underline overline line-through blink",
			out) != 0;
}

/** Read the thickness of a line or its distance from the text. */
static bool line_size(const char **from, const char *end, bool font,
		struct text *out)
{
	if (take_word(from, end, "auto"))
		put(out, "auto");
	else if (font && take_word(from, end, "from-font"))
		put(out, "from-font");
	else
		return amount(from, end, KIND_LP, ANY, out) != KIND_NONE;
	return true;
}

/** Read text-decoration-inset. */
static bool decoration_inset(const char **from, const char *end,
		struct text *out)
{
	struct text first = { 0 }, second = { 0 };
	bool ok;

	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	ok = amount(from, end, KIND_LP, ANY, &first) != KIND_NONE;
	if (ok)
		put(out, first.data);
	if (ok && amount(from, end, KIND_LP, ANY, &second) != KIND_NONE &&
			strcmp(first.data, second.data) != 0)
		put_word(out, second.data);
	free(first.data);
	free(second.data);
	return ok;
}

/** Read text-underline-position. */
static bool underline_position(const char **from, const char *end,
		struct text *out)
{
	unsigned int found;

	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	found = word_set(from, end, "from-font under left right", out);
	return found != 0 && one_of(found, 3) && one_of(found, 12);
}

/** Read text-emphasis-position. */
static bool emphasis_position(const char **from, const char *end,
		struct text *out)
{
	unsigned int found;

	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	found = word_set(from, end, "over under left", out);
	if (found != 0 && (found & 4) == 0 && take_word(from, end, "right"))
		found |= word_set(from, end, "over under", out);
	else if (found == 0 && take_word(from, end, "right"))
		found = word_set(from, end, "over under", out);
	return (found & 3) != 0 && one_of(found, 3);
}

/** Read a string, and write it with its quotes. */
static bool quoted(const char **from, const char *end, struct text *out)
{
	const char *start;
	char quote;

	if (css__text_end(from, end) || (**from != '"' && **from != '\''))
		return false;
	quote = *(*from)++;
	start = *from;
	while (*from < end && **from != quote)
		(*from)++;
	if (*from == end)
		return false;
	put(out, "\"");
	css__text_add(out, start, *from - start);
	put(out, "\"");
	(*from)++;
	return true;
}

/** Read text-overflow. */
static bool text_overflow(const char **from, const char *end,
		struct text *out)
{
	const char *word = take_word(from, end, "clip") ? "clip" :
			take_word(from, end, "ellipsis") ? "ellipsis" : NULL;

	if (word != NULL)
		put(out, word);
	return word != NULL || quoted(from, end, out);
}

/** Read text-emphasis-style. */
static bool emphasis_style(const char **from, const char *end,
		struct text *out)
{
	unsigned int found;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	if (quoted(from, end, out))
		return true;
	if (take_word(from, end, "filled")) {
		found = word_set(from, end,
				"dot circle double-circle triangle sesame",
				out);
		if (found == 0)
			put(out, "circle");
		return one_of(found, ~0u);
	}
	found = word_set(from, end,
			"open dot circle double-circle triangle sesame", out);
	if (found == 1)
		put(out, " circle");
	else if ((found & 1) == 0)
		take_word(from, end, "filled");
	return found != 0 && one_of(found, ~1u);
}

/** Read tab-size. */
static bool tab_size(const char **from, const char *end, struct text *out)
{
	return amount(from, end, KIND_NUMBER | KIND_LENGTH, 0, out) !=
			KIND_NONE;
}

/** Read hyphenate-character. */
static bool hyphen_text(const char **from, const char *end, struct text *out)
{
	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	return quoted(from, end, out);
}

/** Read text-indent. */
static bool indent(const char **from, const char *end, struct text *out)
{
	struct text words = { 0 };
	unsigned int found, more;
	bool ok;

	found = word_set(from, end, "hanging each-line", &words);
	ok = amount(from, end, KIND_LP, ANY, out) != KIND_NONE;
	if (found == 0) {
		word_set(from, end, "hanging each-line", &words);
	} else {
		more = word_set(from, end, "hanging each-line", &words);
		if (more != 0) {
			ok = ok && (more & found) == 0;
			words.length = 0;
			put(&words, "hanging each-line");
		}
	}
	if (words.length > 0)
		put_word(out, words.data);
	ok = ok && words.failed == false;
	free(words.data);
	return ok;
}

/** Read text-transform. */
static bool text_transform(const char **from, const char *end,
		struct text *out)
{
	unsigned int found;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	if (take_word(from, end, "math-auto")) {
		put(out, "math-auto");
		return true;
	}
	found = word_set(from, end, "capitalize uppercase lowercase "
			"full-width full-size-kana", out);
	return found != 0 && one_of(found, 7);
}

/** Read lengths until something else comes. */
static int lengths(const char **from, const char *end, int most, double min,
		struct text *out)
{
	int count = 0;

	while (count < most && amount(from, end, KIND_LP, min, out) !=
			KIND_NONE)
		count++;
	return count;
}

/** Read the place after 'at', and write it as two lengths. */
static bool shape_place(const char **from, const char *end, struct text *out)
{
	char part[2][64], word[64];
	int count = 0, i;
	bool turned = false;

	strcpy(part[0], "50%");
	strcpy(part[1], "50%");
	while (count < 2 && css__text_end(from, end) == false &&
			**from != ')') {
		struct text t = { 0 };
		int at = count;

		if (css__text_word(from, end, word)) {
			bool x = strcasecmp(word, "left") == 0 ||
					strcasecmp(word, "right") == 0;
			bool y = strcasecmp(word, "top") == 0 ||
					strcasecmp(word, "bottom") == 0;

			if (x == false && y == false &&
					strcasecmp(word, "center") != 0)
				return false;
			if (y && count == 0) {
				at = 1;
				turned = true;
			} else if (x && count == 1) {
				at = 0;
			}
			strcpy(part[at], x == false && y == false ? "50%" :
					strcasecmp(word, "left") == 0 ||
					strcasecmp(word, "top") == 0 ? "0%" :
					"100%");
		} else {
			if (turned)
				at = 0;
			if (amount(from, end, KIND_LP, -1e9, &t) == KIND_NONE ||
					t.failed || t.length > 63) {
				free(t.data);
				return false;
			}
			strcpy(part[at], t.data);
			free(t.data);
		}
		count++;
	}
	for (i = 0; i < 2 && count > 0; i++)
		put_word(out, part[i]);
	return count > 0;
}

/** Read a radius of a circle or an ellipse. */
static bool shape_radius(const char **from, const char *end, struct text *out)
{
	if (take_word(from, end, "closest-side"))
		put_word(out, "closest-side");
	else if (take_word(from, end, "farthest-side"))
		put_word(out, "farthest-side");
	else
		return amount(from, end, KIND_LP, 0, out) != KIND_NONE;
	return true;
}

/**
 * Read the sides of rect() or the place and size of xywh() and write them as
 * the four distances of inset().
 */
static bool shape_sides(const char **from, const char *end, bool rect,
		struct text *out)
{
	char side[4][96], s[256];
	const char *start, *p;
	int i;

	for (i = 0; i < 4; i++) {
		struct text unused = { 0 };

		if (rect && take_word(from, end, "auto")) {
			strcpy(side[i], i == 0 || i == 3 ? "0%" : "100%");
			continue;
		}
		start = *from;
		if (amount(from, end, KIND_LP, rect || i < 2 ? -1e9 : 0,
				&unused) == KIND_NONE || *from - start >
				(ptrdiff_t) sizeof(side[i]) - 1) {
			free(unused.data);
			return false;
		}
		free(unused.data);
		snprintf(side[i], sizeof(side[i]), "%.*s",
				(int) (*from - start), start);
		if (side[i][strspn(side[i], " +-.0")] == '\0')
			strcpy(side[i], "0px");
	}
	for (i = 0; i < 4; i++) {
		if (rect)
			snprintf(s, sizeof(s), i == 1 || i == 2 ?
					"calc(100%% - (%s))" : "calc(%s)",
					side[i]);
		else if (i == 1 || i == 2)
			snprintf(s, sizeof(s), "calc(100%% - (%s) - (%s))",
					side[i - 1], side[i + 1]);
		else
			snprintf(s, sizeof(s), "calc(%s)", side[i == 0]);
		p = s;
		if (amount(&p, s + strlen(s), KIND_LP, -1e9, out) ==
				KIND_NONE)
			return false;
	}
	return true;
}

/** Read container-name: none or some names. */
static bool container_name(const char **from, const char *end,
		struct text *out)
{
	const char *start;
	char word[64];
	int count = 0;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	while (start = *from, css__text_word(from, end, word)) {
		if (is_reserved(word) || strcasecmp(word, "none") == 0 ||
				strcasecmp(word, "and") == 0 ||
				strcasecmp(word, "or") == 0 ||
				strcasecmp(word, "not") == 0) {
			*from = start;
			return false;
		}
		if (count++ > 0)
			put(out, " ");
		put(out, word);
	}
	return count > 0;
}

/** Read will-change: auto, or a list of names. */
static bool will_change(const char **from, const char *end, struct text *out)
{
	const char *start;
	char word[64];

	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	do {
		start = *from;
		if (css__text_word(from, end, word) == false ||
				is_reserved(word) ||
				strcasecmp(word, "auto") == 0 ||
				strcasecmp(word, "none") == 0 ||
				strcasecmp(word, "all") == 0 ||
				strcasecmp(word, "will-change") == 0) {
			*from = start;
			return false;
		}
		if (out->length > 0)
			put(out, ", ");
		put(out, word);
	} while (take(from, end, ','));
	return true;
}

/** Read container-type: normal, or a size with or without scroll-state. */
static bool container_type(const char **from, const char *end,
		struct text *out)
{
	const char *size = NULL;
	bool scroll = false;

	if (take_word(from, end, "normal")) {
		put(out, "normal");
		return true;
	}
	for (;;) {
		if (size == NULL && take_word(from, end, "size"))
			size = "size";
		else if (size == NULL && take_word(from, end, "inline-size"))
			size = "inline-size";
		else if (scroll == false &&
				take_word(from, end, "scroll-state"))
			scroll = true;
		else
			break;
	}
	if (size != NULL)
		put(out, size);
	if (scroll)
		put(out, size != NULL ? " scroll-state" : "scroll-state");
	return size != NULL || scroll;
}

/** Read the numbers of a command of path data. */
static bool path_numbers(const char **from, const char *end, char command,
		struct text *out)
{
	static const char commands[] = "mlhvcsqtaz";
	static const char counts[] = "2211644270";
	int i, count = counts[strchr(commands, command | 32) - commands] - '0';
	double value;
	char *after;

	for (i = 0; i < count; i++) {
		take(from, end, ',');
		if (css__text_end(from, end))
			return false;
		if (count == 7 && (i == 3 || i == 4)) {
			if (**from != '0' && **from != '1')
				return false;
			put(out, *(*from)++ == '0' ? " 0" : " 1");
			continue;
		}
		if (strchr("+-.0123456789", **from) == NULL)
			return false;
		value = strtod(*from, &after);
		if (after == *from || after > end)
			return false;
		*from = after;
		put_number(out, value, "");
	}
	return true;
}

/** Read the arguments of path(). */
static bool shape_path(const char **from, const char *end, struct text *out)
{
	char command[4] = " ?", quote;
	const char *stop;
	bool rule = false;

	if (take_word(from, end, "evenodd")) {
		put(out, "evenodd, ");
		rule = true;
	} else if (take_word(from, end, "nonzero")) {
		rule = true;
	}
	if ((rule && take(from, end, ',') == false) || css__text_end(from,
			end) || (**from != '"' && **from != '\''))
		return false;
	quote = *(*from)++;
	stop = memchr(*from, quote, end - *from);
	if (stop == NULL || css__text_end(from, stop) || (**from | 32) != 'm')
		return false;
	put(out, "\"");
	while (css__text_end(from, stop) == false) {
		if (strchr("MmLlHhVvCcSsQqTtAaZz", **from) != NULL)
			command[1] = *(*from)++;
		else if ((command[1] | 32) == 'z')
			return false;
		if (command[1] == 'z')
			command[1] = 'Z';
		put(out, out->data[out->length - 1] == '"' ? command + 1 :
				command);
		if (path_numbers(from, stop, command[1], out) == false)
			return false;
		if ((command[1] | 32) == 'm')
			command[1]--;
		if (take(from, stop, ',') && (css__text_end(from, stop) ||
				(**from | 32) >= 'a'))
			return false;
	}
	*from = stop + 1;
	put(out, "\"");
	return true;
}

/** Read one coordinate of shape(), a length or the name of a side. */
static bool shape_side(const char **from, const char *end, int kinds,
		int *axis, struct text *out)
{
	static const struct {
		const char *name, *value;
		int axis;
	} sides[] = {
		{ "left", "0%", 0 }, { "right", "100%", 0 },
		{ "top", "0%", 1 }, { "bottom", "100%", 1 },
		{ "x-start", "0%", 0 }, { "x-end", "100%", 0 },
		{ "y-start", "0%", 1 }, { "y-end", "100%", 1 },
		{ "center", "50%", 2 }
	};
	size_t i;

	*axis = 2;
	for (i = 0; kinds != 0 && i < COUNT(sides); i++) {
		if (take_word(from, end, sides[i].name) == false)
			continue;
		*axis = sides[i].axis;
		put_word(out, sides[i].value);
		return true;
	}
	return amount(from, end, KIND_LP, -1e9, out) != KIND_NONE;
}

/**
 * Read a point of shape().
 *
 * \param words  whether the names of sides are allowed
 */
static bool shape_point(const char **from, const char *end, bool words,
		struct text *out)
{
	struct text part[2] = { { 0 }, { 0 } };
	int axis[2], first;
	bool ok;

	ok = shape_side(from, end, words, &axis[0], &part[0]) &&
			shape_side(from, end, words, &axis[1], &part[1]);
	first = ok && (axis[0] == 1 || axis[1] == 0);
	ok = ok && (axis[0] == 2 || axis[0] != axis[1]) &&
			part[0].failed == false && part[1].failed == false;
	if (ok) {
		put_word(out, part[first].data);
		put_word(out, part[!first].data);
	}
	free(part[0].data);
	free(part[1].data);
	return ok;
}

/** Read a control point of shape() and what it is relative to. */
static bool shape_control(const char **from, const char *end, bool words,
		struct text *out)
{
	static const char *const places[] = { "start", "end", "origin" };
	size_t i;

	if (shape_point(from, end, words, out) == false)
		return false;
	if (take_word(from, end, "from") == false)
		return true;
	for (i = 0; i < COUNT(places); i++) {
		if (take_word(from, end, places[i])) {
			put_word(out, "from");
			put_word(out, places[i]);
			return true;
		}
	}
	return false;
}

/** Read the radii, the direction, the size and the angle of an arc. */
static bool shape_arc(const char **from, const char *end, struct text *out)
{
	struct text angle = { 0 };
	bool clockwise = false, large = false, turn = false, size = false;
	bool found = true, ok;

	if (take_word(from, end, "of") == false)
		return false;
	put_word(out, "of");
	ok = lengths(from, end, 2, -1e9, out) > 0;
	while (ok && found) {
		found = false;
		if (turn == false && (take_word(from, end, "ccw") ||
				(clockwise = take_word(from, end, "cw"))))
			turn = found = true;
		if (size == false && (take_word(from, end, "small") ||
				(large = take_word(from, end, "large"))))
			size = found = true;
		if (angle.length == 0 && take_word(from, end, "rotate")) {
			ok = amount(from, end, KIND_ANGLE, ANY, &angle) !=
					KIND_NONE;
			found = true;
		}
	}
	if (clockwise)
		put_word(out, "cw");
	if (large)
		put_word(out, "large");
	if (angle.length > 0 && strcmp(angle.data, "0deg") != 0) {
		put_word(out, "rotate");
		put_word(out, angle.data);
	}
	out->failed = out->failed || angle.failed;
	free(angle.data);
	return ok;
}

/** Read the arguments of shape(). */
static bool shape_commands(const char **from, const char *end,
		struct text *out)
{
	static const char *const names[] = { "move", "line", "hline", "vline",
		"curve", "smooth", "arc" };
	bool to, ok;
	size_t i;
	int axis;

	if (take_word(from, end, "evenodd"))
		put_word(out, "evenodd");
	else
		take_word(from, end, "nonzero");
	if (take_word(from, end, "from") == false)
		return false;
	put_word(out, "from");
	if (shape_point(from, end, true, out) == false ||
			take(from, end, ',') == false)
		return false;
	do {
		put(out, ",");
		if (take_word(from, end, "close")) {
			put_word(out, "close");
			continue;
		}
		for (i = 0; i < COUNT(names) && take_word(from, end,
				names[i]) == false; i++)
			;
		if (i == COUNT(names))
			return false;
		put_word(out, names[i]);
		to = take_word(from, end, "to");
		if (to == false && take_word(from, end, "by") == false)
			return false;
		put_word(out, to ? "to" : "by");
		if (i == 2 || i == 3)
			ok = shape_side(from, end, to, &axis, out) &&
					axis != 3 - (int) i;
		else
			ok = shape_point(from, end, to, out);
		if (ok && (i == 4 || i == 5) && take_word(from, end,
				"with")) {
			put_word(out, "with");
			ok = shape_control(from, end, to, out);
			if (ok && i == 4 && take(from, end, '/')) {
				put(out, " /");
				ok = shape_control(from, end, to, out);
			}
		} else if (i == 4) {
			ok = false;
		}
		if (ok && i == 6)
			ok = shape_arc(from, end, out);
		if (ok == false)
			return false;
	} while (take(from, end, ','));
	return true;
}

/**
 * Read clip-path: none, or a shape and the box it refers to.
 *
 * All values that can be left out are written, so that a reader only has to
 * know one form.
 */
static bool clip_path(const char **from, const char *end, struct text *out)
{
	static const char *const boxes[] = { "border-box", "padding-box",
		"content-box", "margin-box", "fill-box", "stroke-box",
		"view-box" };
	const char *box = NULL;
	char name[64];
	bool shape = false, found, sides;
	size_t i, start, length;
	int count;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	do {
		found = false;
		for (i = 0; i < COUNT(boxes) && box == NULL; i++)
			if (take_word(from, end, boxes[i])) {
				box = boxes[i];
				found = true;
			}
		if (shape || take_function(from, end, name) == false)
			continue;
		shape = found = true;
		sides = strcmp(name, "rect") == 0 || strcmp(name, "xywh") == 0;
		put(out, sides ? "inset" : name);
		put(out, "(");
		if (strcmp(name, "inset") == 0 || sides) {
			start = out->length;
			if (sides && shape_sides(from, end, name[0] == 'r',
					out) == false)
				return false;
			count = sides ? 4 : lengths(from, end, 4, -1e9, out);
			if (count == 0 || out->failed)
				return false;
			length = out->length;
			for (; count < 4; count++) {
				const char *s = out->data + start;
				size_t k, skip = count == 3 ? 1 : 0;
				char copy[64];

				for (; skip > 0; skip--)
					s = strstr(s, " ") + 1;
				if (count == 3 && length == start)
					return false;
				k = strcspn(s, " ");
				if (memchr(s, '(', k) != NULL || k > 63)
					return false;
				memcpy(copy, s, k);
				copy[k] = '\0';
				put_word(out, copy);
			}
			if (take_word(from, end, "round")) {
				put_word(out, "round");
				if (lengths(from, end, 4, 0, out) == 0)
					return false;
				if (take(from, end, '/')) {
					put_word(out, "/");
					if (lengths(from, end, 4, 0, out) == 0)
						return false;
				}
			}
		} else if (strcmp(name, "circle") == 0 ||
				strcmp(name, "ellipse") == 0) {
			count = name[0] == 'c' ? 1 : 2;
			if (shape_radius(from, end, out) == false)
				put(out, count == 1 ? "closest-side" :
						"closest-side closest-side");
			else if (count == 2 && shape_radius(from, end, out) ==
					false)
				return false;
			put(out, " at");
			if (take_word(from, end, "at") == false)
				put(out, " 50% 50%");
			else if (shape_place(from, end, out) == false)
				return false;
		} else if (strcmp(name, "polygon") == 0) {
			if (take_word(from, end, "evenodd"))
				put(out, "evenodd");
			else if (take_word(from, end, "nonzero"))
				put(out, "nonzero");
			else
				put(out, "nonzero,");
			if (out->data[out->length - 1] != ',') {
				if (take(from, end, ',') == false)
					return false;
				put(out, ",");
			}
			do {
				if (out->data[out->length - 1] != ',')
					put(out, ",");
				if (lengths(from, end, 2, -1e9, out) != 2)
					return false;
			} while (take(from, end, ','));
		} else if (strcmp(name, "path") == 0 ? shape_path(from, end,
				out) == false : strcmp(name, "shape") != 0 ||
				shape_commands(from, end, out) == false) {
			return false;
		}
		put(out, ")");
		if (take(from, end, ')') == false)
			return false;
	} while (found);
	if (box != NULL && (shape == false || strcmp(box, "border-box") != 0))
		put_word(out, box);
	return shape || box != NULL;
}

/** Knows no names, for the check of a colour function. */
static bool no_colour(void *pw, const char *name, size_t length,
		uint32_t *colour)
{
	(void) pw;
	(void) name;
	(void) length;
	(void) colour;
	return false;
}

/** Take any name for a colour, where the result is not used. */
static bool any_colour(void *pw, const char *name, size_t length,
		uint32_t *colour)
{
	(void) pw;
	(void) name;
	(void) length;
	*colour = 0xff000000;
	return true;
}

/** Find a colour by its name for the parser of a sheet. */
static bool find_colour(void *pw, const char *name, size_t length,
		uint32_t *colour)
{
	lwc_string *string;
	css_error error;

	if (lwc_intern_string(name, length, &string) != lwc_error_ok)
		return false;
	error = css__parse_named_colour(pw, string, colour);
	lwc_string_unref(string);
	return error == CSS_OK;
}

/** Write a colour as rgb() if scripts see it like this. */
static int check_colour(const char *value, char **out);

/**
 * Read a colour.
 *
 * \param from  Updated to the end of the colour
 * \param end   End of the text
 * \param c     Context of the parser of a sheet, or NULL for the check that
 *              a script asks for. This check takes any name.
 * \param out   Text to write to
 * \return whether there was a colour
 */
static bool colour_text(const char **from, const char *end, css_language *c,
		struct text *out)
{
	const char *p, *start;
	uint32_t colour = 0;
	char s[1024], *usual = NULL;
	size_t length;
	int depth = 0;

	if (css__text_end(from, end))
		return false;
	for (p = start = *from; p < end && (depth > 0 || is_name(*p) ||
			*p == '#' || *p == '('); p++) {
		depth += *p == '(' ? 1 : *p == ')' ? -1 : 0;
		if (depth == 0 && *p == ')') {
			p++;
			break;
		}
	}
	length = p - start;
	if (length == 0 || length >= sizeof(s) || depth != 0 ||
			is_digit(*start) || *start == '-')
		return false;
	memcpy(s, start, length);
	s[length] = '\0';
	*from = p;
	if (strcasecmp(s, "currentcolor") == 0) {
		put(out, "currentcolor");
		return true;
	}
	if (c == NULL) {
		if (check_colour(s, &usual) == 1) {
			put(out, usual);
			free(usual);
			return true;
		}
		if (memchr(s, '(', length) != NULL)
			return css__read_colour(s, length, any_colour, NULL,
					&colour) != COLOUR_WRONG &&
					(put(out, s), true);
		if (s[0] == '#' || is_reserved(s) || strcasecmp(s, "auto") ==
				0 || strcasecmp(s, "none") == 0)
			return false;
		for (length = 0; s[length] != '\0'; length++)
			if (s[length] >= 'A' && s[length] <= 'Z')
				s[length] += 32;
		put(out, s);
		return true;
	}
	if (strcasecmp(s, "transparent") != 0) {
		switch (css__read_colour(s, length, find_colour, c, &colour)) {
		case COLOUR_WRONG:
			return false;
		case COLOUR_CURRENT:
			put(out, "currentcolor");
			return true;
		default:
			break;
		}
	}
	snprintf(s, sizeof(s), "#%08x", (unsigned int) colour);
	put(out, s);
	return true;
}

/** Read text-box-edge: auto, or the upper and the lower edge of letters. */
static bool text_edge(const char **from, const char *end, struct text *out)
{
	static const char *const names[] = { "ideographic-ink", "ideographic",
			"text", "cap", "ex", "alphabetic" };
	int i, k;

	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	for (i = 0; i < 6 && take_word(from, end, names[i]) == false; i++)
		;
	if (i == 6)
		return false;
	for (k = 0; k < 6 && (i == 5 || k == 3 || k == 4 ||
			take_word(from, end, names[k]) == false); k++)
		;
	if (i == 2 && k == 5) {
		put(out, "alphabetic");
		return true;
	}
	put(out, names[i]);
	if (k < 6 && k != i && (i < 3 || k != 2)) {
		put(out, " ");
		put(out, names[k]);
	}
	return true;
}

/** Read perspective: none or a length. */
static bool perspective(const char **from, const char *end, struct text *out)
{
	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	return amount(from, end, KIND_LENGTH, 0, out) != KIND_NONE;
}

/** Read perspective-origin: a place in a box. */
static bool perspective_origin(const char **from, const char *end,
		struct text *out)
{
	struct text side[2] = { { 0 } };
	const char *p = *from;
	char word[64];
	int i, at = 0;
	bool ok = true;

	for (i = 0; ok && i < 2; i++) {
		ok = css__text_word(&p, end, word);
		at = ok && (strcmp(word, "top") == 0 || strcmp(word,
				"bottom") == 0);
		ok = ok && (at == 1 || strcmp(word, "left") == 0 ||
				strcmp(word, "right") == 0) &&
				side[at].data == NULL;
		if (ok) {
			put(&side[at], word);
			put(&side[at], " ");
			ok = amount(&p, end, KIND_LP, ANY, &side[at]) !=
					KIND_NONE;
		}
	}
	if (ok) {
		put(out, side[0].data);
		put_word(out, side[1].data);
		*from = p;
	}
	free(side[0].data);
	free(side[1].data);
	return ok || place_of_origin(from, end, 2, out);
}

/** Read scrollbar-gutter: auto, or stable with both-edges. */
static bool gutter(const char **from, const char *end, struct text *out)
{
	bool both;

	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	both = take_word(from, end, "both-edges");
	if (take_word(from, end, "stable") == false)
		return false;
	both = both || take_word(from, end, "both-edges");
	put(out, both ? "stable both-edges" : "stable");
	return true;
}

/** Read overflow-clip-margin: a box and how far out of it, both optional. */
static bool clip_margin(const char **from, const char *end, struct text *out)
{
	static const char *const boxes[] = { "content-box", "padding-box",
			"border-box" };
	struct text length = { 0 };
	int box = -1, i;
	bool ok = true;

	while (ok && css__text_end(from, end) == false) {
		for (i = 0; i < 3 && box < 0; i++)
			if (take_word(from, end, boxes[i]))
				break;
		if (box < 0 && i < 3)
			box = i;
		else
			ok = length.data == NULL && amount(from, end,
					KIND_LENGTH, ANY, &length) !=
					KIND_NONE;
	}
	ok = ok && (box >= 0 || length.data != NULL);
	if (ok && box >= 0 && box != 1)
		put_word(out, boxes[box]);
	if (ok && length.data != NULL && (box < 0 || box == 1 ||
			strcmp(length.data, "0px") != 0))
		put_word(out, length.data);
	else if (ok && box == 1)
		put_word(out, "0px");
	free(length.data);
	return ok;
}

/** Read caret-color: auto or a colour, and the same for the text in it. */
static bool caret_colour(const char **from, const char *end, css_language *c,
		struct text *out)
{
	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	if (colour_text(from, end, c, out) == false)
		return false;
	if (css__text_end(from, end) || take_word(from, end, "auto"))
		return true;
	put(out, " ");
	return colour_text(from, end, c, out);
}

/** Read accent-color: auto or a colour. */
static bool accent_colour(const char **from, const char *end, css_language *c,
		struct text *out)
{
	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	return colour_text(from, end, c, out);
}

/**
 * Read one to four values of a border image, for the sides of a box.
 *
 * \param from   Updated to the end of the values
 * \param end    End of the text
 * \param kinds  What a number may stand for
 * \param word   Word that can stand for a side, or NULL
 * \param once   Word that can stand once before or after the sides, or NULL
 * \param out    Text to write to
 * \return whether the values are right
 */
static bool image_sides(const char **from, const char *end, int kinds,
		const char *word, const char *once, struct text *out)
{
	struct text side[4] = { { 0 } };
	const char *p;
	int count = 0, i;
	bool ok = true, found = once != NULL && take_word(from, end, once);

	while (ok && count < 4 && css__text_end(from, end) == false) {
		p = *from;
		if (word != NULL && take_word(from, end, word))
			put(&side[count++], word);
		else if (amount(from, end, kinds, 0, &side[count]) !=
				KIND_NONE)
			count++;
		else
			ok = false;
		if (ok == false && count > 0) {
			*from = p;
			ok = true;
			break;
		}
	}
	if (once != NULL && found == false && count > 0)
		found = take_word(from, end, once);
	if (count == 4 && strcmp(side[3].data, side[1].data) == 0)
		count = 3;
	if (count == 3 && strcmp(side[2].data, side[0].data) == 0)
		count = 2;
	if (count == 2 && strcmp(side[1].data, side[0].data) == 0)
		count = 1;
	for (i = 0; i < count; i++)
		put_word(out, side[i].data);
	if (found && count > 0)
		put_word(out, once);
	for (i = 0; i < 4; i++)
		free(side[i].data);
	return ok && count > 0;
}

/** Read border-image-repeat: one or two words. */
static bool image_repeat(const char **from, const char *end, struct text *out)
{
	static const char *const words[] = { "stretch", "repeat", "round",
			"space" };
	int i, k;

	for (i = 0; i < 4 && take_word(from, end, words[i]) == false; i++)
		;
	if (i == 4)
		return false;
	put(out, words[i]);
	for (k = 0; k < 4 && take_word(from, end, words[k]) == false; k++)
		;
	if (k < 4 && k != i)
		put_word(out, words[k]);
	return true;
}

/** Read a side of scroll-padding: auto or a size. */
static bool scroll_side(const char **from, const char *end, struct text *out)
{
	if (take_word(from, end, "auto")) {
		put(out, "auto");
		return true;
	}
	return amount(from, end, KIND_LP, 0, out) != KIND_NONE;
}

/**
 * Read a string of a few plain characters, such as the name of a feature.
 *
 * \param from   Updated to the end of the string
 * \param end    End of the text
 * \param least  Smallest number of characters
 * \param trim   Leave out spaces at the end
 * \param out    Text to write to
 * \return whether there was one, with at most 4 characters
 */
static bool short_string(const char **from, const char *end, int least,
		bool trim, struct text *out)
{
	const char *p = *from;
	int count = 0, digits, i;
	char s[4], quote, c;

	if (css__text_end(&p, end) || (*p != '"' && *p != '\''))
		return false;
	for (quote = *p++; p < end && *p != quote; count++) {
		c = *p++;
		if (c == '\\' && p < end && isxdigit((uint8_t) *p)) {
			for (c = 0, digits = 0; p < end && digits < 6 &&
					isxdigit((uint8_t) *p); digits++, p++)
				c = c * 16 + (is_digit(*p) ? *p - '0' :
						(*p | 32) - 'a' + 10);
			if (p < end && *p == ' ')
				p++;
		} else if (c == '\\' && p < end) {
			c = *p++;
		}
		if (c < ' ' || c > '~' || count == 4)
			return false;
		s[count] = c;
	}
	if (p == end || count < least)
		return false;
	while (trim && count > 1 && s[count - 1] == ' ')
		count--;
	put(out, "\"");
	for (i = 0; i < count; i++) {
		if (s[i] == '"' || s[i] == '\\')
			put(out, "\\");
		css__text_add(out, s + i, 1);
	}
	put(out, "\"");
	*from = p + 1;
	return true;
}

/** Read font-feature-settings or font-variation-settings. */
static bool font_settings(const char **from, const char *end, bool axes,
		struct text *out)
{
	const char *start;
	struct text t = { 0 };

	if (take_word(from, end, "normal")) {
		put(out, "normal");
		return true;
	}
	do {
		if (out->length > 0)
			put(out, ", ");
		if (short_string(from, end, 4, false, out) == false)
			return false;
		start = *from;
		if (axes) {
			put(out, " ");
			if (amount(from, end, KIND_NUMBER, ANY, out) ==
					KIND_NONE)
				return false;
		} else if (take_word(from, end, "off")) {
			put(out, " 0");
		} else if (take_word(from, end, "on") == false &&
				amount(from, end, KIND_NUMBER, 0, &t) !=
				KIND_NONE) {
			if (strchr(t.data, '.') != NULL && t.data[0] != 'c')
				*from = start;
			if (strcmp(t.data, "1") != 0) {
				put(out, " ");
				put(out, t.data);
			}
			t.length = 0;
		}
	} while (take(from, end, ','));
	free(t.data);
	return true;
}

/** Read a list of words of which some exclude each other, or one word. */
static bool font_words(const char **from, const char *end, const char *alone,
		const char *set, const unsigned int *masks, struct text *out)
{
	unsigned int found;

	if (take_word(from, end, "normal")) {
		put(out, "normal");
		return true;
	}
	if (alone != NULL && take_word(from, end, alone)) {
		put(out, alone);
		return true;
	}
	found = word_set(from, end, set, out);
	for (; *masks != 0; masks++)
		if (one_of(found, *masks) == false)
			return false;
	return found != 0;
}

/** Read font-variant-ligatures. */
static bool font_ligatures(const char **from, const char *end,
		struct text *out)
{
	static const unsigned int masks[] = { 3, 12, 48, 192, 0 };

	return font_words(from, end, "none", "common-ligatures "
			"no-common-ligatures discretionary-ligatures "
			"no-discretionary-ligatures historical-ligatures "
			"no-historical-ligatures contextual no-contextual",
			masks, out);
}

/** Read font-variant-numeric. */
static bool font_numeric(const char **from, const char *end, struct text *out)
{
	static const unsigned int masks[] = { 3, 12, 48, 0 };

	return font_words(from, end, NULL, "lining-nums oldstyle-nums "
			"proportional-nums tabular-nums diagonal-fractions "
			"stacked-fractions ordinal slashed-zero", masks, out);
}

/** Read font-variant-east-asian. */
static bool font_east_asian(const char **from, const char *end,
		struct text *out)
{
	static const unsigned int masks[] = { 63, 192, 0 };

	return font_words(from, end, NULL, "jis78 jis83 jis90 jis04 "
			"simplified traditional full-width proportional-width "
			"ruby", masks, out);
}

/** Read the names in a function of font-variant-alternates. */
static bool alternate_names(const char **from, const char *end, bool many,
		struct text *out)
{
	char word[64];

	do {
		if (out->data[out->length - 1] != '(')
			put(out, ", ");
		if (own_name(from, end, word) == false)
			return false;
		put(out, word);
	} while (many && take(from, end, ','));
	put(out, ")");
	return take(from, end, ')');
}

/** Read font-variant-alternates. The order of the parts is fixed. */
static bool font_alternates(const char **from, const char *end,
		struct text *out)
{
	static const char *const names[] = { "stylistic", "historical-forms",
		"styleset", "character-variant", "swash", "ornaments",
		"annotation" };
	struct text part[COUNT(names)] = { 0 };
	const char *p;
	char name[64];
	bool ok = true, any;
	int count = 0;
	size_t i;

	if (take_word(from, end, "normal")) {
		put(out, "normal");
		return true;
	}
	do {
		p = *from;
		any = false;
		if (take_word(from, end, names[1])) {
			ok = part[1].data == NULL;
			put(&part[1], names[1]);
			any = true;
		} else if (take_function(&p, end, name)) {
			for (i = 0; i < COUNT(names) && any == false; i++) {
				if (i == 1 || strcmp(names[i], name) != 0 ||
						part[i].data != NULL)
					continue;
				put(&part[i], name);
				put(&part[i], "(");
				ok = alternate_names(&p, end, i == 2 || i == 3,
						&part[i]);
				any = true;
			}
			if (any)
				*from = p;
		}
		count += any;
	} while (ok && any);
	for (i = 0; i < COUNT(names); i++) {
		if (part[i].data != NULL)
			put_word(out, part[i].data);
		free(part[i].data);
	}
	return ok && count > 0;
}

/** Read font-size-adjust. */
static bool font_adjust(const char **from, const char *end, struct text *out)
{
	static const char *const names[] = { "ex-height", "cap-height",
		"ch-width", "ic-width", "ic-height" };
	size_t i;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	for (i = 0; i < COUNT(names); i++)
		if (take_word(from, end, names[i]))
			break;
	if (i > 0 && i < COUNT(names)) {
		put(out, names[i]);
		put(out, " ");
	}
	if (take_word(from, end, "from-font")) {
		put(out, "from-font");
		return true;
	}
	return amount(from, end, KIND_NUMBER, 0, out) != KIND_NONE;
}

/** Read font-palette. Mixed palettes are kept as they are. */
static bool font_palette(const char **from, const char *end, struct text *out)
{
	static const char *const words[] = { "normal", "light", "dark" };
	const char *p;
	size_t i;

	for (i = 0; i < COUNT(words); i++) {
		if (take_word(from, end, words[i])) {
			put(out, words[i]);
			return true;
		}
	}
	if (css__text_end(from, end))
		return false;
	p = *from;
	if (end - p < 2 || p[0] != '-' || p[1] != '-')
		return false;
	while (p < end && is_name(*p))
		p++;
	css__text_add(out, *from, p - *from);
	*from = p;
	return true;
}

/** Read the name of a language, which only the language attribute sets. */
static bool language(const char **from, const char *end, struct text *out)
{
	char word[64];

	if (own_name(from, end, word) == false)
		return false;
	put(out, word);
	return true;
}

/** Read the keywords of font-stretch, which the font shorthand takes too. */
static bool font_stretch_word(const char **from, const char *end,
		struct text *out)
{
	return choice(CSS_PROP_FONT_STRETCH, from, end, out);
}

/** Read font-stretch. */
static bool font_stretch(const char **from, const char *end, struct text *out)
{
	return font_stretch_word(from, end, out) || amount(from, end,
			KIND_PERCENT, 0, out) != KIND_NONE;
}

/* exported function documented in value_text.h */
bool css__value_text(enum css_properties_e prop, const char **from,
		const char *end, struct text *out)
{
	switch (prop) {
	case CSS_PROP_GRID_TEMPLATE_COLUMNS:
	case CSS_PROP_GRID_TEMPLATE_ROWS:
		return tracks(from, end, out);
	case CSS_PROP_GRID_TEMPLATE_AREAS:
		return areas(from, end, out);
	case CSS_PROP_GRID_AUTO_COLUMNS:
	case CSS_PROP_GRID_AUTO_ROWS:
		return auto_tracks(from, end, out);
	case CSS_PROP_GRID_AUTO_FLOW:
		return auto_flow(from, end, out);
	case CSS_PROP_GRID_COLUMN_START:
	case CSS_PROP_GRID_COLUMN_END:
	case CSS_PROP_GRID_ROW_START:
	case CSS_PROP_GRID_ROW_END:
		return grid_line(from, end, out);
	case CSS_PROP_TRANSFORM:
		return transform(from, end, out);
	case CSS_PROP_TRANSFORM_ORIGIN:
		return origin(from, end, out);
	case CSS_PROP_TRANSLATE:
		return translate(from, end, out);
	case CSS_PROP_ROTATE:
		return rotate(from, end, out);
	case CSS_PROP_SCALE:
		return scale(from, end, out);
	case CSS_PROP_ASPECT_RATIO:
		return aspect_ratio(from, end, out);
	case CSS_PROP_LINE_CLAMP:
		return line_clamp(from, end, out);
	case CSS_PROP_WILL_CHANGE:
		return will_change(from, end, out);
	case CSS_PROP_CONTAINER_NAME:
		return container_name(from, end, out);
	case CSS_PROP_CONTAINER_TYPE:
		return container_type(from, end, out);
	case CSS_PROP_TEXT_DECORATION:
		return decoration_line(from, end, out);
	case CSS_PROP_TEXT_DECORATION_THICKNESS:
		return line_size(from, end, true, out);
	case CSS_PROP_TEXT_UNDERLINE_OFFSET:
		return line_size(from, end, false, out);
	case CSS_PROP_TEXT_OVERFLOW:
		return text_overflow(from, end, out);
	case CSS_PROP_TEXT_DECORATION_INSET:
		return decoration_inset(from, end, out);
	case CSS_PROP_TEXT_UNDERLINE_POSITION:
		return underline_position(from, end, out);
	case CSS_PROP_TEXT_EMPHASIS_STYLE:
		return emphasis_style(from, end, out);
	case CSS_PROP_TEXT_EMPHASIS_POSITION:
		return emphasis_position(from, end, out);
	case CSS_PROP_TAB_SIZE:
		return tab_size(from, end, out);
	case CSS_PROP_HYPHENATE_CHARACTER:
		return hyphen_text(from, end, out);
	case CSS_PROP_TEXT_INDENT:
		return indent(from, end, out);
	case CSS_PROP_TEXT_TRANSFORM:
		return text_transform(from, end, out);
	case CSS_PROP_TEXT_DECORATION_COLOR:
	case CSS_PROP_TEXT_EMPHASIS_COLOR:
		return colour_text(from, end, NULL, out);
	case CSS_PROP_CONTAIN:
		return contain(from, end, out);
	case CSS_PROP_CONTAIN_INTRINSIC_WIDTH:
	case CSS_PROP_CONTAIN_INTRINSIC_HEIGHT:
		return intrinsic(from, end, out);
	case CSS_PROP_OUTLINE_OFFSET:
		if (take_word(from, end, "inset")) {
			put(out, "inset");
			return true;
		}
		return amount(from, end, KIND_LENGTH, ANY, out) != KIND_NONE;
	case CSS_PROP_SCROLL_MARGIN_TOP:
	case CSS_PROP_SCROLL_MARGIN_RIGHT:
	case CSS_PROP_SCROLL_MARGIN_BOTTOM:
	case CSS_PROP_SCROLL_MARGIN_LEFT:
		return amount(from, end, KIND_LENGTH, ANY, out) != KIND_NONE;
	case CSS_PROP_SCROLL_PADDING_TOP:
	case CSS_PROP_SCROLL_PADDING_RIGHT:
	case CSS_PROP_SCROLL_PADDING_BOTTOM:
	case CSS_PROP_SCROLL_PADDING_LEFT:
		return scroll_side(from, end, out);
	case CSS_PROP_PERSPECTIVE:
		return perspective(from, end, out);
	case CSS_PROP_PERSPECTIVE_ORIGIN:
		return perspective_origin(from, end, out);
	case CSS_PROP_OVERFLOW_CLIP_MARGIN:
		return clip_margin(from, end, out);
	case CSS_PROP_SCROLLBAR_GUTTER:
		return gutter(from, end, out);
	case CSS_PROP_TEXT_BOX_EDGE:
		return text_edge(from, end, out);
	case CSS_PROP_CARET_COLOR:
		return caret_colour(from, end, NULL, out);
	case CSS_PROP_ACCENT_COLOR:
		return accent_colour(from, end, NULL, out);
	case CSS_PROP_BORDER_IMAGE_SLICE:
		return image_sides(from, end, KIND_NUMBER | KIND_PERCENT, NULL,
				"fill", out);
	case CSS_PROP_BORDER_IMAGE_WIDTH:
		return image_sides(from, end, KIND_NUMBER | KIND_LP, "auto",
				NULL, out);
	case CSS_PROP_BORDER_IMAGE_OUTSET:
		return image_sides(from, end, KIND_NUMBER | KIND_LENGTH, NULL,
				NULL, out);
	case CSS_PROP_BORDER_IMAGE_REPEAT:
		return image_repeat(from, end, out);
	case CSS_PROP_FONT_FEATURE_SETTINGS:
		return font_settings(from, end, false, out);
	case CSS_PROP_FONT_VARIATION_SETTINGS:
		return font_settings(from, end, true, out);
	case CSS_PROP_FONT_VARIANT_LIGATURES:
		return font_ligatures(from, end, out);
	case CSS_PROP_FONT_VARIANT_ALTERNATES:
		return font_alternates(from, end, out);
	case CSS_PROP_FONT_VARIANT_NUMERIC:
		return font_numeric(from, end, out);
	case CSS_PROP_FONT_VARIANT_EAST_ASIAN:
		return font_east_asian(from, end, out);
	case CSS_PROP_FONT_STRETCH:
		return font_stretch(from, end, out);
	case CSS_PROP_FONT_SIZE_ADJUST:
		return font_adjust(from, end, out);
	case CSS_PROP_FONT_LANGUAGE_OVERRIDE:
		if (take_word(from, end, "normal")) {
			put(out, "normal");
			return true;
		}
		return short_string(from, end, 1, true, out);
	case CSS_PROP_FONT_PALETTE:
		return font_palette(from, end, out);
	case CSS_PROP_CONTENT_LANGUAGE:
		return language(from, end, out);
	case CSS_PROP_BACKGROUND_BLEND_MODE:
	case CSS_PROP_MASK_MODE:
	case CSS_PROP_MASK_COMPOSITE:
	case CSS_PROP_MASK_ORIGIN:
	case CSS_PROP_MASK_CLIP:
		return choices_of_layers(prop, from, end, out);
	default:
		return choice(prop, from, end, out);
	}
}

/** Names of the properties that are kept as text */
static const struct {
	const char *name;
	enum css_properties_e prop;
	const char *initial;
} text_properties[] = {
	{ "grid-template-columns", CSS_PROP_GRID_TEMPLATE_COLUMNS, "none" },
	{ "grid-template-rows", CSS_PROP_GRID_TEMPLATE_ROWS, "none" },
	{ "grid-template-areas", CSS_PROP_GRID_TEMPLATE_AREAS, "none" },
	{ "grid-auto-columns", CSS_PROP_GRID_AUTO_COLUMNS, "auto" },
	{ "grid-auto-rows", CSS_PROP_GRID_AUTO_ROWS, "auto" },
	{ "grid-auto-flow", CSS_PROP_GRID_AUTO_FLOW, "row" },
	{ "grid-column-start", CSS_PROP_GRID_COLUMN_START, "auto" },
	{ "grid-column-end", CSS_PROP_GRID_COLUMN_END, "auto" },
	{ "grid-row-start", CSS_PROP_GRID_ROW_START, "auto" },
	{ "grid-row-end", CSS_PROP_GRID_ROW_END, "auto" },
	{ "transform", CSS_PROP_TRANSFORM, "none" },
	{ "transform-origin", CSS_PROP_TRANSFORM_ORIGIN, "" },
	{ "translate", CSS_PROP_TRANSLATE, "none" },
	{ "rotate", CSS_PROP_ROTATE, "none" },
	{ "scale", CSS_PROP_SCALE, "none" },
	{ "aspect-ratio", CSS_PROP_ASPECT_RATIO, "auto" },
	{ "object-fit", CSS_PROP_OBJECT_FIT, "fill" },
	{ "text-overflow", CSS_PROP_TEXT_OVERFLOW, "clip" },
	{ "overflow-wrap", CSS_PROP_OVERFLOW_WRAP, "normal" },
	{ "word-break", CSS_PROP_WORD_BREAK, "normal" },
	{ "pointer-events", CSS_PROP_POINTER_EVENTS, "auto" },
	{ "mix-blend-mode", CSS_PROP_MIX_BLEND_MODE, "normal" },
	{ "isolation", CSS_PROP_ISOLATION, "auto" },
	{ "appearance", CSS_PROP_APPEARANCE, "none" },
	{ "line-clamp", CSS_PROP_LINE_CLAMP, "none" },
	{ "clip-path", CSS_PROP_CLIP_PATH, "none" },
	{ "container-type", CSS_PROP_CONTAINER_TYPE, "normal" },
	{ "container-name", CSS_PROP_CONTAINER_NAME, "none" },
	{ "white-space-collapse", CSS_PROP_WHITE_SPACE_COLLAPSE, "collapse" },
	{ "text-wrap-mode", CSS_PROP_TEXT_WRAP_MODE, "wrap" },
	{ "text-wrap-style", CSS_PROP_TEXT_WRAP_STYLE, "auto" },
	{ "text-align", CSS_PROP_TEXT_ALIGN, "start" },
	{ "text-align-last", CSS_PROP_TEXT_ALIGN_LAST, "auto" },
	{ "text-justify", CSS_PROP_TEXT_JUSTIFY, "auto" },
	{ "text-indent", CSS_PROP_TEXT_INDENT, "0px" },
	{ "text-transform", CSS_PROP_TEXT_TRANSFORM, "none" },
	{ "tab-size", CSS_PROP_TAB_SIZE, "8" },
	{ "line-break", CSS_PROP_LINE_BREAK, "auto" },
	{ "hyphens", CSS_PROP_HYPHENS, "manual" },
	{ "hyphenate-character", CSS_PROP_HYPHENATE_CHARACTER, "auto" },
	{ "text-decoration-line", CSS_PROP_TEXT_DECORATION, "none" },
	{ "text-decoration-style", CSS_PROP_TEXT_DECORATION_STYLE, "solid" },
	{ "text-decoration-color", CSS_PROP_TEXT_DECORATION_COLOR,
			"currentcolor" },
	{ "text-decoration-thickness", CSS_PROP_TEXT_DECORATION_THICKNESS,
			"auto" },
	{ "text-decoration-skip-ink", CSS_PROP_TEXT_DECORATION_SKIP_INK,
			"auto" },
	{ "text-underline-offset", CSS_PROP_TEXT_UNDERLINE_OFFSET, "auto" },
	{ "text-decoration-inset", CSS_PROP_TEXT_DECORATION_INSET, "0px" },
	{ "text-shadow", CSS_PROP_TEXT_SHADOW, "none" },
	{ "text-underline-position", CSS_PROP_TEXT_UNDERLINE_POSITION,
			"auto" },
	{ "text-emphasis-style", CSS_PROP_TEXT_EMPHASIS_STYLE, "none" },
	{ "text-emphasis-color", CSS_PROP_TEXT_EMPHASIS_COLOR,
			"currentcolor" },
	{ "text-emphasis-position", CSS_PROP_TEXT_EMPHASIS_POSITION, "over" },
	{ "contain", CSS_PROP_CONTAIN, "none" },
	{ "contain-intrinsic-width", CSS_PROP_CONTAIN_INTRINSIC_WIDTH,
		"none" },
	{ "contain-intrinsic-height", CSS_PROP_CONTAIN_INTRINSIC_HEIGHT,
		"none" },
	{ "resize", CSS_PROP_RESIZE, "none" },
	{ "user-select", CSS_PROP_USER_SELECT, "auto" },
	{ "image-orientation", CSS_PROP_IMAGE_ORIENTATION, "from-image" },
	{ "caret-color", CSS_PROP_CARET_COLOR, "auto" },
	{ "scrollbar-width", CSS_PROP_SCROLLBAR_WIDTH, "auto" },
	{ "scrollbar-gutter", CSS_PROP_SCROLLBAR_GUTTER, "auto" },
	{ "transform-box", CSS_PROP_TRANSFORM_BOX, "view-box" },
	{ "transform-style", CSS_PROP_TRANSFORM_STYLE, "flat" },
	{ "backface-visibility", CSS_PROP_BACKFACE_VISIBILITY, "visible" },
	{ "perspective-origin", CSS_PROP_PERSPECTIVE_ORIGIN, "50% 50%" },
	{ "perspective", CSS_PROP_PERSPECTIVE, "none" },
	{ "scroll-padding-left", CSS_PROP_SCROLL_PADDING_LEFT, "auto" },
	{ "scroll-padding-bottom", CSS_PROP_SCROLL_PADDING_BOTTOM, "auto" },
	{ "scroll-padding-right", CSS_PROP_SCROLL_PADDING_RIGHT, "auto" },
	{ "scroll-padding-top", CSS_PROP_SCROLL_PADDING_TOP, "auto" },
	{ "scroll-margin-left", CSS_PROP_SCROLL_MARGIN_LEFT, "0px" },
	{ "scroll-margin-bottom", CSS_PROP_SCROLL_MARGIN_BOTTOM, "0px" },
	{ "scroll-margin-right", CSS_PROP_SCROLL_MARGIN_RIGHT, "0px" },
	{ "scroll-margin-top", CSS_PROP_SCROLL_MARGIN_TOP, "0px" },
	{ "scroll-behavior", CSS_PROP_SCROLL_BEHAVIOR, "auto" },
	{ "font-synthesis-position", CSS_PROP_FONT_SYNTHESIS_POSITION, "auto" },
	{ "font-synthesis-small-caps", CSS_PROP_FONT_SYNTHESIS_SMALL_CAPS, "auto" },
	{ "font-synthesis-style", CSS_PROP_FONT_SYNTHESIS_STYLE, "auto" },
	{ "font-synthesis-weight", CSS_PROP_FONT_SYNTHESIS_WEIGHT, "auto" },
	{ "font-palette", CSS_PROP_FONT_PALETTE, "normal" },
	{ "font-language-override", CSS_PROP_FONT_LANGUAGE_OVERRIDE, "normal" },
	{ "font-size-adjust", CSS_PROP_FONT_SIZE_ADJUST, "none" },
	{ "font-stretch", CSS_PROP_FONT_STRETCH, "normal" },
	{ "font-variant-emoji", CSS_PROP_FONT_VARIANT_EMOJI, "normal" },
	{ "font-variant-position", CSS_PROP_FONT_VARIANT_POSITION, "normal" },
	{ "font-variant-east-asian", CSS_PROP_FONT_VARIANT_EAST_ASIAN, "normal" },
	{ "font-variant-numeric", CSS_PROP_FONT_VARIANT_NUMERIC, "normal" },
	{ "font-variant-alternates", CSS_PROP_FONT_VARIANT_ALTERNATES, "normal" },
	{ "font-variant-caps", CSS_PROP_FONT_VARIANT_CAPS, "normal" },
	{ "font-variant-ligatures", CSS_PROP_FONT_VARIANT_LIGATURES, "normal" },
	{ "font-optical-sizing", CSS_PROP_FONT_OPTICAL_SIZING, "auto" },
	{ "font-variation-settings", CSS_PROP_FONT_VARIATION_SETTINGS, "normal" },
	{ "font-feature-settings", CSS_PROP_FONT_FEATURE_SETTINGS, "normal" },
	{ "font-kerning", CSS_PROP_FONT_KERNING, "auto" },
	{ "content-language", CSS_PROP_CONTENT_LANGUAGE, "auto" },
	{ "text-box-edge", CSS_PROP_TEXT_BOX_EDGE, "auto" },
	{ "text-box-trim", CSS_PROP_TEXT_BOX_TRIM, "none" },
	{ "content-visibility", CSS_PROP_CONTENT_VISIBILITY, "visible" },
	{ "background-blend-mode", CSS_PROP_BACKGROUND_BLEND_MODE, "normal" },
	{ "mask-composite", CSS_PROP_MASK_COMPOSITE, "add" },
	{ "mask-mode", CSS_PROP_MASK_MODE, "match-source" },
	{ "mask-clip", CSS_PROP_MASK_CLIP, "border-box" },
	{ "mask-origin", CSS_PROP_MASK_ORIGIN, "border-box" },
	{ "filter", CSS_PROP_FILTER, "none" },
	{ "backdrop-filter", CSS_PROP_BACKDROP_FILTER, "none" },
	{ "will-change", CSS_PROP_WILL_CHANGE, "auto" },
	{ "overflow-clip-margin", CSS_PROP_OVERFLOW_CLIP_MARGIN, "0px" },
	{ "text-orientation", CSS_PROP_TEXT_ORIENTATION, "mixed" },
	{ "border-image-repeat", CSS_PROP_BORDER_IMAGE_REPEAT, "stretch" },
	{ "border-image-outset", CSS_PROP_BORDER_IMAGE_OUTSET, "0" },
	{ "border-image-width", CSS_PROP_BORDER_IMAGE_WIDTH, "1" },
	{ "border-image-slice", CSS_PROP_BORDER_IMAGE_SLICE, "100%" },
	{ "baseline-source", CSS_PROP_BASELINE_SOURCE, "auto" },
	{ "field-sizing", CSS_PROP_FIELD_SIZING, "fixed" },
	{ "accent-color", CSS_PROP_ACCENT_COLOR, "auto" },
	{ "outline-offset", CSS_PROP_OUTLINE_OFFSET, "0px" }
};

/** Values that are numbers in a style, not text */
static const struct {
	enum css_properties_e prop;
	const char *word;
	uint16_t value;
} numbers[] = {
	{ CSS_PROP_WHITE_SPACE_COLLAPSE, "preserve",
			WHITE_SPACE_COLLAPSE_PRESERVE },
	{ CSS_PROP_WHITE_SPACE_COLLAPSE, "preserve-breaks",
			WHITE_SPACE_COLLAPSE_PRESERVE_BREAKS },
	{ CSS_PROP_WHITE_SPACE_COLLAPSE, "break-spaces",
			WHITE_SPACE_COLLAPSE_BREAK_SPACES },
	{ CSS_PROP_TEXT_WRAP_MODE, "nowrap", TEXT_WRAP_MODE_NOWRAP },
	{ CSS_PROP_TEXT_ALIGN, "start", TEXT_ALIGN_START },
	{ CSS_PROP_TEXT_ALIGN, "end", TEXT_ALIGN_END },
	{ CSS_PROP_TEXT_ALIGN, "left", TEXT_ALIGN_LEFT },
	{ CSS_PROP_TEXT_ALIGN, "right", TEXT_ALIGN_RIGHT },
	{ CSS_PROP_TEXT_ALIGN, "center", TEXT_ALIGN_CENTER },
	{ CSS_PROP_TEXT_ALIGN, "justify", TEXT_ALIGN_JUSTIFY },
	{ CSS_PROP_TEXT_ALIGN, "match-parent", TEXT_ALIGN_MATCH_PARENT },
	{ CSS_PROP_TEXT_ALIGN, "-libcss-left", TEXT_ALIGN_LIBCSS_LEFT },
	{ CSS_PROP_TEXT_ALIGN, "-libcss-center", TEXT_ALIGN_LIBCSS_CENTER },
	{ CSS_PROP_TEXT_ALIGN, "-libcss-right", TEXT_ALIGN_LIBCSS_RIGHT },
	{ CSS_PROP_TEXT_TRANSFORM, "none", TEXT_TRANSFORM_NONE },
	{ CSS_PROP_TEXT_TRANSFORM, "math-auto", TEXT_TRANSFORM_NONE },
	{ CSS_PROP_TEXT_TRANSFORM, "capitalize", TEXT_TRANSFORM_CAPITALIZE },
	{ CSS_PROP_TEXT_TRANSFORM, "uppercase", TEXT_TRANSFORM_UPPERCASE },
	{ CSS_PROP_TEXT_TRANSFORM, "lowercase", TEXT_TRANSFORM_LOWERCASE },
	{ CSS_PROP_TEXT_TRANSFORM, "full-width", TEXT_TRANSFORM_FULL_WIDTH },
	{ CSS_PROP_TEXT_TRANSFORM, "full-size-kana",
			TEXT_TRANSFORM_FULL_SIZE_KANA },
	{ CSS_PROP_TEXT_DECORATION, "underline", TEXT_DECORATION_UNDERLINE },
	{ CSS_PROP_TEXT_DECORATION, "overline", TEXT_DECORATION_OVERLINE },
	{ CSS_PROP_TEXT_DECORATION, "line-through",
			TEXT_DECORATION_LINE_THROUGH },
	{ CSS_PROP_TEXT_DECORATION, "blink", TEXT_DECORATION_BLINK },
	{ CSS_PROP_TEXT_DECORATION, "spelling-error",
			TEXT_DECORATION_UNDERLINE },
	{ CSS_PROP_TEXT_DECORATION, "grammar-error",
			TEXT_DECORATION_UNDERLINE }
};

/** Whether the value of a property is a number in a style. */
static bool is_numbered(enum css_properties_e prop)
{
	return prop == CSS_PROP_WHITE_SPACE_COLLAPSE ||
			prop == CSS_PROP_TEXT_WRAP_MODE ||
			prop == CSS_PROP_TEXT_ALIGN ||
			prop == CSS_PROP_TEXT_TRANSFORM ||
			prop == CSS_PROP_TEXT_DECORATION;
}

/** Get the number of a value that is not kept as text. */
static uint16_t number_of(enum css_properties_e prop, const char *value)
{
	uint16_t result = 0;
	size_t length, i;

	for (; *value != '\0'; value += length + (value[length] == ' ')) {
		length = strcspn(value, " ");
		for (i = 0; i < COUNT(numbers); i++)
			if (numbers[i].prop == prop &&
					strlen(numbers[i].word) == length &&
					strncmp(numbers[i].word, value,
					length) == 0)
				result |= numbers[i].value;
	}
	return result;
}

/** Whether a value is the initial one, which is not kept. */
static bool is_initial(enum css_properties_e prop, const char *value)
{
	size_t i;

	for (i = 0; i < COUNT(text_properties); i++)
		if (text_properties[i].prop == prop)
			return strcmp(text_properties[i].initial, value) == 0;
	return false;
}

/** Write a value to the bytecode. */
static css_error append(css_language *c, css_style *result,
		enum css_properties_e prop, const char *value)
{
	lwc_string *string;
	uint32_t index;
	css_error error;

	if (is_numbered(prop))
		return css__stylesheet_style_appendOPV(result, prop, 0,
				number_of(prop, value));
	if (is_initial(prop, value))
		return css__stylesheet_style_appendOPV(result, prop, 0,
				VALUE_TEXT_INITIAL);
	if (lwc_intern_string(value, strlen(value), &string) != lwc_error_ok)
		return CSS_NOMEM;
	error = css__stylesheet_string_add(c->sheet, string, &index);
	if (error != CSS_OK)
		return error;
	error = css__stylesheet_style_appendOPV(result, prop, 0,
			VALUE_TEXT_SET);
	if (error != CSS_OK)
		return error;
	return css__stylesheet_style_append(result, index);
}

/** Write a string with quotes around it. */
static void put_string(struct text *t, lwc_string *string)
{
	const char *s = lwc_string_data(string);
	size_t length = lwc_string_length(string), from = 0, i;

	put(t, "\"");
	for (i = 0; i < length; i++) {
		if (s[i] != '"' && s[i] != '\\')
			continue;
		css__text_add(t, s + from, i - from);
		put(t, "\\");
		from = i;
	}
	css__text_add(t, s + from, length - from);
	put(t, "\"");
}

/**
 * Write the tokens of a value as text.
 *
 * \param vector  Tokens
 * \param ctx     Updated to the end of the value
 * \param t       Text to add to
 * \return CSS_OK, CSS_INVALID or CSS_NOMEM
 */
static css_error gather(const parserutils_vector *vector, int32_t *ctx,
		struct text *t)
{
	const css_token *token;

	while ((token = parserutils_vector_peek(vector, *ctx)) != NULL &&
			tokenIsChar(token, '!') == false) {
		switch (token->type) {
		case CSS_TOKEN_STRING:
			put_string(t, token->idata);
			break;
		case CSS_TOKEN_HASH:
		case CSS_TOKEN_IDENT:
		case CSS_TOKEN_CHAR:
		case CSS_TOKEN_NUMBER:
		case CSS_TOKEN_DIMENSION:
		case CSS_TOKEN_PERCENTAGE:
		case CSS_TOKEN_FUNCTION:
			if (token->type == CSS_TOKEN_HASH)
				put(t, "#");
			css__text_add(t, lwc_string_data(token->idata),
					lwc_string_length(token->idata));
			if (token->type == CSS_TOKEN_PERCENTAGE)
				put(t, "%");
			if (token->type == CSS_TOKEN_FUNCTION)
				put(t, "(");
			break;
		case CSS_TOKEN_S:
			put(t, " ");
			break;
		case CSS_TOKEN_URI:
			put(t, "url(\"");
			css__text_add(t, lwc_string_data(token->idata),
					lwc_string_length(token->idata));
			put(t, "\")");
			break;
		default:
			return CSS_INVALID;
		}
		parserutils_vector_iterate(vector, ctx);
	}
	put(t, "");
	return t->failed ? CSS_NOMEM : CSS_OK;
}

/** Give the same inherit or initial to some properties. */
static css_error append_flag(css_style *result, enum flag_value flag,
		const enum css_properties_e *props, int count)
{
	css_error error = CSS_OK;
	int i;

	for (i = 0; error == CSS_OK && i < count; i++)
		error = css_stylesheet_style_flag_value(result, flag,
				props[i]);
	return error;
}

/** Values of the parts of a shorthand, NULL for the initial value */
struct parts {
	int count;
	const enum css_properties_e *props;
	struct text value[7];
	css_language *c; /**< parser of a sheet, NULL in a check */
};

/** Read a shorthand into its parts. */
typedef bool (*split_fn)(const char **from, const char *end,
		struct parts *parts);

/**
 * Parse a property that is kept as text, or a shorthand of them.
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context
 * \param result  Resulting style
 * \param props   Properties that get a value
 * \param count   Number of properties
 * \param split   Function that reads a shorthand, NULL for one property
 * \return CSS_OK on success, CSS_NOMEM on memory exhaustion, CSS_INVALID if
 *         the input is not valid
 */
static css_error parse_text(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_style *result,
		const enum css_properties_e *props, int count, split_fn split)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	struct parts parts = { .count = count, .props = props,
			.c = c };
	struct text t = { 0 };
	enum flag_value flag;
	int32_t orig_ctx = *ctx;
	const char *from, *end;
	css_error error;
	bool ok;
	int i;

	if (token == NULL)
		return CSS_INVALID;
	flag = get_css_flag_value(c, token);
	if (flag != FLAG_VALUE__NONE) {
		parserutils_vector_iterate(vector, ctx);
		return append_flag(result, flag, props, count);
	}
	error = gather(vector, ctx, &t);
	if (error == CSS_OK) {
		from = t.data;
		end = t.data + t.length;
		ok = split != NULL ? split(&from, end, &parts) :
				props[0] == CSS_PROP_CARET_COLOR ?
				caret_colour(&from, end, c, &parts.value[0]) :
				props[0] == CSS_PROP_ACCENT_COLOR ?
				accent_colour(&from, end, c, &parts.value[0]) :
				props[0] == CSS_PROP_TEXT_DECORATION_COLOR ||
				props[0] == CSS_PROP_TEXT_EMPHASIS_COLOR ?
				colour_text(&from, end, c, &parts.value[0]) :
				css__value_text(props[0], &from, end,
				&parts.value[0]);
		if (ok == false || css__text_end(&from, end) == false)
			error = CSS_INVALID;
	}
	for (i = 0; i < count; i++) {
		if (error == CSS_OK && parts.value[i].failed)
			error = CSS_NOMEM;
		if (error == CSS_OK)
			error = parts.value[i].data == NULL ?
					css__stylesheet_style_appendOPV(result,
					props[i], 0, VALUE_TEXT_INITIAL) :
					append(c, result, props[i],
					parts.value[i].data);
		free(parts.value[i].data);
	}
	free(t.data);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}

/* exported function documented in value_text.h */
css_error css__style_append_text(css_language *c, css_style *result,
		enum css_properties_e prop, const char *value)
{
	return value == NULL ? css__stylesheet_style_appendOPV(result, prop, 0,
			VALUE_TEXT_INITIAL) : append(c, result, prop, value);
}

/* exported function documented in parse/properties/utils.h */
css_error css__style_check_text(css_language *c, css_style *result,
		uint32_t prop, const char *value)
{
	const char *from = value, *end = value + strlen(value);
	struct text t = { 0 };
	css_error error = CSS_INVALID;

	if (css__value_text(prop, &from, end, &t) && css__text_end(&from, end))
		error = t.failed ? CSS_NOMEM : append(c, result, prop, t.data);
	free(t.data);
	return error;
}

/* exported function documented in value_text.h */
css_error css__parse_value_text(enum css_properties_e prop,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **result)
{
	struct text t = { 0 }, value = { 0 };
	int32_t orig_ctx = *ctx;
	const char *from, *end;
	css_error error = gather(vector, ctx, &t);

	if (error == CSS_OK) {
		from = t.data;
		end = t.data + t.length;
		if (css__value_text(prop, &from, end, &value) == false ||
				css__text_end(&from, end) == false)
			error = CSS_INVALID;
		else if (value.failed || lwc_intern_string(value.data,
				value.length, result) != lwc_error_ok)
			error = CSS_NOMEM;
	}
	free(value.data);
	free(t.data);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}

#define TEXT_PROPERTY(name, prop)					\
css_error css__parse_##name(css_language *c,				\
		const parserutils_vector *vector, int32_t *ctx,		\
		css_style *result)					\
{									\
	static const enum css_properties_e props[] = { prop };		\
	return parse_text(c, vector, ctx, result, props, 1, NULL);	\
}

TEXT_PROPERTY(grid_template_columns, CSS_PROP_GRID_TEMPLATE_COLUMNS)
TEXT_PROPERTY(grid_template_rows, CSS_PROP_GRID_TEMPLATE_ROWS)
TEXT_PROPERTY(grid_template_areas, CSS_PROP_GRID_TEMPLATE_AREAS)
TEXT_PROPERTY(grid_auto_columns, CSS_PROP_GRID_AUTO_COLUMNS)
TEXT_PROPERTY(grid_auto_rows, CSS_PROP_GRID_AUTO_ROWS)
TEXT_PROPERTY(grid_auto_flow, CSS_PROP_GRID_AUTO_FLOW)
TEXT_PROPERTY(grid_column_start, CSS_PROP_GRID_COLUMN_START)
TEXT_PROPERTY(grid_column_end, CSS_PROP_GRID_COLUMN_END)
TEXT_PROPERTY(grid_row_start, CSS_PROP_GRID_ROW_START)
TEXT_PROPERTY(grid_row_end, CSS_PROP_GRID_ROW_END)
TEXT_PROPERTY(transform, CSS_PROP_TRANSFORM)
TEXT_PROPERTY(transform_origin, CSS_PROP_TRANSFORM_ORIGIN)
TEXT_PROPERTY(translate, CSS_PROP_TRANSLATE)
TEXT_PROPERTY(rotate, CSS_PROP_ROTATE)
TEXT_PROPERTY(scale, CSS_PROP_SCALE)
TEXT_PROPERTY(aspect_ratio, CSS_PROP_ASPECT_RATIO)
TEXT_PROPERTY(object_fit, CSS_PROP_OBJECT_FIT)
TEXT_PROPERTY(text_overflow, CSS_PROP_TEXT_OVERFLOW)
TEXT_PROPERTY(overflow_wrap, CSS_PROP_OVERFLOW_WRAP)
TEXT_PROPERTY(word_break, CSS_PROP_WORD_BREAK)
TEXT_PROPERTY(pointer_events, CSS_PROP_POINTER_EVENTS)
TEXT_PROPERTY(mix_blend_mode, CSS_PROP_MIX_BLEND_MODE)
TEXT_PROPERTY(isolation, CSS_PROP_ISOLATION)
TEXT_PROPERTY(appearance, CSS_PROP_APPEARANCE)
TEXT_PROPERTY(line_clamp, CSS_PROP_LINE_CLAMP)
TEXT_PROPERTY(container_type, CSS_PROP_CONTAINER_TYPE)
TEXT_PROPERTY(container_name, CSS_PROP_CONTAINER_NAME)
TEXT_PROPERTY(white_space_collapse, CSS_PROP_WHITE_SPACE_COLLAPSE)
TEXT_PROPERTY(text_wrap_mode, CSS_PROP_TEXT_WRAP_MODE)
TEXT_PROPERTY(text_wrap_style, CSS_PROP_TEXT_WRAP_STYLE)
TEXT_PROPERTY(text_align, CSS_PROP_TEXT_ALIGN)
TEXT_PROPERTY(text_align_last, CSS_PROP_TEXT_ALIGN_LAST)
TEXT_PROPERTY(text_transform, CSS_PROP_TEXT_TRANSFORM)
TEXT_PROPERTY(tab_size, CSS_PROP_TAB_SIZE)
TEXT_PROPERTY(line_break, CSS_PROP_LINE_BREAK)
TEXT_PROPERTY(hyphens, CSS_PROP_HYPHENS)
TEXT_PROPERTY(hyphenate_character, CSS_PROP_HYPHENATE_CHARACTER)
TEXT_PROPERTY(text_decoration_line, CSS_PROP_TEXT_DECORATION)
TEXT_PROPERTY(text_decoration_style, CSS_PROP_TEXT_DECORATION_STYLE)
TEXT_PROPERTY(text_decoration_thickness, CSS_PROP_TEXT_DECORATION_THICKNESS)
TEXT_PROPERTY(text_decoration_skip_ink, CSS_PROP_TEXT_DECORATION_SKIP_INK)
TEXT_PROPERTY(text_underline_offset, CSS_PROP_TEXT_UNDERLINE_OFFSET)
TEXT_PROPERTY(text_decoration_inset, CSS_PROP_TEXT_DECORATION_INSET)
TEXT_PROPERTY(text_underline_position, CSS_PROP_TEXT_UNDERLINE_POSITION)
TEXT_PROPERTY(text_emphasis_style, CSS_PROP_TEXT_EMPHASIS_STYLE)
TEXT_PROPERTY(text_emphasis_position, CSS_PROP_TEXT_EMPHASIS_POSITION)

/** Read white-space. */
static bool split_white_space(const char **from, const char *end,
		struct parts *parts)
{
	static const struct {
		const char *name;
		const char *collapse;
		const char *mode;
	} values[] = {
		{ "normal", NULL, NULL },
		{ "pre", "preserve", "nowrap" },
		{ "pre-wrap", "preserve", NULL },
		{ "pre-line", "preserve-breaks", NULL }
	};
	const char *p = *from;
	int seen = 0;
	size_t i;

	for (i = 0; i < COUNT(values); i++) {
		if (take_word(from, end, values[i].name) == false)
			continue;
		if (values[i].collapse != NULL)
			put(&parts->value[0], values[i].collapse);
		if (values[i].mode != NULL)
			put(&parts->value[1], values[i].mode);
		return true;
	}
	for (; css__text_end(&p, end) == false; seen++) {
		if (parts->value[0].data == NULL && choice(
				CSS_PROP_WHITE_SPACE_COLLAPSE, &p, end,
				&parts->value[0]))
			*from = p;
		else if (parts->value[1].data == NULL && choice(
				CSS_PROP_TEXT_WRAP_MODE, from, end,
				&parts->value[1]))
			p = *from;
		else
			return false;
	}
	*from = p;
	return seen > 0;
}

/** Read text-wrap. */
static bool split_wrap(const char **from, const char *end,
		struct parts *parts)
{
	const char *p;
	int seen = 0;

	for (; css__text_end(from, end) == false; seen++, *from = p) {
		p = *from;
		if (parts->value[0].data == NULL && choice(
				CSS_PROP_TEXT_WRAP_MODE, &p, end,
				&parts->value[0]))
			continue;
		p = *from;
		if (parts->value[1].data != NULL || choice(
				CSS_PROP_TEXT_WRAP_STYLE, &p, end,
				&parts->value[1]) == false)
			return false;
	}
	return seen > 0;
}

/** Read one word or function that a property takes besides normal and none. */
static bool first_word(const char **from, const char *end,
		enum css_properties_e prop, struct text *out)
{
	const char *p = *from, *stop, *q;
	char name[64];

	if (css__text_end(&p, end))
		return false;
	q = p;
	if (take_function(&q, end, name)) {
		stop = memchr(q, ')', end - q);
		stop = stop == NULL ? end : stop + 1;
	} else if (css__text_word(&q, end, name)) {
		if (strcasecmp(name, "normal") == 0 || strcasecmp(name,
				"none") == 0)
			return false;
		stop = q;
	} else {
		return false;
	}
	if (css__value_text(prop, &p, stop, out) == false || p != stop)
		return false;
	*from = p;
	return true;
}

/** Read a part of a shorthand if it did not come yet. */
static bool take_part(const char **from, const char *end,
		struct parts *parts, int i, enum css_properties_e prop)
{
	const char *p = *from;
	struct text t = { 0 };
	bool ok;

	if (parts->value[i].data != NULL)
		return false;
	ok = prop == CSS_PROP_TEXT_DECORATION_COLOR ? colour_text(&p, end,
			parts->c, &t) : css__value_text(prop, &p, end, &t);
	if (ok == false) {
		free(t.data);
		return false;
	}
	parts->value[i] = t;
	*from = p;
	return true;
}

/** Read text-decoration. The parts are line, thickness, style and colour. */
static bool split_decoration(const char **from, const char *end,
		struct parts *parts)
{
	int seen = 0;

	for (; css__text_end(from, end) == false; seen++)
		if (take_part(from, end, parts, 0,
				CSS_PROP_TEXT_DECORATION) == false &&
				take_part(from, end, parts, 1,
				CSS_PROP_TEXT_DECORATION_THICKNESS) == false &&
				take_part(from, end, parts, 2,
				CSS_PROP_TEXT_DECORATION_STYLE) == false &&
				take_part(from, end, parts, 3,
				CSS_PROP_TEXT_DECORATION_COLOR) == false)
			return false;
	return seen > 0;
}

/** Read text-box. The parts are the sides to trim and the edges. */
static bool split_text_box(const char **from, const char *end,
		struct parts *parts)
{
	int seen = 0;

	if (take_word(from, end, "normal"))
		return true;
	for (; css__text_end(from, end) == false; seen++)
		if (take_part(from, end, parts, 0, CSS_PROP_TEXT_BOX_TRIM) ==
				false && take_part(from, end, parts, 1,
				CSS_PROP_TEXT_BOX_EDGE) == false)
			return false;
	if (seen > 0 && parts->value[0].data == NULL)
		put(&parts->value[0], "trim-both");
	return seen > 0;
}

/** Read text-emphasis. The parts are the style and the colour. */
static bool split_emphasis(const char **from, const char *end,
		struct parts *parts)
{
	int seen = 0;

	for (; css__text_end(from, end) == false; seen++)
		if (take_part(from, end, parts, 0,
				CSS_PROP_TEXT_EMPHASIS_STYLE) == false &&
				take_part(from, end, parts, 1,
				CSS_PROP_TEXT_DECORATION_COLOR) == false)
			return false;
	return seen > 0;
}

/**
 * Read font-variant. The parts are the ligatures, the capitals, the
 * alternates, the numbers, East Asian letters, the position and the emoji.
 */
static bool split_font_variant(const char **from, const char *end,
		struct parts *parts)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_FONT_VARIANT_LIGATURES, CSS_PROP_FONT_VARIANT_CAPS,
		CSS_PROP_FONT_VARIANT_ALTERNATES, CSS_PROP_FONT_VARIANT_NUMERIC,
		CSS_PROP_FONT_VARIANT_EAST_ASIAN,
		CSS_PROP_FONT_VARIANT_POSITION, CSS_PROP_FONT_VARIANT_EMOJI };
	struct text all[COUNT(props)] = { 0 };
	const char *p;
	bool ok = true, any = true;
	size_t i;

	if (take_word(from, end, "normal"))
		return true;
	if (take_word(from, end, "none")) {
		put(&parts->value[0], "none");
		return true;
	}
	while (ok && any && css__text_end(from, end) == false) {
		any = false;
		for (i = 0; ok && any == false && i < COUNT(props); i++) {
			struct text word = { 0 };

			p = *from;
			if (first_word(&p, end, props[i], &word)) {
				put_word(&all[i], word.data);
				*from = p;
				any = true;
			}
			free(word.data);
		}
	}
	for (i = 0; i < COUNT(props); i++) {
		p = all[i].data;
		if (p != NULL && any)
			ok = ok && css__value_text(props[i], &p, p +
					all[i].length, &parts->value[i]) &&
					css__text_end(&p, all[i].data +
					all[i].length);
		free(all[i].data);
	}
	return ok && any;
}

/** Read font-synthesis. */
static bool split_font_synthesis(const char **from, const char *end,
		struct parts *parts)
{
	struct text t = { 0 };
	unsigned int found = 0;
	size_t i;

	if (take_word(from, end, "none") == false) {
		found = word_set(from, end, "weight style small-caps position",
				&t);
		free(t.data);
		if (found == 0)
			return false;
	}
	for (i = 0; i < 4; i++)
		if ((found >> i & 1) == 0)
			put(&parts->value[i], "none");
	return true;
}

/**
 * Read one shadow of a text.
 *
 * \param out  updated with the colour and three lengths, or for a check only
 *             with the parts that are there
 */
static bool one_shadow(const char **from, const char *end, css_language *c,
		struct text *out)
{
	struct text colour = { 0 }, lengths = { 0 };
	const char *p = *from;
	int count = 0;
	bool ok = colour_text(&p, end, c, &colour);

	if (ok)
		*from = p;
	while (count < 3 && amount(from, end, KIND_LENGTH, count < 2 ? ANY : 0,
			&lengths) != KIND_NONE) {
		count++;
		put(&lengths, " ");
	}
	p = *from;
	if (ok == false && colour_text(&p, end, c, &colour))
		*from = p;
	if (count == 2 && c != NULL)
		put(&lengths, "0px ");
	if (count >= 2 && (colour.length > 0 || c != NULL)) {
		put(out, colour.length > 0 ? colour.data : "currentcolor");
		put(out, " ");
	}
	if (count >= 2)
		css__text_add(out, lengths.data, lengths.length - 1);
	free(colour.data);
	free(lengths.data);
	return count >= 2;
}

/** Read text-shadow. */
static bool split_shadow(const char **from, const char *end,
		struct parts *parts)
{
	struct text *out = &parts->value[0];

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	while (one_shadow(from, end, parts->c, out)) {
		if (css__text_end(from, end))
			return true;
		if (**from != ',')
			return false;
		(*from)++;
		put(out, ", ");
	}
	return false;
}

/** Functions of a filter with one number, and their kinds of numbers */
static const struct {
	const char *name;
	int kinds;
	double most;		/**< Largest value */
	const char *usual;	/**< Value without an argument */
} filter_functions[] = {
	{ "brightness", KIND_NUMBER | KIND_PERCENT, 1e30, "1" },
	{ "contrast", KIND_NUMBER | KIND_PERCENT, 1e30, "1" },
	{ "grayscale", KIND_NUMBER | KIND_PERCENT, 1, "1" },
	{ "invert", KIND_NUMBER | KIND_PERCENT, 1, "1" },
	{ "opacity", KIND_NUMBER | KIND_PERCENT, 1, "1" },
	{ "saturate", KIND_NUMBER | KIND_PERCENT, 1e30, "1" },
	{ "sepia", KIND_NUMBER | KIND_PERCENT, 1, "1" },
	{ "blur", KIND_LENGTH, 1e30, "0px" },
	{ "hue-rotate", KIND_ANGLE, 1e30, "0deg" }
};

/**
 * Read an address after its bracket and write it with quotes.
 *
 * \param from  Updated to the end of the address
 * \param end   End of the text
 * \param c     Context of the parser, NULL to leave the address as it is
 * \param out   Text to write to
 * \return whether there was an address
 */
static bool filter_url(const char **from, const char *end, css_language *c,
		struct text *out)
{
	lwc_string *address, *url = NULL;
	const char *s, *e;
	char quote = ')';

	css__text_end(from, end);
	if (*from < end && (**from == '"' || **from == '\''))
		quote = *(*from)++;
	s = *from;
	e = memchr(s, quote, end - s);
	if (e == NULL)
		return false;
	*from = quote == ')' ? e : e + 1;
	while (quote == ')' && e > s && e[-1] == ' ')
		e--;
	if (take(from, end, ')') == false)
		return false;
	put(out, "url(\"");
	if (c != NULL && (e == s || *s != '#')) {
		if (lwc_intern_string(s, e - s, &address) != lwc_error_ok)
			return false;
		if (c->sheet->resolve(c->sheet->resolve_pw, c->sheet->url,
				address, &url) != CSS_OK)
			url = NULL;
		lwc_string_unref(address);
	}
	if (url != NULL) {
		css__text_add(out, lwc_string_data(url),
				lwc_string_length(url));
		lwc_string_unref(url);
	} else {
		css__text_add(out, s, e - s);
	}
	put(out, "\")");
	return true;
}

/** Read the argument of a function of a filter. */
static bool filter_argument(const char **from, const char *end, size_t which,
		bool computed, struct text *out)
{
	const char *p = *from;
	char unit[8];
	double value;
	enum kind kind;

	if (css__text_end(&p, end) == false && *p == ')') {
		if (computed)
			put(out, filter_functions[which].usual);
		return true;
	}
	if (starts_number(p, end) == false || filter_functions[which].kinds !=
			(KIND_NUMBER | KIND_PERCENT))
		return amount(from, end, filter_functions[which].kinds,
				filter_functions[which].kinds == KIND_ANGLE ?
				ANY : 0, out) != KIND_NONE;
	kind = number(from, end, &value, unit);
	if ((kind != KIND_NUMBER && kind != KIND_PERCENT) || value < 0)
		return false;
	if (kind == KIND_PERCENT)
		value /= 100;
	value = value < filter_functions[which].most ? value :
			filter_functions[which].most;
	if (kind == KIND_PERCENT && computed == false)
		put_number(out, value * 100, "%");
	else
		put_number(out, value, "");
	return true;
}

/** Read filter or backdrop-filter. */
static bool split_filter(const char **from, const char *end,
		struct parts *parts)
{
	struct text *out = &parts->value[0];
	char name[64];
	size_t i;

	if (take_word(from, end, "none")) {
		put(out, "none");
		return true;
	}
	do {
		if (take_function(from, end, name) == false)
			return false;
		if (out->length > 0)
			put(out, " ");
		if (strcmp(name, "url") == 0) {
			if (filter_url(from, end, parts->c, out) == false)
				return false;
			continue;
		}
		put(out, name);
		put(out, "(");
		for (i = 0; i < COUNT(filter_functions) && strcmp(name,
				filter_functions[i].name) != 0; i++)
			;
		if (i < COUNT(filter_functions)) {
			if (filter_argument(from, end, i, parts->c != NULL,
					out) == false)
				return false;
		} else if (strcmp(name, "drop-shadow") != 0 || one_shadow(from,
				end, parts->c, out) == false) {
			return false;
		}
		put(out, ")");
		if (take(from, end, ')') == false)
			return false;
	} while (css__text_end(from, end) == false);
	return true;
}

/** Read clip-path. */
static bool split_clip_path(const char **from, const char *end,
		struct parts *parts)
{
	const char *p = *from;
	char name[64];

	if (take_function(&p, end, name) == false || strcmp(name, "url") != 0)
		return clip_path(from, end, &parts->value[0]);
	*from = p;
	return filter_url(from, end, parts->c, &parts->value[0]);
}

/** Read text-justify, which has an old name for one of its values. */
static bool split_justify(const char **from, const char *end,
		struct parts *parts)
{
	if (take_word(from, end, "distribute")) {
		put(&parts->value[0], "inter-character");
		return true;
	}
	return choice(CSS_PROP_TEXT_JUSTIFY, from, end, &parts->value[0]);
}

/** Read the words of text-indent. */
static bool split_indent_lines(const char **from, const char *end,
		struct parts *parts)
{
	word_set(from, end, "hanging each-line", &parts->value[0]);
	return true;
}

#define TEXT_SHORTHAND(name, split, ...)				\
css_error css__parse_##name(css_language *c,				\
		const parserutils_vector *vector, int32_t *ctx,		\
		css_style *result)					\
{									\
	static const enum css_properties_e props[] = { __VA_ARGS__ };	\
	return parse_text(c, vector, ctx, result, props, COUNT(props),	\
			split);						\
}

TEXT_SHORTHAND(white_space, split_white_space, CSS_PROP_WHITE_SPACE_COLLAPSE,
		CSS_PROP_TEXT_WRAP_MODE)
TEXT_SHORTHAND(text_wrap, split_wrap, CSS_PROP_TEXT_WRAP_MODE,
		CSS_PROP_TEXT_WRAP_STYLE)
TEXT_SHORTHAND(text_decoration, split_decoration, CSS_PROP_TEXT_DECORATION,
		CSS_PROP_TEXT_DECORATION_THICKNESS,
		CSS_PROP_TEXT_DECORATION_STYLE, CSS_PROP_TEXT_DECORATION_COLOR)
TEXT_SHORTHAND(text_emphasis, split_emphasis, CSS_PROP_TEXT_EMPHASIS_STYLE,
		CSS_PROP_TEXT_EMPHASIS_COLOR)
TEXT_SHORTHAND(text_shadow, split_shadow, CSS_PROP_TEXT_SHADOW)
TEXT_SHORTHAND(font_variant, split_font_variant,
		CSS_PROP_FONT_VARIANT_LIGATURES, CSS_PROP_FONT_VARIANT_CAPS,
		CSS_PROP_FONT_VARIANT_ALTERNATES, CSS_PROP_FONT_VARIANT_NUMERIC,
		CSS_PROP_FONT_VARIANT_EAST_ASIAN,
		CSS_PROP_FONT_VARIANT_POSITION, CSS_PROP_FONT_VARIANT_EMOJI)
TEXT_SHORTHAND(font_synthesis, split_font_synthesis,
		CSS_PROP_FONT_SYNTHESIS_WEIGHT, CSS_PROP_FONT_SYNTHESIS_STYLE,
		CSS_PROP_FONT_SYNTHESIS_SMALL_CAPS,
		CSS_PROP_FONT_SYNTHESIS_POSITION)
TEXT_SHORTHAND(text_justify, split_justify, CSS_PROP_TEXT_JUSTIFY)
TEXT_SHORTHAND(filter, split_filter, CSS_PROP_FILTER)
TEXT_SHORTHAND(clip_path, split_clip_path, CSS_PROP_CLIP_PATH)
TEXT_SHORTHAND(backdrop_filter, split_filter, CSS_PROP_BACKDROP_FILTER)
TEXT_SHORTHAND(text_indent_lines, split_indent_lines,
		CSS_PROP_TEXT_INDENT_LINES)

/** Take the words of text-indent into a list of tokens. */
static css_error take_indent_words(css_language *c,
		const parserutils_vector *vector, int32_t *ctx, bool seen[2])
{
	static const char *const words[] = { "hanging", "each-line" };
	const css_token *token;
	int i;

	(void) c;
	while (consumeWhitespace(vector, ctx),
			(token = parserutils_vector_peek(vector, *ctx)) !=
			NULL && token->type == CSS_TOKEN_IDENT) {
		for (i = 0; i < 2; i++)
			if (strlen(words[i]) == lwc_string_length(token->idata)
					&& strncasecmp(words[i],
					lwc_string_data(token->idata),
					strlen(words[i])) == 0)
				break;
		if (i == 2)
			return CSS_OK;
		if (seen[i])
			return CSS_INVALID;
		seen[i] = true;
		parserutils_vector_iterate(vector, ctx);
	}
	return CSS_OK;
}

/**
 * Parse text-indent.
 */
css_error css__parse_text_indent(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	bool seen[2] = { false, false };
	int32_t orig_ctx = *ctx;
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	enum flag_value flag;
	css_error error;

	if (token == NULL)
		return CSS_INVALID;
	flag = get_css_flag_value(c, token);
	if (flag != FLAG_VALUE__NONE) {
		static const enum css_properties_e props[] = {
			CSS_PROP_TEXT_INDENT, CSS_PROP_TEXT_INDENT_LINES };

		parserutils_vector_iterate(vector, ctx);
		return append_flag(result, flag, props, 2);
	}
	error = take_indent_words(c, vector, ctx, seen);
	if (error == CSS_OK)
		error = css__parse_text_indent_length(c, vector, ctx, result);
	if (error == CSS_OK)
		error = take_indent_words(c, vector, ctx, seen);
	if (error == CSS_OK)
		error = seen[0] == false && seen[1] == false ?
				css__stylesheet_style_appendOPV(result,
				CSS_PROP_TEXT_INDENT_LINES, 0,
				VALUE_TEXT_INITIAL) :
				append(c, result, CSS_PROP_TEXT_INDENT_LINES,
				seen[1] == false ? "hanging" : seen[0] ==
				false ? "each-line" : "hanging each-line");
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}
TEXT_PROPERTY(font_synthesis_position, CSS_PROP_FONT_SYNTHESIS_POSITION)
TEXT_PROPERTY(font_synthesis_small_caps, CSS_PROP_FONT_SYNTHESIS_SMALL_CAPS)
TEXT_PROPERTY(font_synthesis_style, CSS_PROP_FONT_SYNTHESIS_STYLE)
TEXT_PROPERTY(font_synthesis_weight, CSS_PROP_FONT_SYNTHESIS_WEIGHT)
TEXT_PROPERTY(font_palette, CSS_PROP_FONT_PALETTE)
TEXT_PROPERTY(font_language_override, CSS_PROP_FONT_LANGUAGE_OVERRIDE)
TEXT_PROPERTY(font_size_adjust, CSS_PROP_FONT_SIZE_ADJUST)
TEXT_PROPERTY(font_stretch, CSS_PROP_FONT_STRETCH)
TEXT_PROPERTY(font_variant_emoji, CSS_PROP_FONT_VARIANT_EMOJI)
TEXT_PROPERTY(font_variant_position, CSS_PROP_FONT_VARIANT_POSITION)
TEXT_PROPERTY(font_variant_east_asian, CSS_PROP_FONT_VARIANT_EAST_ASIAN)
TEXT_PROPERTY(font_variant_numeric, CSS_PROP_FONT_VARIANT_NUMERIC)
TEXT_PROPERTY(font_variant_alternates, CSS_PROP_FONT_VARIANT_ALTERNATES)
TEXT_PROPERTY(font_variant_caps, CSS_PROP_FONT_VARIANT_CAPS)
TEXT_PROPERTY(font_variant_ligatures, CSS_PROP_FONT_VARIANT_LIGATURES)
TEXT_PROPERTY(font_optical_sizing, CSS_PROP_FONT_OPTICAL_SIZING)
TEXT_PROPERTY(font_variation_settings, CSS_PROP_FONT_VARIATION_SETTINGS)
TEXT_PROPERTY(font_feature_settings, CSS_PROP_FONT_FEATURE_SETTINGS)
TEXT_PROPERTY(font_kerning, CSS_PROP_FONT_KERNING)
TEXT_PROPERTY(content_language, CSS_PROP_CONTENT_LANGUAGE)

TEXT_PROPERTY(contain, CSS_PROP_CONTAIN)
TEXT_PROPERTY(contain_intrinsic_width, CSS_PROP_CONTAIN_INTRINSIC_WIDTH)
TEXT_PROPERTY(contain_intrinsic_height, CSS_PROP_CONTAIN_INTRINSIC_HEIGHT)

/** Read contain-intrinsic-size: one size, or the width and the height. */
static bool split_intrinsic(const char **from, const char *end,
		struct parts *parts)
{
	if (intrinsic(from, end, &parts->value[0]) == false)
		return false;
	if (css__text_end(from, end)) {
		put(&parts->value[1], parts->value[0].data);
		return true;
	}
	return intrinsic(from, end, &parts->value[1]);
}

/* Parse contain-intrinsic-size. */
css_error css__parse_contain_intrinsic_size(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_CONTAIN_INTRINSIC_WIDTH,
		CSS_PROP_CONTAIN_INTRINSIC_HEIGHT };

	return parse_text(c, vector, ctx, result, props, 2, split_intrinsic);
}
TEXT_PROPERTY(resize, CSS_PROP_RESIZE)
TEXT_PROPERTY(user_select, CSS_PROP_USER_SELECT)
TEXT_PROPERTY(image_orientation, CSS_PROP_IMAGE_ORIENTATION)
TEXT_PROPERTY(caret_color, CSS_PROP_CARET_COLOR)
TEXT_PROPERTY(scrollbar_width, CSS_PROP_SCROLLBAR_WIDTH)
TEXT_PROPERTY(scrollbar_gutter, CSS_PROP_SCROLLBAR_GUTTER)
TEXT_PROPERTY(transform_box, CSS_PROP_TRANSFORM_BOX)
TEXT_PROPERTY(transform_style, CSS_PROP_TRANSFORM_STYLE)
TEXT_PROPERTY(backface_visibility, CSS_PROP_BACKFACE_VISIBILITY)
TEXT_PROPERTY(perspective_origin, CSS_PROP_PERSPECTIVE_ORIGIN)
TEXT_PROPERTY(perspective, CSS_PROP_PERSPECTIVE)
TEXT_PROPERTY(scroll_padding_left, CSS_PROP_SCROLL_PADDING_LEFT)
TEXT_PROPERTY(scroll_padding_bottom, CSS_PROP_SCROLL_PADDING_BOTTOM)
TEXT_PROPERTY(scroll_padding_right, CSS_PROP_SCROLL_PADDING_RIGHT)
TEXT_PROPERTY(scroll_padding_top, CSS_PROP_SCROLL_PADDING_TOP)
TEXT_PROPERTY(scroll_margin_left, CSS_PROP_SCROLL_MARGIN_LEFT)
TEXT_PROPERTY(scroll_margin_bottom, CSS_PROP_SCROLL_MARGIN_BOTTOM)
TEXT_PROPERTY(scroll_margin_right, CSS_PROP_SCROLL_MARGIN_RIGHT)
TEXT_PROPERTY(scroll_margin_top, CSS_PROP_SCROLL_MARGIN_TOP)
TEXT_PROPERTY(scroll_behavior, CSS_PROP_SCROLL_BEHAVIOR)

/** Read the values of the four sides of a box. */
static bool split_sides(const char **from, const char *end,
		struct parts *parts, enum css_properties_e side)
{
	static const int same[] = { 0, 0, 0, 1 };
	int i;

	for (i = 0; i < 4 && (i == 0 || css__text_end(from, end) == false); i++)
		if (css__value_text(side, from, end, &parts->value[i]) == false)
			return false;
	for (; i < 4; i++)
		put(&parts->value[i], parts->value[same[i]].data);
	return true;
}

/** Read scroll-margin. */
static bool split_scroll_margin(const char **from, const char *end,
		struct parts *parts)
{
	return split_sides(from, end, parts, CSS_PROP_SCROLL_MARGIN_TOP);
}

/** Read scroll-padding. */
static bool split_scroll_padding(const char **from, const char *end,
		struct parts *parts)
{
	return split_sides(from, end, parts, CSS_PROP_SCROLL_PADDING_TOP);
}

/* Parse scroll-margin. */
css_error css__parse_scroll_margin(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_SCROLL_MARGIN_TOP, CSS_PROP_SCROLL_MARGIN_RIGHT,
		CSS_PROP_SCROLL_MARGIN_BOTTOM, CSS_PROP_SCROLL_MARGIN_LEFT };

	return parse_text(c, vector, ctx, result, props, 4,
			split_scroll_margin);
}

/* Parse text-box. */
css_error css__parse_text_box(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_TEXT_BOX_TRIM, CSS_PROP_TEXT_BOX_EDGE };

	return parse_text(c, vector, ctx, result, props, 2, split_text_box);
}

/* Parse scroll-padding. */
css_error css__parse_scroll_padding(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_SCROLL_PADDING_TOP, CSS_PROP_SCROLL_PADDING_RIGHT,
		CSS_PROP_SCROLL_PADDING_BOTTOM, CSS_PROP_SCROLL_PADDING_LEFT };

	return parse_text(c, vector, ctx, result, props, 4,
			split_scroll_padding);
}
TEXT_PROPERTY(text_box_edge, CSS_PROP_TEXT_BOX_EDGE)
TEXT_PROPERTY(text_box_trim, CSS_PROP_TEXT_BOX_TRIM)
TEXT_PROPERTY(content_visibility, CSS_PROP_CONTENT_VISIBILITY)
TEXT_PROPERTY(background_blend_mode, CSS_PROP_BACKGROUND_BLEND_MODE)
TEXT_PROPERTY(mask_composite, CSS_PROP_MASK_COMPOSITE)
TEXT_PROPERTY(mask_mode, CSS_PROP_MASK_MODE)
TEXT_PROPERTY(mask_clip, CSS_PROP_MASK_CLIP)
TEXT_PROPERTY(mask_origin, CSS_PROP_MASK_ORIGIN)
TEXT_PROPERTY(will_change, CSS_PROP_WILL_CHANGE)
TEXT_PROPERTY(overflow_clip_margin, CSS_PROP_OVERFLOW_CLIP_MARGIN)
TEXT_PROPERTY(text_orientation, CSS_PROP_TEXT_ORIENTATION)
TEXT_PROPERTY(border_image_repeat, CSS_PROP_BORDER_IMAGE_REPEAT)
TEXT_PROPERTY(border_image_outset, CSS_PROP_BORDER_IMAGE_OUTSET)
TEXT_PROPERTY(border_image_width, CSS_PROP_BORDER_IMAGE_WIDTH)
TEXT_PROPERTY(border_image_slice, CSS_PROP_BORDER_IMAGE_SLICE)
TEXT_PROPERTY(baseline_source, CSS_PROP_BASELINE_SOURCE)
TEXT_PROPERTY(field_sizing, CSS_PROP_FIELD_SIZING)
TEXT_PROPERTY(accent_color, CSS_PROP_ACCENT_COLOR)
TEXT_PROPERTY(outline_offset, CSS_PROP_OUTLINE_OFFSET)

/** Give an end the value it has when it is left out. */
static void default_end(struct parts *parts, int start, int stop)
{
	const char *value = parts->value[start].data, *p = value;
	char word[64];

	if (value != NULL && css__text_word(&p, value + strlen(value), word) &&
			*p == '\0' && is_reserved(word) == false)
		put(&parts->value[stop], word);
}

/** Read container: names, and a type after a slash. */
static bool split_container(const char **from, const char *end,
		struct parts *parts)
{
	return container_name(from, end, &parts->value[0]) &&
			(take(from, end, '/') == false ||
			container_type(from, end, &parts->value[1]));
}

/** Read grid-column or grid-row. */
static bool split_lines(const char **from, const char *end,
		struct parts *parts)
{
	if (grid_line(from, end, &parts->value[0]) == false)
		return false;
	if (take(from, end, '/'))
		return grid_line(from, end, &parts->value[1]);
	default_end(parts, 0, 1);
	return true;
}

/** Read grid-area. */
static bool split_area(const char **from, const char *end,
		struct parts *parts)
{
	int i = 0;

	do {
		if (grid_line(from, end, &parts->value[i++]) == false)
			return false;
	} while (i < 4 && take(from, end, '/'));
	if (i < 2)
		default_end(parts, 0, 1);
	if (i < 3)
		default_end(parts, 0, 2);
	if (i < 4)
		default_end(parts, 1, 3);
	return true;
}

/** Put the names of a line behind the last ones of a list of tracks. */
static bool add_names(const char **from, const char *end, struct text *rows,
		bool join)
{
	struct text t = { 0 };
	bool ok;

	if (css__text_end(from, end) || **from != '[')
		return true;
	ok = line_names(from, end, &t);
	if (ok && t.length == 0)
		return true;
	if (ok && join && rows->length > 0 &&
			rows->data[rows->length - 1] == ']') {
		rows->data[--rows->length] = '\0';
		if (t.length > 2)
			put_word(rows, t.data + 1);
		else
			put(rows, "]");
	} else if (ok) {
		put_word(rows, t.data);
	}
	free(t.data);
	return ok;
}

/** Read grid-template. The parts are the rows, the columns and the areas. */
static bool split_template(const char **from, const char *end,
		struct parts *parts)
{
	struct text *rows = &parts->value[0], *cells = &parts->value[2];
	const char *p = *from;
	int columns = 0, next;
	size_t length;

	if (take_word(&p, end, "none") && css__text_end(&p, end)) {
		*from = p;
		return true;
	}
	p = *from;
	if (tracks(&p, end, rows) && take(&p, end, '/')) {
		*from = p;
		return tracks(from, end, &parts->value[1]);
	}
	free(rows->data);
	memset(rows, 0, sizeof(*rows));
	while (css__text_end(from, end) == false && **from != '/') {
		if (add_names(from, end, rows, true) == false)
			return false;
		next = area_row(from, end, cells);
		if (next == 0 || (columns != 0 && next != columns))
			return false;
		columns = next;
		p = *from;
		length = rows->length;
		if (track(&p, end, rows) == TRACK_BAD) {
			if (rows->data != NULL) {
				rows->length = length;
				rows->data[length] = '\0';
			}
			put_word(rows, "auto");
		} else {
			*from = p;
		}
		if (add_names(from, end, rows, false) == false)
			return false;
	}
	if (columns == 0 || cells->failed ||
			areas_are_boxes(cells->data, columns) == false)
		return false;
	if (take(from, end, '/') == false)
		return true;
	if (tracks(from, end, &parts->value[1]) == false ||
			strcmp(parts->value[1].data, "none") == 0 ||
			strncmp(parts->value[1].data, "subgrid", 7) == 0)
		return false;
	return strstr(parts->value[1].data, "repeat(") == NULL;
}

/** Read "auto-flow" and "dense". */
static bool take_auto_flow(const char **from, const char *end, bool *dense)
{
	*dense = take_word(from, end, "dense");
	if (take_word(from, end, "auto-flow") == false)
		return false;
	if (*dense == false)
		*dense = take_word(from, end, "dense");
	return true;
}

/**
 * Read grid. The parts are those of grid-template, then the implicit rows, the
 * implicit columns and the flow.
 */
static bool split_grid(const char **from, const char *end,
		struct parts *parts)
{
	const char *p = *from;
	bool dense;

	if (take_auto_flow(&p, end, &dense)) {
		put(&parts->value[5], dense ? "dense" : "row");
		if (css__text_end(&p, end) == false && *p != '/' &&
				auto_tracks(&p, end, &parts->value[3]) == false)
			return false;
		*from = p;
		return take(from, end, '/') &&
				tracks(from, end, &parts->value[1]);
	}
	p = *from;
	if (tracks(&p, end, &parts->value[0]) && take(&p, end, '/') &&
			take_auto_flow(&p, end, &dense)) {
		put(&parts->value[5], dense ? "column dense" : "column");
		*from = p;
		return css__text_end(from, end) ||
				auto_tracks(from, end, &parts->value[4]);
	}
	free(parts->value[0].data);
	memset(&parts->value[0], 0, sizeof(parts->value[0]));
	return split_template(from, end, parts);
}

/**
 * Parse grid-column.
 */
css_error css__parse_grid_column(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_GRID_COLUMN_START, CSS_PROP_GRID_COLUMN_END };

	return parse_text(c, vector, ctx, result, props, 2, split_lines);
}

/**
 * Parse grid-row.
 */
css_error css__parse_grid_row(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_GRID_ROW_START, CSS_PROP_GRID_ROW_END };

	return parse_text(c, vector, ctx, result, props, 2, split_lines);
}

/**
 * Parse grid-area.
 */
css_error css__parse_grid_area(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_GRID_ROW_START, CSS_PROP_GRID_COLUMN_START,
		CSS_PROP_GRID_ROW_END, CSS_PROP_GRID_COLUMN_END };

	return parse_text(c, vector, ctx, result, props, 4, split_area);
}

/**
 * Parse grid-template.
 */
css_error css__parse_grid_template(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_GRID_TEMPLATE_ROWS, CSS_PROP_GRID_TEMPLATE_COLUMNS,
		CSS_PROP_GRID_TEMPLATE_AREAS };

	return parse_text(c, vector, ctx, result, props, 3, split_template);
}

/**
 * Parse grid.
 */
css_error css__parse_grid(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
		CSS_PROP_GRID_TEMPLATE_ROWS, CSS_PROP_GRID_TEMPLATE_COLUMNS,
		CSS_PROP_GRID_TEMPLATE_AREAS, CSS_PROP_GRID_AUTO_ROWS,
		CSS_PROP_GRID_AUTO_COLUMNS, CSS_PROP_GRID_AUTO_FLOW };

	return parse_text(c, vector, ctx, result, props, 6, split_grid);
}

/** Shorthands of the properties that are kept as text */
static const struct {
	const char *name;
	split_fn split;
	int count;
	const char *initial[7];
} shorthands[] = {
	{ "grid-column", split_lines, 2, { "auto", "auto" } },
	{ "grid-row", split_lines, 2, { "auto", "auto" } },
	{ "grid-area", split_area, 4, { "auto", "auto", "auto", "auto" } },
	{ "grid-template", split_template, 3, { "none", "none", "none" } },
	{ "grid", split_grid, 6, { "none", "none", "none", "auto", "auto",
			"row" } },
	{ "white-space", split_white_space, 2, { "collapse", "wrap" } },
	{ "text-wrap", split_wrap, 2, { "wrap", "auto" } },
	{ "text-decoration", split_decoration, 4, { "none", "auto", "solid",
			"currentcolor" } },
	{ "text-emphasis", split_emphasis, 2, { "none", "currentcolor" } },
	{ "text-justify", split_justify, 1, { "auto" } },
	{ "text-shadow", split_shadow, 1, { "none" } },
	{ "contain-intrinsic-size", split_intrinsic, 2, { "none", "none" } },
	{ "text-box", split_text_box, 2, { "none", "auto" } },
	{ "scroll-margin", split_scroll_margin, 4, { "0px", "0px", "0px",
			"0px" } },
	{ "scroll-padding", split_scroll_padding, 4, { "auto", "auto", "auto",
			"auto" } },
	{ "font-variant", split_font_variant, 7, { "normal", "normal",
			"normal", "normal", "normal", "normal", "normal" } },
	{ "font-synthesis", split_font_synthesis, 4, { "auto", "auto", "auto",
			"auto" } },
	{ "filter", split_filter, 1, { "none" } },
	{ "clip-path", split_clip_path, 1, { "none" } },
	{ "backdrop-filter", split_filter, 1, { "none" } }
};

/** Check a value of a shorthand, and write a line for each part. */
static int check_shorthand(size_t which, const char *value, char **out)
{
	struct parts parts = { .count = shorthands[which].count };
	struct text t = { 0 };
	const char *end = value + strlen(value);
	int i, ok = shorthands[which].split(&value, end, &parts) &&
			css__text_end(&value, end);

	for (i = 0; i < parts.count; i++) {
		if (i > 0)
			put(&t, "\n");
		put(&t, parts.value[i].data != NULL ? parts.value[i].data :
				shorthands[which].initial[i]);
		if (parts.value[i].failed)
			ok = 0;
		free(parts.value[i].data);
	}
	if (ok == 0 || t.failed) {
		free(t.data);
		return 0;
	}
	*out = t.data;
	return 1;
}

/** Write a colour as rgb() if scripts see it like this. */
static int check_colour(const char *value, char **out)
{
	uint32_t c = 0;
	double alpha;
	char s[64];

	if (css__read_colour(value, strlen(value), no_colour, NULL, &c) !=
			COLOUR_OLD)
		return -1;
	alpha = (int) ((c >> 24) / 2.55 + 0.5) / 100.;
	if ((uint32_t) (alpha * 255 + 0.5) != c >> 24)
		alpha = (int) ((c >> 24) / 0.255 + 0.5) / 1000.;
	if (c >> 24 == 255)
		snprintf(s, sizeof(s), "rgb(%u, %u, %u)", c >> 16 & 255,
				c >> 8 & 255, c & 255);
	else
		snprintf(s, sizeof(s), "rgba(%u, %u, %u, %g)", c >> 16 & 255,
				c >> 8 & 255, c & 255, alpha);
	*out = strdup(s);
	return *out == NULL ? 0 : 1;
}

/* exported function documented in libcss/properties.h */
int css_check_value(const char *name, const char *value, char **out)
{
	struct text t = { 0 };
	const char *end = value + strlen(value);
	enum unit type;
	double number;
	size_t i;

	if (strcmp(name, "color") == 0)
		return check_colour(value, out);
	if (strcmp(name, "math") == 0) {
		if (css__math_text(&value, end, &number, &type) == false ||
				css__text_end(&value, end) == false)
			return 0;
		put_math(&t, number, type);
		*out = t.data;
		return t.failed == false;
	}
	for (i = 0; i < COUNT(shorthands); i++)
		if (strcmp(shorthands[i].name, name) == 0)
			return check_shorthand(i, value, out);
	for (i = 0; i < COUNT(text_properties); i++)
		if (strcmp(text_properties[i].name, name) == 0)
			break;
	if (i == COUNT(text_properties))
		return -1;
	if (css__value_text(text_properties[i].prop, &value, end, &t) == false ||
			css__text_end(&value, end) == false || t.failed) {
		free(t.data);
		return 0;
	}
	*out = t.data;
	return 1;
}

/* exported function documented in libcss/properties.h */
int css_colour_from_text(const char *text, uint32_t *colour)
{
	enum css_colour_result kind = css__read_colour(text, strlen(text),
			no_colour, NULL, colour);

	return kind == COLOUR_WRONG ? 0 : kind == COLOUR_CURRENT ? 2 : 1;
}

css_error css__parse_container(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const enum css_properties_e props[] = {
			CSS_PROP_CONTAINER_NAME, CSS_PROP_CONTAINER_TYPE };

	return parse_text(c, vector, ctx, result, props, 2, split_container);
}

/**
 * Parse the all shorthand, which sets every property but the direction ones.
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context, updated
 * \param result  Style to add to
 * \return CSS_OK on success, CSS_INVALID if the value is not a wide keyword,
 *         appropriate error otherwise
 */
css_error css__parse_all(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_style *result)
{
	const css_token *token = parserutils_vector_iterate(vector, ctx);
	enum flag_value flag = token == NULL ? FLAG_VALUE__NONE :
			get_css_flag_value(c, token);
	css_error error = CSS_OK;
	int i;

	if (flag == FLAG_VALUE__NONE)
		return CSS_INVALID;
	for (i = 0; i < CSS_N_PROPERTIES && error == CSS_OK; i++)
		if (i != CSS_PROP_DIRECTION && i != CSS_PROP_UNICODE_BIDI)
			error = css_stylesheet_style_flag_value(result, flag,
					i);
	return error;
}
