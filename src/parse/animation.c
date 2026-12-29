/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/** \file
 * Values of the animation-* and transition-* properties.
 *
 * Shorthands are split into their longhands. Every value is checked and
 * written in one form: times in seconds, one space after a comma.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <libcss/libcss.h>

#include "stylesheet.h"
#include "parse/animation.h"
#include "parse/math.h"
#include "select/variables.h"

#define MAX_ITEMS 256

#define MAX_ITEM 2048

#define MAX_NESTING 32

#define DEFERRED "-ns-later("

/** Kinds of values */
enum kind {
	NAME,
	TIME,
	DURATION,
	EASING,
	COUNT,
	WORDS,
	PROPERTY
};

/** A longhand property */
struct longhand {
	const char *name;	/**< Name of the property */
	enum kind kind;		/**< Kind of its values */
	const char *initial;	/**< Initial value */
	const char *words;	/**< Possible words, with spaces around them */
};

static const struct longhand longhands[] = {
	{ "animation-duration", DURATION, "0s", NULL },
	{ "animation-delay", TIME, "0s", NULL },
	{ "animation-timing-function", EASING, "ease", NULL },
	{ "animation-iteration-count", COUNT, "1", NULL },
	{ "animation-direction", WORDS, "normal",
			" normal reverse alternate alternate-reverse " },
	{ "animation-fill-mode", WORDS, "none",
			" none forwards backwards both " },
	{ "animation-play-state", WORDS, "running", " running paused " },
	{ "animation-name", NAME, "none", NULL },
	{ "animation-composition", WORDS, "replace",
			" replace add accumulate " },
	{ "transition-duration", DURATION, "0s", NULL },
	{ "transition-delay", TIME, "0s", NULL },
	{ "transition-timing-function", EASING, "ease", NULL },
	{ "transition-behavior", WORDS, "normal", " normal allow-discrete " },
	{ "transition-property", PROPERTY, "all", NULL }
};

#define FIRST_ANIMATION 0
#define LAST_ANIMATION 7
#define FIRST_TRANSITION 9
#define LAST_TRANSITION 13

static const char *const shorthands[] = { "animation", "transition" };

static bool is_space(char c)
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

/** Test if a text is a given word */
static bool is_word(const char *s, size_t len, const char *word)
{
	return len == strlen(word) && strncasecmp(s, word, len) == 0;
}

/**
 * Find a property.
 *
 * \param name  Name, which may start with -webkit-
 * \param len   Length of the name
 * \return The usual name, or NULL if the property is another one
 */
const char *css__animation_property(const char *name, size_t len)
{
	size_t i;

	if (len > 8 && strncasecmp(name, "-webkit-", 8) == 0) {
		name += 8;
		len -= 8;
	}
	if (len < 9 || ((name[0] | 0x20) != 'a' && (name[0] | 0x20) != 't'))
		return NULL;
	for (i = 0; i < 2; i++)
		if (is_word(name, len, shorthands[i]))
			return shorthands[i];
	for (i = 0; i < sizeof(longhands) / sizeof(longhands[0]); i++)
		if (is_word(name, len, longhands[i].name))
			return longhands[i].name;
	return NULL;
}

/** Test if a text is one of the keywords that all properties have */
static bool is_wide(const char *s, size_t len)
{
	return is_word(s, len, "initial") || is_word(s, len, "inherit") ||
			is_word(s, len, "unset") || is_word(s, len, "revert") ||
			is_word(s, len, "revert-layer");
}

/** Copy a text without comments and with single spaces. Returns the text, or
 * NULL if there is no memory. */
static char *tidy(const char *s, size_t len)
{
	const char *e = s + len;
	char *copy = malloc(len + 1), *out = copy;
	char quote = 0;

	if (copy == NULL)
		return NULL;
	while (s < e) {
		if (quote != 0) {
			if (*s == '\\' && e - s > 1)
				*out++ = *s++;
			else if (*s == quote)
				quote = 0;
			*out++ = *s++;
		} else if (e - s > 1 && s[0] == '/' && s[1] == '*') {
			for (s += 2; e - s > 1 && (s[0] != '*' || s[1] != '/');)
				s++;
			s = e - s > 1 ? s + 2 : e;
			if (out > copy && out[-1] != ' ')
				*out++ = ' ';
		} else if (is_space(*s)) {
			if (out > copy && out[-1] != ' ')
				*out++ = ' ';
			s++;
		} else {
			if (*s == '"' || *s == '\'')
				quote = *s;
			*out++ = *s++;
		}
	}
	if (out > copy && out[-1] == ' ')
		out--;
	*out = '\0';
	return copy;
}

/** Find the next character of a kind outside of brackets and strings, or the
 * end of the text */
static const char *find_end(const char *s, char stop)
{
	int depth = 0;
	char quote = 0;

	for (; *s != '\0'; s++) {
		if (*s == '\\' && s[1] != '\0') {
			s++;
		} else if (quote != 0) {
			if (*s == quote)
				quote = 0;
		} else if (*s == '"' || *s == '\'') {
			quote = *s;
		} else if (*s == '(') {
			depth++;
		} else if (*s == ')') {
			depth--;
		} else if (*s == stop && depth <= 0) {
			break;
		}
	}
	return s;
}

/** A number or a time */
struct amount {
	double value;	/**< The number, or the time in seconds */
	bool time;	/**< Whether it is a time */
};

static bool read_sum(const char **s, struct amount *out, int depth);

/** Go over spaces */
static void skip_spaces(const char **s)
{
	while (is_space(**s))
		(*s)++;
}

/** Read a number, a time, a bracket or a function of calc() */
static bool read_amount(const char **s, struct amount *out, int depth)
{
	static const char *const names[] = { "(", "calc(", "min(", "max(",
			"clamp(" };
	struct amount v[3];
	unsigned int i, n = 0;
	char *end;

	if (depth > MAX_NESTING)
		return false;
	for (i = 0; i < 5; i++)
		if (strncasecmp(*s, names[i], strlen(names[i])) == 0)
			break;
	if (i < 5) {
		*s += strlen(names[i]);
		do {
			if (n == 3 && i != 2 && i != 3)
				return false;
			if (n == 3)
				n = 2;
			if (read_sum(s, &v[n], depth + 1) == false ||
					v[n].time != v[0].time)
				return false;
			n++;
			if ((i == 2 || i == 3) && n > 1) {
				v[0].value = i == 2 ?
						fmin(v[0].value, v[1].value) :
						fmax(v[0].value, v[1].value);
				n = 1;
			}
			skip_spaces(s);
		} while (**s == ',' && (*s)++ != NULL);
		if (**s != ')' || (i < 2 && n != 1) || (i == 4 && n != 3))
			return false;
		(*s)++;
		*out = v[0];
		if (i == 4)
			out->value = fmax(v[0].value, fmin(v[1].value,
					v[2].value));
		return isfinite(out->value);
	}
	if (strchr("+-.0123456789", **s) == NULL || **s == '\0')
		return false;
	for (i = 0; (*s)[i] != '\0' && strchr("+-.0123456789", (*s)[i]) != NULL;
			i++)
		;
	if ((*s)[i] == 'x' || (*s)[i] == 'X')
		return false;
	out->value = strtod(*s, &end);
	if (end == *s || end[-1] == '.' || isfinite(out->value) == false)
		return false;
	*s = end;
	out->time = false;
	if (strncasecmp(*s, "ms", 2) == 0) {
		out->value /= 1000;
		out->time = true;
		*s += 2;
	} else if ((**s | 0x20) == 's') {
		out->time = true;
		(*s)++;
	}
	return ((**s | 0x20) < 'a' || (**s | 0x20) > 'z') && **s != '%' &&
			**s != '_' && (unsigned char) **s < 0x80;
}

/** Read a product of calc() */
static bool read_product(const char **s, struct amount *out, int depth)
{
	struct amount next;
	char op;

	if (read_amount(s, out, depth) == false)
		return false;
	for (;;) {
		skip_spaces(s);
		op = **s;
		if (op != '*' && op != '/')
			return isfinite(out->value);
		(*s)++;
		skip_spaces(s);
		if (read_amount(s, &next, depth) == false)
			return false;
		if (op == '*') {
			if (next.time && out->time)
				return false;
			out->value *= next.value;
			out->time |= next.time;
		} else {
			if (next.time && out->time == false)
				return false;
			out->value /= next.value;
			out->time &= next.time == false;
		}
	}
}

/** Read a sum of calc() */
static bool read_sum(const char **s, struct amount *out, int depth)
{
	struct amount next;
	char op;

	skip_spaces(s);
	if (read_product(s, out, depth) == false)
		return false;
	for (;;) {
		skip_spaces(s);
		op = **s;
		if (op != '+' && op != '-')
			return true;
		if (is_space((*s)[1]) == false)
			return false;
		(*s)++;
		skip_spaces(s);
		if (read_product(s, &next, depth) == false ||
				next.time != out->time)
			return false;
		out->value += op == '+' ? next.value : -next.value;
	}
}

/** Read an item that is one number or one time */
static bool read_item(const char *s, bool time, struct amount *out,
		bool *is_calc)
{
	const char *start = s;
	enum unit type;

	*is_calc = strchr("+-.0123456789", *s) == NULL;
	if (read_amount(&s, out, 0) && *s == '\0' && out->time == time)
		return true;
	s = start;
	if (*is_calc == false || css__math_text(&s, s + strlen(s), &out->value,
			&type) == false || *s != '\0' ||
			type != (time ? UNIT_MS : UNIT_CALC_NUMBER))
		return false;
	out->time = time;
	out->value = isnan(out->value) ? 0 : fmax(-1e9, fmin(1e9, out->value));
	if (time)
		out->value /= 1000;
	return true;
}

/** Write a number with at most six digits after the point */
static int write_number(char *out, size_t size, double value)
{
	int n = snprintf(out, size, "%.6f", value);

	if (n < 0 || (size_t) n >= size)
		return snprintf(out, size, "0");
	while (n > 0 && out[n - 1] == '0')
		n--;
	if (n > 0 && out[n - 1] == '.')
		n--;
	out[n] = '\0';
	if (strcmp(out, "-0") == 0)
		n = snprintf(out, size, "0");
	return n;
}

/** Read a plain number as an argument of a function */
static bool read_argument(const char **s, double *out)
{
	struct amount a;

	skip_spaces(s);
	if (read_amount(s, &a, 0) == false || a.time)
		return false;
	*out = a.value;
	skip_spaces(s);
	return true;
}

/** Check cubic-bezier() and write it */
static bool take_bezier(const char *s, char *out)
{
	double v[4];
	int i;

	for (i = 0; i < 4; i++) {
		if (read_argument(&s, &v[i]) == false ||
				*s++ != (i < 3 ? ',' : ')'))
			return false;
	}
	if (*s != '\0' || v[0] < 0 || v[0] > 1 || v[2] < 0 || v[2] > 1 ||
			fabs(v[1]) > 1e6 || fabs(v[3]) > 1e6)
		return false;
	out += sprintf(out, "cubic-bezier(");
	for (i = 0; i < 4; i++) {
		out += write_number(out, 40, v[i]);
		out += sprintf(out, i < 3 ? ", " : ")");
	}
	return true;
}

/** Check steps() and write it */
static bool take_steps(const char *s, char *out)
{
	static const char *const places[] = { "end", "jump-end", "start",
			"jump-start", "jump-none", "jump-both" };
	int place = 0;
	size_t len;
	double n;

	if (read_argument(&s, &n) == false || n != floor(n) || n < 1 ||
			n > 1e6)
		return false;
	if (*s == ',') {
		s++;
		skip_spaces(&s);
		len = strcspn(s, " )");
		for (; place < 6 && is_word(s, len, places[place]) == false;)
			place++;
		if (place == 6 || (place == 4 && n < 2))
			return false;
		s += len;
		skip_spaces(&s);
	}
	if (strcmp(s, ")") != 0)
		return false;
	out += sprintf(out, "steps(%d", (int) n);
	if (place >= 2)
		out += sprintf(out, ", %s", places[place == 3 ? 2 : place]);
	sprintf(out, ")");
	return true;
}

/** Check linear() and write it. Places without a value are left out, so the
 * reader spreads them. */
static bool take_linear(const char *s, char *out, size_t size)
{
	char *end = out + size - 200;
	struct amount a;
	double places[2], value = 0;
	int n = 0, items = 0;
	bool known;

	out += sprintf(out, "linear(");
	do {
		known = false;
		n = 0;
		skip_spaces(&s);
		while (*s != ',' && *s != ')') {
			const char *start = s;
			char *stop;
			double p = strtod(s, &stop);

			if (stop != s && *stop == '%') {
				if (n == 2 || isfinite(p) == false)
					return false;
				places[n++] = p;
				s = stop + 1;
			} else {
				if (known || read_amount(&s, &a, 0) == false ||
						a.time)
					return false;
				value = a.value;
				known = true;
			}
			if (s == start)
				return false;
			skip_spaces(&s);
		}
		if (known == false || out > end)
			return false;
		if (items++ > 0)
			out += sprintf(out, ", ");
		out += write_number(out, 40, value);
		for (int i = 0; i < n; i++) {
			*out++ = ' ';
			out += write_number(out, 40, places[i]);
			*out++ = '%';
		}
	} while (*s++ == ',');
	sprintf(out, ")");
	return items >= 1 && s[-1] == ')' && *s == '\0';
}

/** Check a timing function and write it */
static bool take_easing(const char *s, char *out, size_t size)
{
	static const char *const words[] = { "ease", "linear", "ease-in",
			"ease-out", "ease-in-out", "step-start", "step-end" };

	for (int i = 0; i < 7; i++) {
		if (strcasecmp(s, words[i]) != 0)
			continue;
		strcpy(out, i == 5 ? "steps(1, start)" : i == 6 ? "steps(1)" :
				words[i]);
		return true;
	}
	if (strncasecmp(s, "cubic-bezier(", 13) == 0)
		return take_bezier(s + 13, out);
	if (strncasecmp(s, "steps(", 6) == 0)
		return take_steps(s + 6, out);
	if (strncasecmp(s, "linear(", 7) == 0)
		return take_linear(s + 7, out, size);
	return false;
}

/** Tell if a text can be a name */
static bool is_name(const char *s)
{
	if (*s == '-')
		s++;
	if (*s == '\0' || (*s >= '0' && *s <= '9'))
		return false;
	for (; *s != '\0'; s++) {
		if (*s == '\\' && s[1] != '\0')
			s++;
		else if ((*s < '0' || *s > '9') && ((*s | 0x20) < 'a' ||
				(*s | 0x20) > 'z') && *s != '-' && *s != '_' &&
				(unsigned char) *s < 0x80)
			return false;
	}
	return true;
}

/** Check the name of an animation and write it */
static bool take_name(const char *s, char *out)
{
	size_t len = strlen(s);

	if (len > 1 && (*s == '"' || *s == '\'') && s[len - 1] == *s) {
		memcpy(out, s + 1, len - 2);
		out[len - 2] = '\0';
		if (is_name(out) && is_wide(out, len - 2) == false &&
				strcasecmp(out, "none") != 0)
			return true;
		strcpy(out, s);
		return len > 2;
	}
	if (is_name(s) == false || is_wide(s, len) ||
			strcasecmp(s, "default") == 0)
		return false;
	strcpy(out, strcasecmp(s, "none") == 0 ? "none" : s);
	return true;
}

/**
 * Check one item of a longhand.
 *
 * \param l     The longhand
 * \param s     Text of the item
 * \param out   Buffer of MAX_ITEM bytes for the item
 * \return Whether the item is valid
 */
static bool take_item(const struct longhand *l, const char *s, char *out)
{
	const char *start = NULL;
	struct amount a;
	bool is_calc;
	size_t i, len = strlen(s);

	if (len == 0 || len > MAX_ITEM / 2)
		return false;
	switch (l->kind) {
	case NAME:
		return take_name(s, out);
	case PROPERTY:
		if (is_name(s) == false || is_wide(s, len))
			return false;
		if (strncasecmp(s, "-webkit-", 8) == 0)
			s += 8;
		strcpy(out, s);
		if (strncmp(s, "--", 2) != 0)
			for (i = 0; out[i] != '\0'; i++)
				if (out[i] >= 'A' && out[i] <= 'Z')
					out[i] |= 0x20;
		return true;
	case TIME:
	case DURATION:
		if (l->kind == DURATION && *l->name == 'a' &&
				strcasecmp(s, "auto") == 0) {
			strcpy(out, "0s");
			return true;
		}
		if (read_item(s, true, &a, &is_calc) == false)
			return false;
		if (l->kind == DURATION && a.value < 0) {
			if (is_calc == false)
				return false;
			a.value = 0;
		}
		if (fabs(a.value) > 1e8)
			a.value = a.value < 0 ? -1e8 : 1e8;
		write_number(out, 40, a.value);
		strcat(out, "s");
		return true;
	case COUNT:
		if (strcasecmp(s, "infinite") == 0) {
			strcpy(out, "infinite");
			return true;
		}
		if (read_item(s, false, &a, &is_calc) == false ||
				(a.value < 0 && is_calc == false))
			return false;
		write_number(out, 40, a.value < 0 ? 0 : fmin(a.value, 1e9));
		return true;
	case EASING:
		return take_easing(s, out, MAX_ITEM);
	case WORDS:
		for (i = 0; i < len; i++)
			out[i] = s[i] >= 'A' && s[i] <= 'Z' ? s[i] | 0x20 :
					s[i];
		out[len] = '\0';
		start = strstr(l->words, out);
		return start != NULL && start[-1] == ' ' && start[len] == ' ';
	}
	return false;
}

/** A text that grows */
struct buffer {
	char *data;
	size_t len;
	size_t size;
};

/** Add an item to a list. Returns false if there is no memory. */
static bool add_item(struct buffer *b, const char *item)
{
	size_t len = strlen(item), size = b->len + len + 3;
	char *data;

	if (size > b->size) {
		data = realloc(b->data, size * 2);
		if (data == NULL)
			return false;
		b->data = data;
		b->size = size * 2;
	}
	if (b->len > 0) {
		memcpy(b->data + b->len, ", ", 2);
		b->len += 2;
	}
	memcpy(b->data + b->len, item, len + 1);
	b->len += len;
	return true;
}

/** Cut one item out of a text and end it with a zero */
static char *cut(char *s, char stop, char **next)
{
	char *e = (char *) find_end(s, stop);

	*next = *e == stop ? e + 1 : NULL;
	if (e > s && e[-1] == ' ')
		e[-1] = '\0';
	*e = '\0';
	return *s == ' ' ? s + 1 : s;
}

/** Check a list for one longhand and give it to the receiver */
static css_error expand_longhand(const struct longhand *l, char *text,
		css__animation_cb cb, void *pw)
{
	struct buffer list = { NULL, 0, 0 };
	char item[MAX_ITEM], *s, *next;
	css_error error = CSS_OK;
	int n = 0;

	for (s = text; s != NULL && error == CSS_OK; s = next) {
		s = cut(s, ',', &next);
		if (++n > MAX_ITEMS || take_item(l, s, item) == false ||
				(l->kind == PROPERTY &&
				strcasecmp(item, "none") == 0 &&
				(n > 1 || next != NULL)))
			error = CSS_INVALID;
		else if (add_item(&list, item) == false)
			error = CSS_NOMEM;
	}
	if (error == CSS_OK)
		error = cb(pw, l->name, list.data);
	free(list.data);
	return error;
}

/** Split a shorthand into its longhands and give them to the receiver */
static css_error expand_shorthand(int first, int last, char *text,
		css__animation_cb cb, void *pw)
{
	struct buffer list[8] = { { NULL, 0, 0 } };
	char item[MAX_ITEM], *s, *next, *word, *more;
	css_error error = CSS_OK;
	unsigned int used;
	int i, n = 0;

	for (s = text; s != NULL && error == CSS_OK; s = next) {
		s = cut(s, ',', &next);
		used = 0;
		if (++n > MAX_ITEMS || *s == '\0')
			error = CSS_INVALID;
		for (word = s; word != NULL && error == CSS_OK; word = more) {
			word = cut(word, ' ', &more);
			for (i = first; i <= last; i++) {
				if ((used & (1 << (i - first))) == 0 &&
						take_item(&longhands[i], word,
						item))
					break;
			}
			if (i > last || (longhands[i].kind == PROPERTY &&
					strcmp(item, "none") == 0 &&
					(n > 1 || next != NULL))) {
				error = CSS_INVALID;
				break;
			}
			used |= 1 << (i - first);
			if (add_item(&list[i - first], item) == false)
				error = CSS_NOMEM;
		}
		for (i = first; i <= last && error == CSS_OK; i++) {
			if ((used & (1 << (i - first))) == 0 &&
					add_item(&list[i - first],
					longhands[i].initial) == false)
				error = CSS_NOMEM;
		}
	}
	for (i = first; i <= last; i++) {
		if (error == CSS_OK)
			error = cb(pw, longhands[i].name, list[i - first].data);
		free(list[i - first].data);
	}
	return error;
}

/** Get the range of longhands of a property */
static bool get_range(const char *property, int *first, int *last)
{
	size_t i;

	*first = property == shorthands[0] ? FIRST_ANIMATION :
			FIRST_TRANSITION;
	*last = property == shorthands[0] ? LAST_ANIMATION : LAST_TRANSITION;
	if (property == shorthands[0] || property == shorthands[1])
		return true;
	for (i = 0; i < sizeof(longhands) / sizeof(longhands[0]); i++)
		if (longhands[i].name == property)
			*first = *last = i;
	return false;
}

/**
 * Check a value and split it into longhands.
 *
 * \param property  Property from css__animation_property()
 * \param text      The value, without references
 * \param len       Length of the value
 * \param cb        Receiver of the longhands. It gets nothing if the value is
 *                  not valid.
 * \param pw        Data for the receiver
 * \return CSS_OK on success, CSS_INVALID if the value is not valid,
 *         appropriate error otherwise
 */
css_error css__animation_expand(const char *property, const char *text,
		size_t len, css__animation_cb cb, void *pw)
{
	int first, last;
	bool is_short = get_range(property, &first, &last);
	char *copy = tidy(text, len);
	css_error error = CSS_OK;

	if (copy == NULL)
		return CSS_NOMEM;
	if (is_wide(copy, strlen(copy))) {
		for (int i = first; i <= last && error == CSS_OK; i++)
			error = cb(pw, longhands[i].name, copy);
	} else if (is_short) {
		error = expand_shorthand(first, last, copy, cb, pw);
	} else {
		error = expand_longhand(&longhands[first], copy, cb, pw);
	}
	free(copy);
	return error;
}

/**
 * Give the longhands of a value with references to the receiver.
 *
 * Every longhand gets the whole value, which css__animation_compute() can
 * split when the variables are known.
 */
css_error css__animation_defer(const char *property, const char *text,
		size_t len, css__animation_cb cb, void *pw)
{
	css_error error = CSS_OK;
	int first, last;
	char *value;

	get_range(property, &first, &last);
	value = malloc(sizeof(DEFERRED) + strlen(property) + len + 3);
	if (value == NULL)
		return CSS_NOMEM;
	sprintf(value, "%s%s,%.*s)", DEFERRED, property, (int) len, text);
	for (int i = first; i <= last && error == CSS_OK; i++)
		error = cb(pw, longhands[i].name, value);
	free(value);
	return error;
}

/** Choice of one longhand of a shorthand */
struct choice {
	const char *name;	/**< The wanted one */
	lwc_string *value;	/**< Its value, or NULL */
};

/** Keep the value of the wanted longhand */
static css_error choose(void *pw, const char *name, const char *value)
{
	struct choice *c = pw;

	if (strcmp(name, c->name) == 0 && c->value == NULL &&
			lwc_intern_string(value, strlen(value), &c->value) !=
			lwc_error_ok)
		return CSS_NOMEM;
	return CSS_OK;
}

/**
 * Get the computed value of a longhand.
 *
 * \param name    Name of the longhand
 * \param value   Declared value
 * \param vars    Variables of the element
 * \param parent  Values of the parent, or NULL
 * \return The value with a reference, or NULL for the initial value
 */
lwc_string *css__animation_compute(lwc_string *name, lwc_string *value,
		const css_variables *vars, const css_variables *parent)
{
	struct choice c = { lwc_string_data(name), NULL };
	lwc_string *text = NULL;
	const char *s, *comma;

	if (lwc_string_length(value) > sizeof(DEFERRED) - 1 &&
			memcmp(lwc_string_data(value), DEFERRED,
			sizeof(DEFERRED) - 1) == 0) {
		text = css__variables_substitute(value, vars);
		if (text == NULL)
			return NULL;
		s = lwc_string_data(text) + sizeof(DEFERRED) - 1;
		comma = strchr(s, ',');
		if (comma != NULL)
			css__animation_expand(css__animation_property(s,
					comma - s), comma + 1,
					lwc_string_data(text) +
					lwc_string_length(text) - comma - 2,
					choose, &c);
		lwc_string_unref(text);
		value = c.value;
		if (value == NULL)
			return NULL;
	} else {
		lwc_string_ref(value);
	}
	if (is_wide(lwc_string_data(value), lwc_string_length(value)) ==
			false)
		return value;
	text = strcasecmp(lwc_string_data(value), "inherit") == 0 &&
			parent != NULL ? css__variables_find(parent, name) :
			NULL;
	lwc_string_unref(value);
	return text != NULL ? lwc_string_ref(text) : NULL;
}

/* exported function documented in libcss/computed.h */
css_error css_animation_normalise(const char *property, const char *text,
		size_t len, lwc_string **value)
{
	struct choice c = { css__animation_property(property,
			strlen(property)), NULL };
	css_error error;

	if (c.name == NULL)
		return CSS_BADPARM;
	error = css__animation_expand(c.name, text, len, choose, &c);
	*value = c.value;
	return error;
}
