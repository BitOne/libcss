/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Implementation of the properties of SVG.
 */

#include <string.h>
#include <strings.h>

#include <libcss/hint.h>

#include "stylesheet.h"
#include "parse/language.h"
#include "parse/properties/utils.h"
#include "parse/svg.h"
#include "select/variables.h"

/** Kinds of values */
enum kind {
	PAINT,		/**< colour, picture or nothing */
	COLOUR,
	ALPHA,		/**< number or percentage */
	LENGTH,		/**< number, length or percentage */
	POSITIVE,	/**< the same, but not negative */
	RATIO,		/**< number that is not negative */
	DASHES,		/**< none or a list of lengths */
	REFERENCE,	/**< none or an address */
	WORDS		/**< words from a list */
};

/** What is known about a property */
struct svg_property {
	const char *name;
	enum kind kind;
	bool local;		/**< Children do not inherit it */
	const char *words;	/**< Words with a space around each one */
};

static const struct svg_property properties[] = {
	{ "fill", PAINT, false, NULL },
	{ "stroke", PAINT, false, NULL },
	{ "stroke-width", POSITIVE, false, NULL },
	{ "fill-opacity", ALPHA, false, NULL },
	{ "stroke-opacity", ALPHA, false, NULL },
	{ "fill-rule", WORDS, false, " nonzero evenodd " },
	{ "clip-rule", WORDS, false, " nonzero evenodd " },
	{ "stroke-linecap", WORDS, false, " butt round square " },
	{ "stroke-linejoin", WORDS, false,
			" miter round bevel miter-clip arcs " },
	{ "stroke-miterlimit", RATIO, false, NULL },
	{ "stroke-dasharray", DASHES, false, NULL },
	{ "stroke-dashoffset", LENGTH, false, NULL },
	{ "stop-color", COLOUR, true, NULL },
	{ "stop-opacity", ALPHA, true, NULL },
	{ "clip-path", REFERENCE, true, NULL },
	{ "vector-effect", WORDS, true, " none non-scaling-stroke " },
	{ "paint-order", WORDS, false, " normal fill stroke markers " },
	{ "text-anchor", WORDS, false, " start middle end " },
	{ "mask-type", WORDS, true, " luminance alpha " },
	{ "flood-color", COLOUR, true, NULL },
	{ "flood-opacity", ALPHA, true, NULL },
	{ "lighting-color", COLOUR, true, NULL },
	{ "color-interpolation-filters", WORDS, false,
			" auto srgb linearrgb " }
};

/** Number of properties */
#define COUNT ((int) (sizeof(properties) / sizeof(properties[0])))

/** Find a property by its name in any case. */
static int find(const char *name, size_t len)
{
	int i;

	for (i = 0; len > 0 && i < COUNT; i++)
		if (((properties[i].name[0] ^ name[0]) & 0x5f) == 0 &&
				strlen(properties[i].name) == len &&
				strncasecmp(properties[i].name, name, len) == 0)
			return i;
	return -1;
}

/* exported function documented in parse/svg.h */
int css__svg_find(lwc_string *name)
{
	return find(lwc_string_data(name), lwc_string_length(name));
}

/* exported function documented in parse/svg.h */
lwc_string *css__svg_name(int property)
{
	const char *name = properties[property].name;
	lwc_string *s;

	return lwc_intern_string(name, strlen(name), &s) == lwc_error_ok ?
			s : NULL;
}

/* exported function documented in parse/svg.h */
bool css__svg_is_local(lwc_string *name)
{
	int i;

	if (lwc_string_data(name)[0] == '-')
		return false;
	i = css__svg_find(name);
	return i >= 0 && properties[i].local;
}

/** Whether a character can be in a word. */
static bool is_letter(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-';
}

/** Whether a character is white space. */
static bool is_space(char c)
{
	return c == ' ' || (c >= '\t' && c <= '\r');
}

/** Get the length of the word at the start of a text. */
static size_t word_length(const char *s, const char *e)
{
	const char *p = s;

	while (p < e && is_letter(*p))
		p++;
	return p - s;
}

/** Test if a text is one word. */
static bool is_word(const char *s, const char *e, const char *word)
{
	return (size_t) (e - s) == strlen(word) &&
			strncasecmp(s, word, e - s) == 0;
}

/** Test if a text is one function with a given name. */
static bool is_function(const char *s, const char *e, const char *name)
{
	size_t n = strlen(name);

	return (size_t) (e - s) > n + 1 && strncasecmp(s, name, n) == 0 &&
			s[n] == '(' && e[-1] == ')' &&
			memchr(s + n, ')', e - s - n) == e - 1;
}

/** Test if a text is a colour. */
static bool is_colour(css_language *c, const char *s, const char *e)
{
	static const char * const functions[] = { "rgb", "rgba", "hsl", "hsla",
			"hwb" };
	size_t i, n = e - s;
	lwc_string *name;
	uint32_t colour;
	bool ok;

	if (n > 1 && s[0] == '#') {
		for (i = 1; i < n; i++)
			if (strchr("0123456789abcdefABCDEF", s[i]) == NULL)
				return false;
		return n == 4 || n == 5 || n == 7 || n == 9;
	}
	if (word_length(s, e) != n) {
		for (i = 0; i < sizeof(functions) / sizeof(*functions); i++)
			if (is_function(s, e, functions[i]))
				return true;
		return false;
	}
	if (n == 0)
		return false;
	if (c == NULL || is_word(s, e, "currentcolor") ||
			is_word(s, e, "transparent"))
		return true;
	if (lwc_intern_string(s, n, &name) != lwc_error_ok)
		return false;
	ok = css__parse_named_colour(c, name, &colour) == CSS_OK;
	lwc_string_unref(name);
	return ok;
}

/**
 * Test if a text is a number.
 *
 * \param unit  Whether it can be a length or a percentage
 * \param sign  Whether it can be negative
 */
static bool is_number(const char *s, const char *e, bool unit, bool sign)
{
	static const char units[] = " px em rem ex ch vw vh vi vb vmin vmax lh "
			"rlh in cm mm q pt pc ";
	const char *p = s;
	size_t digits, n, i;
	char word[8] = " ";

	if (is_function(s, e, "calc") || is_function(s, e, "min") ||
			is_function(s, e, "max") || is_function(s, e, "clamp"))
		return true;
	if (p < e && (*p == '+' || (*p == '-' && sign)))
		p++;
	for (digits = 0; p < e && *p >= '0' && *p <= '9'; p++)
		digits++;
	if (p < e && *p == '.')
		for (p++; p < e && *p >= '0' && *p <= '9'; p++)
			digits++;
	if (digits == 0 || p[-1] == '.')
		return false;
	if (e - p > 1 && (*p | 32) == 'e' && ((p[1] >= '0' && p[1] <= '9') ||
			(e - p > 2 && (p[1] == '-' || p[1] == '+') &&
			p[2] >= '0' && p[2] <= '9')))
		for (p += 2; p < e && *p >= '0' && *p <= '9'; p++)
			;
	if (p == e || (*p == '%' && p + 1 == e))
		return true;
	n = e - p;
	if (unit == false || n > 4)
		return false;
	for (i = 0; i < n; i++)
		word[i + 1] = is_letter(p[i]) ? p[i] | 32 : '?';
	word[n + 1] = ' ';
	return strstr(units, word) != NULL;
}

/** Test if a text is a list of lengths. */
static bool is_dashes(const char *s, const char *e)
{
	const char *p;

	if (is_word(s, e, "none"))
		return true;
	while (s < e) {
		for (p = s; p < e && is_space(*p) == false && *p != ',' &&
				*p != '('; p++)
			;
		if (p < e && *p == '(') {
			p = memchr(p, ')', e - p);
			if (p == NULL)
				return false;
			p++;
		}
		if (is_number(s, p, true, false) == false)
			return false;
		for (s = p; s < e && is_space(*s); s++)
			;
		if (s < e && *s == ',')
			for (s++; s < e && is_space(*s); s++)
				;
		else if (s == p && s < e)
			return false;
		if (s == e && e[-1] == ',')
			return false;
	}
	return true;
}

/** Test if a text is made of different words from a list. */
static bool is_words(const char *s, const char *e, const char *words,
		bool many)
{
	char word[24] = " ";
	size_t n, i;

	do {
		n = word_length(s, e);
		if (n == 0 || n > sizeof(word) - 3)
			return false;
		for (i = 0; i < n; i++)
			word[i + 1] = s[i] == '-' ? '-' : s[i] | 32;
		word[n + 1] = ' ';
		word[n + 2] = '\0';
		if (strstr(words, word) == NULL)
			return false;
		s += n;
		if (s < e && is_space(*s) == false)
			return false;
		while (s < e && is_space(*s))
			s++;
	} while (s < e && many);
	return s == e;
}

/** Find the end of an address at the start of a text, NULL without one. */
static const char *skip_url(const char *s, const char *e)
{
	char quote;

	if (e - s < 5 || strncasecmp(s, "url(", 4) != 0)
		return NULL;
	for (s += 4; s < e && is_space(*s); s++)
		;
	if (s < e && (*s == '"' || *s == '\'')) {
		quote = *s++;
		s = memchr(s, quote, e - s);
	}
	s = s == NULL ? NULL : memchr(s, ')', e - s);
	return s == NULL ? NULL : s + 1;
}

/** Test if a text is a paint. */
static bool is_paint(css_language *c, const char *s, const char *e)
{
	const char *p = skip_url(s, e);

	if (p != NULL) {
		for (s = p; s < e && is_space(*s); s++)
			;
		if (s == e)
			return true;
	}
	return is_word(s, e, "none") || (p == NULL &&
			(is_word(s, e, "context-fill") ||
			is_word(s, e, "context-stroke"))) || is_colour(c, s, e);
}

/* exported function documented in parse/svg.h */
bool css__svg_check(css_language *c, int property, const char *value,
		size_t len)
{
	const struct svg_property *p = &properties[property];
	const char *s = value, *e = value + len;

	if (len == 0)
		return false;
	if (is_word(s, e, "inherit") || is_word(s, e, "initial") ||
			is_word(s, e, "unset") || is_word(s, e, "revert") ||
			is_word(s, e, "revert-layer"))
		return true;
	switch (p->kind) {
	case PAINT:
		return is_paint(c, s, e);
	case COLOUR:
		return is_colour(c, s, e);
	case ALPHA:
		return is_number(s, e, false, true);
	case LENGTH:
		return is_number(s, e, true, true);
	case POSITIVE:
		return is_number(s, e, true, false);
	case RATIO:
		return is_number(s, e, false, false) && e[-1] != '%';
	case DASHES:
		return is_dashes(s, e);
	case REFERENCE:
		return is_word(s, e, "none") || skip_url(s, e) == e;
	case WORDS:
		return is_words(s, e, p->words, p->words[1] == 'n' &&
				p->words[4] == 'm');
	}
	return false;
}

/* exported function documented in libcss/hint.h */
bool css_hint_set_svg(css_hint *hint, const char *name, size_t name_len,
		const char *value, size_t len)
{
	int property = find(name, name_len);

	while (len > 0 && is_space(*value)) {
		value++;
		len--;
	}
	while (len > 0 && is_space(value[len - 1]))
		len--;
	if (property < 0 || (css__value_check(value, len) !=
			CSS_VALUE_REFERENCES && css__svg_check(NULL, property,
			value, len) == false))
		return false;
	hint->data.text.name = css__svg_name(property);
	if (hint->data.text.name == NULL)
		return false;
	if (lwc_intern_string(value, len, &hint->data.text.value) !=
			lwc_error_ok) {
		lwc_string_unref(hint->data.text.name);
		return false;
	}
	hint->prop = CSS_HINT_TEXT;
	hint->status = 1;
	return true;
}
