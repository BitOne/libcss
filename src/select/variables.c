/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 */

/** \file
 * Custom properties and the declarations that refer to them.
 *
 * Values are kept as text, because the meaning of the text is only known
 * where it is used.
 */

#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <libcss/libcss.h>

#include "stylesheet.h"
#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/mq.h"
#include "parse/propstrings.h"
#include "select/helpers.h"
#include "select/mq.h"
#include "select/propget.h"
#include "select/propset.h"
#include "select/computed.h"
#include "select/unit.h"
#include "select/select.h"
#include "select/properties/helpers.h"
#include "select/strings.h"
#include "parse/svg.h"
#include "select/container.h"
#include "select/variables.h"
#include "utils/utils.h"

/** Longest value that substitution may produce, in bytes */
#define MAX_VALUE (256 * 1024)

/** Deepest nesting of fallback values */
#define MAX_DEPTH 64

/** Deepest nesting of brackets */
#define MAX_BRACKETS 256

/** Number of bins for sets of variables */
#define SET_BINS 256

/** Number of bins for resolved declarations in a sheet */
#define RESOLVED_BINS 64

/** Number of resolved declarations a sheet keeps */
#define RESOLVED_MAX 2048

typedef enum token_kind {
	T_SPACE,
	T_COMMENT,
	T_STRING,
	T_BAD,
	T_URL,
	T_FUNCTION,
	T_IDENT,
	T_HASH,
	T_AT,
	T_NUMBER,
	T_PERCENTAGE,
	T_DIMENSION,
	T_OPEN,
	T_CLOSE,
	T_CHAR,
	T_END
} token_kind;

/** A piece of a value */
typedef struct token {
	token_kind kind;
	const char *s;
	const char *e;
} token;

/** Text that is being built */
typedef struct output {
	char *data;
	size_t len;
	size_t size;
	token_kind last;	/**< Kind of the last token */
	char last_char;		/**< Last character of the last token */
} output;

/** A resolved declaration that is kept with its sheet */
typedef struct resolved {
	struct resolved *next;
	lwc_string *property;
	lwc_string *text;
	css_stylesheet *sheet;	/**< Sheet with the one declaration */
} resolved;

struct css_resolved_cache {
	uint32_t count;
	resolved *bin[RESOLVED_BINS];
};

/** The variables of one element while they are resolved */
typedef struct resolution {
	const css_variables *parent;	/**< Inherited variables, or NULL */
	const css_variable *declared;	/**< Declared ones, sorted by name */
	uint32_t count;			/**< Number of declared ones */
	lwc_string **value;		/**< Values, or NULL if invalid */
	uint32_t *index;		/**< Order of visit, 0 if not visited */
	uint32_t *low;			/**< Lowest index that can be reached */
	uint32_t *stack;		/**< Variables of unfinished cycles */
	bool *stacked;			/**< Whether a variable is on the stack */
	uint32_t depth;			/**< Size of the stack */
	uint32_t visited;		/**< Number of visited variables */
} resolution;

static css_variables *sets[SET_BINS];

/** Number of answers of css__variables_create() that are remembered */
#define ANSWERS 128

/** Most declared variables in such an answer */
#define ANSWER_VARIABLES 16

/** Answer of css__variables_create(), it holds references */
typedef struct answer {
	css_variables *parent;
	css_variables *result;		/**< NULL if this place is free */
	uint32_t count;
	css_variable declared[ANSWER_VARIABLES];
} answer;

/** Recent answers */
static answer answers[ANSWERS];

/** Number of substituted values that are remembered */
#define TEXTS 512

/** Value in which the variables are replaced, it holds references */
typedef struct replaced {
	lwc_string *value;		/**< NULL if this place is free */
	css_variables *vars;
	lwc_string *text;
} replaced;

/** Recently substituted values */
static replaced texts[TEXTS];

/** Types of the document whose styles are made, or NULL */
static const css_registry *registry;

/** Element whose styles are made */
static css_select_state *typing;

/** A sheet to read the values of attributes with */
static css_stylesheet *reader;

/** Attributes whose values are being replaced */
static lwc_string *attributes[MAX_DEPTH + 1];
static int n_attributes;

static const css_registered *registered(const lwc_string *name);
static bool substitute(output *out, const char *s, const char *e,
		const resolution *r, const css_variables *vars, int depth);
static bool put_value(css_stylesheet *sheet, const char *syntax,
		const char *syntax_end, const char *s, const char *e,
		output *out);
static bool is_universal(const char *s, const char *e);
static bool is_syntax(const char *s, const char *e);
static bool has_address(const char *s, const char *e);
static bool is_local(lwc_string *name);
static bool is_text(const char *s, const char *e, const char *word);
static lwc_string *typed_value(const css_registered *type, lwc_string *text);

static bool is_space(char c)
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

static bool is_digit(char c)
{
	return c >= '0' && c <= '9';
}

static bool is_hex(char c)
{
	return is_digit(c) || ((c | 0x20) >= 'a' && (c | 0x20) <= 'f');
}

static bool is_name_start(char c)
{
	return ((c | 0x20) >= 'a' && (c | 0x20) <= 'z') || c == '_' ||
			(unsigned char) c >= 0x80;
}

/** Test for an escape sequence */
static bool is_escape(const char *s, const char *e)
{
	return e - s > 1 && s[0] == '\\' && s[1] != '\n' && s[1] != '\r' &&
			s[1] != '\f';
}

/** Test for the start of an identifier */
static bool starts_ident(const char *s, const char *e)
{
	if (s < e && *s == '-') {
		s++;
		if (s < e && *s == '-')
			return true;
	}
	return s < e && (is_name_start(*s) || is_escape(s, e));
}

/** Test for the start of a number */
static bool starts_number(const char *s, const char *e)
{
	if (s < e && (*s == '+' || *s == '-'))
		s++;
	if (s < e && *s == '.')
		s++;
	return s < e && is_digit(*s);
}

/** Skip an escape sequence */
static const char *skip_escape(const char *s, const char *e)
{
	int digits = 0;

	s++;
	if (is_hex(*s) == false)
		return s + 1;
	while (s < e && digits < 6 && is_hex(*s)) {
		s++;
		digits++;
	}
	return s < e && is_space(*s) ? s + 1 : s;
}

/** Skip the characters of a name */
static const char *skip_name(const char *s, const char *e)
{
	while (s < e) {
		if (is_name_start(*s) || is_digit(*s) || *s == '-')
			s++;
		else if (is_escape(s, e))
			s = skip_escape(s, e);
		else
			break;
	}
	return s;
}

/** Skip white space */
static const char *skip_space(const char *s, const char *e)
{
	while (s < e && is_space(*s))
		s++;
	return s;
}

/** Skip the digits, the dot and the exponent of a number */
static const char *skip_number(const char *s, const char *e)
{
	const char *p;

	if (s < e && (*s == '+' || *s == '-'))
		s++;
	while (s < e && is_digit(*s))
		s++;
	if (e - s > 1 && *s == '.' && is_digit(s[1])) {
		s++;
		while (s < e && is_digit(*s))
			s++;
	}
	if (s < e && (*s | 0x20) == 'e') {
		p = s + 1;
		if (p < e && (*p == '+' || *p == '-'))
			p++;
		if (p < e && is_digit(*p)) {
			while (p < e && is_digit(*p))
				p++;
			s = p;
		}
	}
	return s;
}

/** Read the rest of a string. The opening quote is at s. */
static token read_string(const char *s, const char *e)
{
	token t = { T_STRING, s, s + 1 };

	while (t.e < e && *t.e != *s) {
		if (*t.e == '\n' || *t.e == '\r' || *t.e == '\f') {
			t.kind = T_BAD;
			return t;
		}
		t.e += (*t.e == '\\' && e - t.e > 1) ? 2 : 1;
	}
	if (t.e < e)
		t.e++;
	return t;
}

/** Read the rest of url(. Returns a function if the address has quotes. */
static token read_url(const char *s, const char *inside, const char *e)
{
	const char *p = skip_space(inside, e);
	token t = { T_URL, s, inside };

	if (p < e && (*p == '"' || *p == '\'')) {
		t.kind = T_FUNCTION;
		return t;
	}
	while (p < e && *p != ')') {
		if (is_escape(p, e)) {
			p = skip_escape(p, e);
			continue;
		}
		if (*p == '"' || *p == '\'' || *p == '(' || *p == '\\' ||
				(is_space(*p) && skip_space(p, e) < e &&
				*skip_space(p, e) != ')'))
			t.kind = T_BAD;
		p++;
	}
	t.e = p < e ? p + 1 : e;
	return t;
}

/** Get the next token of a value */
static token next_token(const char *s, const char *e)
{
	token t = { T_CHAR, s, s + 1 };

	if (s >= e) {
		t.kind = T_END;
		t.e = s;
	} else if (is_space(*s)) {
		t.kind = T_SPACE;
		t.e = skip_space(s, e);
	} else if (e - s > 1 && s[0] == '/' && s[1] == '*') {
		t.kind = T_COMMENT;
		for (t.e = s + 2; t.e < e; t.e++) {
			if (e - t.e > 1 && t.e[0] == '*' && t.e[1] == '/') {
				t.e += 2;
				break;
			}
		}
	} else if (*s == '"' || *s == '\'') {
		return read_string(s, e);
	} else if (starts_number(s, e)) {
		t.e = skip_number(s, e);
		t.kind = T_NUMBER;
		if (t.e < e && *t.e == '%') {
			t.kind = T_PERCENTAGE;
			t.e++;
		} else if (starts_ident(t.e, e)) {
			t.kind = T_DIMENSION;
			t.e = skip_name(t.e, e);
		}
	} else if (e - s > 2 && memcmp(s, "-->", 3) == 0) {
		t.e = s + 3;
	} else if (e - s > 3 && memcmp(s, "<!--", 4) == 0) {
		t.e = s + 4;
	} else if (starts_ident(s, e)) {
		t.kind = T_IDENT;
		t.e = skip_name(s, e);
		if (t.e < e && *t.e == '(') {
			t.kind = T_FUNCTION;
			t.e++;
			if (t.e - s == 4 && strncasecmp(s, "url", 3) == 0)
				return read_url(s, t.e, e);
		}
	} else if (*s == '#' && skip_name(s + 1, e) > s + 1) {
		t.kind = T_HASH;
		t.e = skip_name(s + 1, e);
	} else if (*s == '@' && starts_ident(s + 1, e)) {
		t.kind = T_AT;
		t.e = skip_name(s + 1, e);
	} else if (*s == '(' || *s == '[' || *s == '{') {
		t.kind = T_OPEN;
	} else if (*s == ')' || *s == ']' || *s == '}') {
		t.kind = T_CLOSE;
	}
	return t;
}

/** Get the bracket that closes a function or a block */
static char closing(const token *t)
{
	return t->kind == T_FUNCTION || *t->s == '(' ? ')' :
			*t->s == '[' ? ']' : '}';
}

/** Test if a token is a function with a given name */
static bool is_function(const token *t, const char *name)
{
	return t->kind == T_FUNCTION &&
			(size_t) (t->e - t->s) == strlen(name) + 1 &&
			strncasecmp(t->s, name, strlen(name)) == 0;
}

/** Test if a token starts sibling-index() or sibling-count() */
static bool is_counting(const token *t)
{
	return is_function(t, "sibling-index") ||
			is_function(t, "sibling-count");
}

/** Test if a token is a reference */
static bool is_reference(const token *t)
{
	return is_function(t, "var") || is_function(t, "env") ||
			is_function(t, "attr") || is_counting(t);
}

/* Exported function documented in variables.h */
bool css__is_reference_name(lwc_string *name)
{
	static const char *const names[] = { "var", "env", "attr",
			"sibling-index", "sibling-count" };
	size_t i, len = lwc_string_length(name);

	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
		if (strlen(names[i]) == len && strncasecmp(
				lwc_string_data(name), names[i], len) == 0)
			return true;
	return false;
}

/* Exported function documented in variables.h */
bool css__is_colour_function(const char *name, size_t len)
{
	static const char *const names[] = { "color-mix", "rgb", "rgba", "hsl",
			"hsla", "hwb", "lab", "oklab", "lch", "oklch", "color",
			"contrast-color" };
	size_t i;

	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
		if (strlen(names[i]) == len &&
				strncasecmp(name, names[i], len) == 0)
			return true;
	return false;
}

/** Follow the brackets of a value to know if a token is in a colour function */
static void follow_colour(const token *t, int *depth)
{
	if (t->kind == T_OPEN || t->kind == T_FUNCTION) {
		if (*depth > 0 || (t->kind == T_FUNCTION &&
				css__is_colour_function(t->s, t->e - t->s - 1)))
			(*depth)++;
	} else if (t->kind == T_CLOSE && *depth > 0) {
		(*depth)--;
	}
}

/** Test if a token is the word currentcolor */
static bool is_current(const token *t)
{
	return t->kind == T_IDENT && t->e - t->s == 12 &&
			strncasecmp(t->s, "currentcolor", 12) == 0;
}

/** Get the unit of a token that belongs to containers, or NULL */
static const char *container_unit(const token *t)
{
	static const char *const units[] = { "cqw", "cqh", "cqi", "cqb",
			"cqmin", "cqmax" };
	const char *s;
	size_t i, len;

	if (t->kind != T_DIMENSION)
		return NULL;
	s = skip_number(t->s, t->e);
	len = t->e - s;
	if (len < 3 || strncasecmp(s, "cq", 2) != 0)
		return NULL;
	for (i = 0; i < sizeof(units) / sizeof(units[0]); i++)
		if (strlen(units[i]) == len &&
				strncasecmp(s, units[i], len) == 0)
			return units[i];
	return NULL;
}

/** Remove white space and, if asked, comments at both ends of a text */
static void trim(const char **s, const char **e, bool comments)
{
	const char *p, *end = *s;
	token t;

	while ((t = next_token(*s, *e)).kind == T_SPACE ||
			(comments && t.kind == T_COMMENT))
		*s = t.e;
	end = *s;
	for (p = *s; (t = next_token(p, *e)).kind != T_END; p = t.e) {
		if (t.kind != T_SPACE &&
				(comments == false || t.kind != T_COMMENT))
			end = t.e;
	}
	*e = end;
}

/**
 * Find the end of the arguments of a function or of a block.
 *
 * \param open   Token that opens the function or block
 * \param e      End of the text
 * \param comma  Updated to the first comma of the content, or NULL.
 *               May be NULL.
 * \param after  Updated to the text after the closing bracket
 * \return End of the content, which is e if the bracket is missing
 */
static const char *skip_content(const token *open, const char *e,
		const char **comma, const char **after)
{
	const char *s = open->e;
	char want[MAX_BRACKETS];
	uint32_t depth = 0;
	token t;

	want[depth++] = closing(open);
	if (comma != NULL)
		*comma = NULL;
	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (t.kind == T_OPEN || t.kind == T_FUNCTION) {
			if (depth == MAX_BRACKETS)
				break;
			want[depth++] = closing(&t);
		} else if (t.kind == T_CLOSE) {
			if (*t.s == want[depth - 1] && --depth == 0) {
				*after = t.e;
				return s;
			}
		} else if (depth == 1 && comma != NULL && *comma == NULL &&
				t.kind == T_CHAR && *t.s == ',') {
			*comma = s;
		}
	}
	*after = e;
	return e;
}

/** Remove the braces of a text that is one block */
static void unwrap(const char **s, const char **e)
{
	const char *end, *after;
	token t;

	trim(s, e, true);
	t = next_token(*s, *e);
	if (t.kind != T_OPEN || *t.s != '{')
		return;
	end = skip_content(&t, *e, NULL, &after);
	if (after != *e)
		return;
	*s += 1;
	*e = end;
	trim(s, e, true);
}

/** Put a code point into a buffer as UTF-8 */
static size_t put_code_point(char *out, uint32_t c)
{
	if (c == 0 || c > 0x10ffff || (c >= 0xd800 && c < 0xe000))
		c = 0xfffd;
	if (c < 0x80) {
		out[0] = c;
		return 1;
	}
	if (c < 0x800) {
		out[0] = 0xc0 | (c >> 6);
		out[1] = 0x80 | (c & 0x3f);
		return 2;
	}
	if (c < 0x10000) {
		out[0] = 0xe0 | (c >> 12);
		out[1] = 0x80 | ((c >> 6) & 0x3f);
		out[2] = 0x80 | (c & 0x3f);
		return 3;
	}
	out[0] = 0xf0 | (c >> 18);
	out[1] = 0x80 | ((c >> 12) & 0x3f);
	out[2] = 0x80 | ((c >> 6) & 0x3f);
	out[3] = 0x80 | (c & 0x3f);
	return 4;
}

/** Make a string of an identifier and replace its escapes */
static lwc_string *intern_name(const char *s, const char *e)
{
	lwc_string *name = NULL;
	char *buf, *out, digits[8];
	const char *end;
	size_t n;

	if (memchr(s, '\\', e - s) == NULL)
		return lwc_intern_string(s, e - s, &name) == lwc_error_ok ?
				name : NULL;
	buf = out = malloc((e - s) * 2 + 4);
	if (buf == NULL)
		return NULL;
	while (s < e) {
		if (is_escape(s, e) == false) {
			*out++ = *s++;
			continue;
		}
		end = skip_escape(s, e);
		if (is_hex(s[1])) {
			for (n = 0; n < 6 && s + 1 + n < end &&
					is_hex(s[1 + n]); n++)
				digits[n] = s[1 + n];
			digits[n] = '\0';
			out += put_code_point(out, strtoul(digits, NULL, 16));
		} else {
			*out++ = s[1];
		}
		s = end;
	}
	if (lwc_intern_string(buf, out - buf, &name) != lwc_error_ok)
		name = NULL;
	free(buf);
	return name;
}

/** The arguments of a function that is replaced */
typedef struct reference {
	const char *name;	/**< Start of the name */
	const char *name_end;	/**< End of the name */
	const char *fallback;	/**< Start of the fallback, or NULL */
	const char *end;	/**< End of the fallback */
	const char *after;	/**< Text after the function */
} reference;

/**
 * Test if an argument mixes a {} block with something else.
 *
 * A comma outside of a block separates, so it counts as something else.
 */
static bool is_mixed(const char *s, const char *e)
{
	bool block = false, other = false;
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (t.kind == T_SPACE || t.kind == T_COMMENT)
			continue;
		if (block || (other && t.kind == T_OPEN && *t.s == '{'))
			return true;
		if (t.kind == T_OPEN && *t.s == '{')
			block = true;
		else
			other = true;
		if (t.kind == T_OPEN || t.kind == T_FUNCTION)
			skip_content(&t, e, NULL, &t.e);
	}
	return false;
}

/** Test if a text has a ; or ! outside of brackets */
static bool has_stop(const char *s, const char *e)
{
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (t.kind == T_CHAR && (*t.s == ';' || *t.s == '!'))
			return true;
		if (t.kind == T_OPEN || t.kind == T_FUNCTION)
			skip_content(&t, e, NULL, &t.e);
	}
	return false;
}

/** What attr() asks for */
typedef struct attribute {
	const char *name;	/**< Name of the attribute */
	const char *name_end;	/**< End of the name */
	const char *type;	/**< Syntax or unit, NULL for a string */
	const char *type_end;	/**< End of the syntax or unit */
	bool syntax;		/**< Whether the type is a syntax */
	bool plain;		/**< Whether no type is given */
} attribute;

/** Test if a word is a unit that attr() knows */
static bool is_unit(const char *s, const char *e)
{
	static const char units[] = " % number em ex cap ch ic rem rex rcap "
			"rch ric lh rlh vw vh vi vb vmin vmax svw svh svi svb "
			"svmin svmax lvw lvh lvi lvb lvmin lvmax dvw dvh dvi "
			"dvb dvmin dvmax cqw cqh cqi cqb cqmin cqmax cm mm q "
			"in pt pc px deg grad rad turn s ms hz khz dpi dpcm "
			"dppx x fr ";
	char word[16];
	size_t i, n = e - s;

	if (n > sizeof(word) - 3)
		return false;
	word[0] = ' ';
	for (i = 0; i < n; i++)
		word[i + 1] = s[i] >= 'A' && s[i] <= 'Z' ? s[i] + 32 : s[i];
	word[n + 1] = ' ';
	word[n + 2] = '\0';
	return strstr(units, word) != NULL;
}

/**
 * Read the name and the type of attr().
 *
 * \param s  Start of the arguments
 * \param e  End of the arguments before the fallback
 * \param a  Updated to what is asked for
 * \return false if the arguments are not valid
 */
static bool read_attribute(const char *s, const char *e, attribute *a)
{
	token t;

	memset(a, 0, sizeof(*a));
	trim(&s, &e, true);
	t = next_token(s, e);
	if (t.kind != T_CHAR || *t.s != '|') {
		if (t.kind != T_IDENT)
			return false;
		a->name = t.s;
		a->name_end = s = t.e;
		t = next_token(s, e);
	}
	if (t.kind == T_CHAR && *t.s == '|') {
		t = next_token(t.e, e);
		if (t.kind != T_IDENT)
			return false;
		a->name = t.s;
		a->name_end = s = t.e;
	}
	trim(&s, &e, true);
	a->plain = s == e;
	if (s == e || (e - s == 10 && strncasecmp(s, "raw-string", 10) == 0))
		return true;
	a->type = s;
	a->type_end = e;
	t = next_token(s, e);
	if (is_function(&t, "type")) {
		a->syntax = true;
		a->type = t.e;
		a->type_end = skip_content(&t, e, NULL, &s);
		trim(&a->type, &a->type_end, true);
		return s == e && is_syntax(a->type, a->type_end);
	}
	return t.e == e && is_unit(s, e);
}

/**
 * Read the arguments of a function that is replaced.
 *
 * \param t  The function token
 * \param e  End of the text
 * \param r  Updated to the arguments
 * \return false if the declaration is not valid
 */
static bool read_reference(const token *t, const char *e, reference *r)
{
	const char *comma;
	attribute wanted;

	r->end = skip_content(t, e, &comma, &r->after);
	r->fallback = comma != NULL ? comma + 1 : NULL;
	r->name = t->e;
	r->name_end = comma != NULL ? comma : r->end;
	if (is_counting(t)) {
		trim(&r->name, &r->end, true);
		r->name_end = r->end;
		return r->name == r->end;
	}
	if (is_mixed(r->name, r->name_end) || has_stop(t->e, r->end) ||
			(comma != NULL && is_mixed(r->fallback, r->end)))
		return false;
	unwrap(&r->name, &r->name_end);
	if (comma != NULL)
		unwrap(&r->fallback, &r->end);
	return r->name != r->name_end && (is_function(t, "attr") == false ||
			read_attribute(r->name, r->name_end, &wanted));
}

/** Test if two tokens would become another token without a separator */
static bool sticks(token_kind last, char last_char, const token *t)
{
	bool name = t->kind == T_IDENT || t->kind == T_FUNCTION ||
			t->kind == T_URL;
	bool number = t->kind == T_NUMBER || t->kind == T_PERCENTAGE ||
			t->kind == T_DIMENSION;
	bool dash = t->kind == T_CHAR && *t->s == '-';

	switch (last) {
	case T_IDENT:
		return name || number || dash ||
				(t->kind == T_OPEN && *t->s == '(');
	case T_AT:
	case T_HASH:
	case T_DIMENSION:
		return name || number || dash;
	case T_NUMBER:
		return name || number || (t->kind == T_CHAR && *t->s == '%');
	case T_CHAR:
		if (last_char == '#' || last_char == '-')
			return name || number || dash;
		if (last_char == '@')
			return name || dash;
		if (last_char == '.' || last_char == '+')
			return number;
		return last_char == '/' && t->kind == T_CHAR && *t->s == '*';
	default:
		return false;
	}
}

/** Add bytes to the output */
static bool put(output *out, const char *s, size_t len)
{
	size_t size = out->size;
	char *data;

	if (out->len + len > MAX_VALUE)
		return false;
	if (out->len + len > size) {
		while (out->len + len > size)
			size = size == 0 ? 128 : size * 2;
		data = realloc(out->data, size);
		if (data == NULL)
			return false;
		out->data = data;
		out->size = size;
	}
	memcpy(out->data + out->len, s, len);
	out->len += len;
	return true;
}

/** Add a token to the output */
static bool put_token(output *out, const token *t)
{
	if (sticks(out->last, out->last_char, t) && put(out, "/**/", 4) == false)
		return false;
	out->last = t->kind;
	out->last_char = t->e[-1];
	return put(out, t->s, t->e - t->s);
}

/** Add a text without references to the output */
static bool put_text(output *out, const char *s, const char *e)
{
	token first, t;
	const char *p;

	if (s == e)
		return true;
	first = next_token(s, e);
	if (put_token(out, &first) == false)
		return false;
	for (p = first.e; (t = next_token(p, e)).kind != T_END; p = t.e) {
		out->last = t.kind;
		out->last_char = t.e[-1];
	}
	return put(out, first.e, e - first.e);
}

/** Find a variable among sorted ones. Returns their number if missing. */
static uint32_t find(const css_variable *item, uint32_t count,
		const lwc_string *name)
{
	uint32_t low = 0, high = count, middle;

	while (low < high) {
		middle = (low + high) / 2;
		if ((uintptr_t) item[middle].name < (uintptr_t) name)
			low = middle + 1;
		else
			high = middle;
	}
	return low < count && item[low].name == name ? low : count;
}

/** Get the value of a variable, or NULL */
static lwc_string *lookup_set(const resolution *r, const css_variables *vars,
		const lwc_string *name)
{
	uint32_t i;

	if (r != NULL) {
		i = find(r->declared, r->count, name);
		if (i < r->count)
			return r->value[i];
		vars = r->parent;
	}
	if (vars == NULL)
		return NULL;
	i = find(vars->item, vars->count, name);
	return i < vars->count ? vars->item[i].value : NULL;
}

/** Get the value of a variable or its initial value, or NULL */
static lwc_string *lookup(const resolution *r, const css_variables *vars,
		const lwc_string *name)
{
	lwc_string *value = lookup_set(r, vars, name);
	const css_registered *type;

	if (value != NULL)
		return value;
	type = registered(name);
	return type != NULL ? type->initial : NULL;
}

/** Add a text as a string in quotes to the output */
static bool put_quoted(output *out, const char *s, const char *e)
{
	bool ok;
	char code[8];

	if (put(out, "\"", 1) == false)
		return false;
	for (; s < e; s++) {
		if (*s == '"' || *s == '\\')
			ok = put(out, "\\", 1) && put(out, s, 1);
		else if (*s == '\n' || *s == '\r' || *s == '\f')
			ok = put(out, code, sprintf(code, "\\%x ", *s));
		else
			ok = put(out, s, 1);
		if (ok == false)
			return false;
	}
	out->last = T_STRING;
	out->last_char = '"';
	return put(out, "\"", 1);
}

/** Add how many elements are around the element, or its place, to the output */
static bool put_count(output *out, const token *t)
{
	int32_t before = 0, after = 0;
	char text[16];

	if (typing == NULL || typing->node == NULL)
		return false;
	typing->node_data->flags |= CSS_NODE_FLAGS_TAINT_SIBLING;
	typing->unsteady = true;
	typing->handler->node_count_siblings(typing->pw, typing->node, false,
			false, &before);
	if (is_function(t, "sibling-count"))
		typing->handler->node_count_siblings(typing->pw, typing->node,
				false, true, &after);
	return put_text(out, text, text + sprintf(text, "%d",
			(int) (before + 1 + after)));
}

/**
 * Add the value of an attribute with a type to the output.
 *
 * \param out    Output to add to
 * \param a      What is asked for
 * \param value  Value of the attribute
 * \param r      Variables that are being resolved, or NULL
 * \param vars   Variables to use if r is NULL, or NULL
 * \param depth  Depth of nested references
 * \return false if the value does not have the type
 */
static bool put_attribute(output *out, const attribute *a, lwc_string *value,
		const resolution *r, const css_variables *vars, int depth)
{
	const char *s = lwc_string_data(value);
	const char *e = s + lwc_string_length(value);
	output text = { NULL, 0, 0, T_SPACE, 0 };
	output typed = { NULL, 0, 0, T_SPACE, 0 };
	token t;
	bool ok;

	if (a->type == NULL)
		return put_quoted(out, s, e);
	if (a->syntax == false) {
		trim(&s, &e, true);
		t = next_token(s, e);
		if (t.kind != T_NUMBER || t.e != e)
			return false;
		ok = put_text(&text, s, e) && (a->type_end - a->type == 6 ||
				put(&text, a->type, a->type_end - a->type)) &&
				put_text(out, text.data, text.data + text.len);
		free(text.data);
		return ok;
	}
	if (css__value_check(s, e - s) == CSS_VALUE_INVALID ||
			substitute(&text, s, e, r, vars, depth + 1) == false) {
		free(text.data);
		return false;
	}
	s = text.len > 0 ? text.data : "";
	e = s + text.len;
	ok = is_universal(a->type, a->type_end) || (reader != NULL &&
			put_value(reader, a->type, a->type_end, s, e, &typed));
	ok = ok && has_address(s, e) == false && put_text(out, s, e);
	free(typed.data);
	free(text.data);
	return ok;
}

/** What became of an attr() */
typedef enum attribute_result {
	ATTRIBUTE_DONE,		/**< Its value is in the output */
	ATTRIBUTE_MISSING,	/**< The fallback is needed */
	ATTRIBUTE_INVALID	/**< The whole value is invalid */
} attribute_result;

/** Replace one attr(), see substitute() */
static attribute_result replace_attribute(output *out, const reference *ref,
		const resolution *r, const css_variables *vars, int depth)
{
	attribute a;
	lwc_string *name, *value = NULL;
	attribute_result result = ATTRIBUTE_MISSING;
	output back = *out;
	int i;

	if (typing == NULL || typing->node == NULL ||
			typing->handler->node_attribute == NULL ||
			read_attribute(ref->name, ref->name_end, &a) == false)
		return ATTRIBUTE_INVALID;
	name = intern_name(a.name, a.name_end);
	if (name == NULL)
		return ATTRIBUTE_INVALID;
	for (i = 0; i < n_attributes; i++)
		if (attributes[i] == name)
			result = ATTRIBUTE_INVALID;
	if (result != ATTRIBUTE_INVALID && n_attributes <= MAX_DEPTH) {
		typing->node_data->flags |= CSS_NODE_FLAGS_TAINT_ATTRIBUTE;
		typing->unsteady = true;
		typing->handler->node_attribute(typing->pw, typing->node,
				name, &value);
		attributes[n_attributes++] = name;
		if (value != NULL && put_attribute(out, &a, value, r, vars,
				depth))
			result = ATTRIBUTE_DONE;
		else if (value == NULL && a.plain && ref->fallback == NULL)
			result = put_quoted(out, "", "") ? ATTRIBUTE_DONE :
					ATTRIBUTE_INVALID;
		n_attributes--;
	}
	if (value != NULL)
		lwc_string_unref(value);
	if (result == ATTRIBUTE_MISSING) {
		out->len = back.len;
		out->last = back.last;
		out->last_char = back.last_char;
	}
	lwc_string_unref(name);
	return result;
}

/** Get the value of an environment variable, or NULL */
static const char *environment(const lwc_string *name)
{
	static const char prefix[] = "safe-area-inset-";

	return lwc_string_length(name) > sizeof(prefix) - 1 &&
			memcmp(lwc_string_data(name), prefix,
			sizeof(prefix) - 1) == 0 ? "0px" : NULL;
}

/**
 * Get the name a reference is about.
 *
 * \param t      The function token
 * \param ref    Its arguments
 * \param r      Variables that are being resolved, or NULL
 * \param vars   Variables to use if r is NULL, or NULL
 * \param depth  Depth of nested references
 * \return The name with a reference, or NULL if it is not a valid name
 */
static lwc_string *get_name(const token *t, const reference *ref,
		const resolution *r, const css_variables *vars, int depth)
{
	output out = { NULL, 0, 0, T_SPACE, 0 };
	const char *s = ref->name, *e = ref->name_end;
	lwc_string *name = NULL;
	token p = next_token(s, e);

	if (p.kind != T_IDENT || p.e != e) {
		if (substitute(&out, s, e, r, vars, depth + 1) && out.len > 0) {
			s = out.data;
			e = s + out.len;
			trim(&s, &e, true);
			p = next_token(s, e);
		}
	}
	if (p.kind == T_IDENT && (is_function(t, "env") || (p.e == e &&
			p.e - p.s > 2 && p.s[0] == '-' && p.s[1] == '-')))
		name = intern_name(p.s, p.e);
	free(out.data);
	return name;
}

/**
 * Replace the references of a text by the values.
 *
 * \param out    Output to add to
 * \param s      Start of the text
 * \param e      End of the text
 * \param r      Variables that are being resolved, or NULL
 * \param vars   Variables to use if r is NULL, or NULL
 * \param depth  Depth of nested references
 * \return false if the result is invalid
 */
static bool substitute(output *out, const char *s, const char *e,
		const resolution *r, const css_variables *vars, int depth)
{
	const char *env;
	lwc_string *name, *value;
	attribute_result found;
	reference ref;
	token t;
	bool ok;

	if (depth > MAX_DEPTH)
		return false;
	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (is_reference(&t) == false) {
			if (put_token(out, &t) == false)
				return false;
			continue;
		}
		if (read_reference(&t, e, &ref) == false)
			return false;
		if (is_counting(&t)) {
			if (put_count(out, &t) == false)
				return false;
			t.e = ref.after;
			continue;
		}
		if (is_function(&t, "attr")) {
			found = replace_attribute(out, &ref, r, vars, depth);
			if (found == ATTRIBUTE_INVALID || (found ==
					ATTRIBUTE_MISSING && (ref.fallback ==
					NULL || substitute(out, ref.fallback,
					ref.end, r, vars, depth + 1) ==
					false)))
				return false;
			t.e = ref.after;
			continue;
		}
		name = get_name(&t, &ref, r, vars, depth);
		value = NULL;
		env = NULL;
		if (name != NULL && is_function(&t, "env"))
			env = environment(name);
		else if (name != NULL)
			value = lookup(r, vars, name);
		if (name != NULL)
			lwc_string_unref(name);
		if (env != NULL)
			ok = put_text(out, env, env + strlen(env));
		else if (value != NULL)
			ok = put_text(out, lwc_string_data(value),
					lwc_string_data(value) +
					lwc_string_length(value));
		else
			ok = ref.fallback != NULL && substitute(out,
					ref.fallback, ref.end, r, vars,
					depth + 1);
		if (ok == false)
			return false;
		t.e = ref.after;
	}
	return true;
}

/** Exported function documented in variables.h */
css_variables *css__variables_ref(css_variables *vars)
{
	if (vars != NULL)
		vars->refs++;
	return vars;
}

/**
 * Write the container units of a text as pixels.
 *
 * \param out    The text, which is replaced
 * \param units  What the units stand for
 * \return false if there is no memory
 */
static bool use_container_units(output *out, css_container_units *units)
{
	output px = { NULL, 0, 0, T_SPACE, 0 };
	const char *s = out->data, *e = s + out->len, *unit;
	char text[48];
	double size;
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e)
		if (container_unit(&t) != NULL)
			break;
	if (t.kind == T_END)
		return true;
	if (units->known == false)
		css__container_sizes(units);
	for (s = out->data; (t = next_token(s, e)).kind != T_END; s = t.e) {
		unit = container_unit(&t);
		if (unit == NULL) {
			if (put_token(&px, &t) == false)
				goto failed;
			continue;
		}
		if (strcmp(unit, "cqw") == 0 || strcmp(unit, "cqi") == 0)
			size = units->width;
		else if (strcmp(unit, "cqh") == 0 || strcmp(unit, "cqb") == 0)
			size = units->height;
		else if (strcmp(unit, "cqmin") == 0)
			size = min(units->width, units->height);
		else
			size = max(units->width, units->height);
		snprintf(text, sizeof(text), "%.4fpx", strtod(t.s, NULL) *
				size / 100 / (1 << CSS_RADIX_POINT));
		if (put_text(&px, text, text + strlen(text)) == false)
			goto failed;
	}
	free(out->data);
	*out = px;
	return true;
failed:
	free(px.data);
	return false;
}

/** Get the colour that currentcolor stands for in a property. */
static css_color current_colour(css_select_state *state, bool of_parent)
{
	const prop_state *prop;
	css_color color = 0xff000000;

	if (state == NULL)
		return color;
	state->node_data->flags |= CSS_NODE_FLAGS_TAINT_ATTRIBUTE;
	prop = &state->props[CSS_PROP_COLOR][state->current_pseudo];
	if (of_parent == false && prop->set && prop->explicit_default ==
			FLAG_VALUE__NONE && state->computed != NULL &&
			get_color(state->computed, &color) == CSS_COLOR_COLOR)
		return color;
	if (state->current_pseudo != CSS_PSEUDO_ELEMENT_NONE &&
			state->results->styles[CSS_PSEUDO_ELEMENT_NONE] !=
			NULL && get_color(state->results->styles[
			CSS_PSEUDO_ELEMENT_NONE], &color) == CSS_COLOR_COLOR)
		return color;
	if (state->parent_style != NULL)
		get_color(state->parent_style, &color);
	return color;
}

/**
 * Write the colour of the element where colour functions use it.
 *
 * \param out        The text, which is replaced
 * \param state      The element, or NULL to use black
 * \param of_parent  Whether to use the colour of the parent
 * \return false if there is no memory
 */
static bool use_current_colour(output *out, css_select_state *state,
		bool of_parent)
{
	output text = { NULL, 0, 0, T_SPACE, 0 };
	const char *s = out->data, *e = s + out->len;
	char name[48];
	int depth = 0;
	css_color c;
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e)
		if (follow_colour(&t, &depth), depth > 0 && is_current(&t))
			break;
	if (t.kind == T_END)
		return true;
	c = current_colour(state, of_parent);
	snprintf(name, sizeof(name), "rgb(%u %u %u / %.4f)", c >> 16 & 255,
			c >> 8 & 255, c & 255, (c >> 24) / 255.0);
	depth = 0;
	for (s = out->data; (t = next_token(s, e)).kind != T_END; s = t.e) {
		follow_colour(&t, &depth);
		if (depth > 0 && is_current(&t) ? put_text(&text, name, name +
				strlen(name)) == false : put_token(&text, &t)
				== false) {
			free(text.data);
			return false;
		}
	}
	free(out->data);
	*out = text;
	return true;
}

/** Release a set of variables and free it if nothing uses it */
void css__variables_unref(css_variables *vars)
{
	css_variables **p;

	if (vars == NULL || --vars->refs > 0)
		return;
	for (p = &sets[vars->hash % SET_BINS]; *p != vars; p = &(*p)->next)
		;
	*p = vars->next;
	for (uint32_t i = 0; i < vars->count; i++) {
		lwc_string_unref(vars->item[i].name);
		lwc_string_unref(vars->item[i].value);
	}
	free(vars);
}

/** Get the value of a custom property, or NULL if it has none */
lwc_string *css__variables_find(const css_variables *vars, lwc_string *name)
{
	return lookup(NULL, vars, name);
}

/**
 * Share a set of variables with the equal sets that exist.
 *
 * \param vars  The set, which is freed if there is an equal one
 * \return The set to use, with a reference for the caller
 */
static css_variables *share(css_variables *vars)
{
	css_variables *other;
	uint32_t hash = vars->count;

	for (uint32_t i = 0; i < vars->count; i++) {
		hash = hash * 31 + (uint32_t) ((uintptr_t)
				vars->item[i].name >> 3);
		hash = hash * 31 + (uint32_t) ((uintptr_t)
				vars->item[i].value >> 3);
	}
	for (other = sets[hash % SET_BINS]; other != NULL;
			other = other->next) {
		if (other->hash == hash && other->count == vars->count &&
				memcmp(other->item, vars->item, vars->count *
				sizeof(vars->item[0])) == 0) {
			free(vars);
			return css__variables_ref(other);
		}
	}
	for (uint32_t i = 0; i < vars->count; i++) {
		lwc_string_ref(vars->item[i].name);
		lwc_string_ref(vars->item[i].value);
	}
	vars->hash = hash;
	vars->refs = 1;
	vars->next = sets[hash % SET_BINS];
	sets[hash % SET_BINS] = vars;
	return vars;
}

/** Test if a value is a given word */
static bool is_word(lwc_string *value, const char *word)
{
	return value != NULL && lwc_string_length(value) == strlen(word) &&
			strncasecmp(lwc_string_data(value), word,
			strlen(word)) == 0;
}

/**
 * Apply the keywords that all properties have.
 *
 * \param r      The resolution
 * \param i      The variable
 * \param value  Its value, whose reference is taken over
 */
static void set_value(resolution *r, uint32_t i, lwc_string *value)
{
	lwc_string *name = r->declared[i].name, *old = value;
	const css_registered *type = registered(name);
	bool inherit = is_word(value, "inherit");

	if (inherit || is_word(value, "initial") || is_word(value, "unset") ||
			is_word(value, "revert") ||
			is_word(value, "revert-layer")) {
		inherit |= is_word(value, "initial") == false &&
				is_local(name) == false;
		value = NULL;
	} else if (type != NULL && type->syntax != NULL) {
		value = value == NULL ? NULL : typed_value(type, value);
		inherit = value == NULL && type->inherits;
	}
	if (inherit) {
		value = lookup_set(NULL, r->parent, name);
		if (value != NULL)
			lwc_string_ref(value);
	}
	if (old != value && old != NULL)
		lwc_string_unref(old);
	r->value[i] = value;
}

/** Compute the value of a variable whose references have their values */
static void compute(resolution *r, uint32_t i)
{
	lwc_string *text = r->declared[i].value, *value = NULL;
	const char *s = lwc_string_data(text), *e = s + lwc_string_length(text);
	output out = { NULL, 0, 0, T_SPACE, 0 };

	if (memchr(s, '(', e - s) == NULL) {
		set_value(r, i, lwc_string_ref(text));
		return;
	}
	if (substitute(&out, s, e, r, NULL, 0)) {
		s = out.data;
		e = s + out.len;
		if (out.len > 0)
			trim(&s, &e, false);
		if (lwc_intern_string(out.len > 0 ? s : "", e - s, &value) !=
				lwc_error_ok)
			value = NULL;
	}
	free(out.data);
	set_value(r, i, value);
}

static void visit(resolution *r, uint32_t i);
static bool visit_text(resolution *r, uint32_t i, const char *s, const char *e,
		int depth);

/** Visit the variables that attr() needs, see visit_text() */
static bool visit_attribute(resolution *r, uint32_t i, const token *t,
		const reference *ref, int depth)
{
	attribute a;
	lwc_string *name, *value = NULL;
	bool self = false;
	const char *s;

	if (is_counting(t) || read_attribute(ref->name, ref->name_end, &a) ==
			false)
		return false;
	name = intern_name(a.name, a.name_end);
	if (a.syntax && name != NULL && typing != NULL &&
			typing->node != NULL) {
		typing->unsteady = true;
		typing->handler->node_attribute(typing->pw, typing->node,
				name, &value);
	}
	if (value != NULL) {
		s = lwc_string_data(value);
		self = visit_text(r, i, s, s + lwc_string_length(value),
				depth + 1);
		lwc_string_unref(value);
	}
	if (name != NULL)
		lwc_string_unref(name);
	if (ref->fallback != NULL && visit_text(r, i, ref->fallback, ref->end,
			depth + 1))
		self = true;
	return self;
}

/**
 * Visit the variables that a text needs. A fallback only counts if it is used.
 *
 * \param r      The resolution
 * \param i      Variable that needs the text
 * \param s      Start of the text
 * \param e      End of the text
 * \param depth  Depth of nested references
 * \return Whether the variable needs itself directly
 */
static bool visit_text(resolution *r, uint32_t i, const char *s, const char *e,
		int depth)
{
	bool self = false, known;
	reference ref;
	lwc_string *name;
	uint32_t k;
	token t;

	if (depth > MAX_DEPTH)
		return false;
	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (is_reference(&t) == false)
			continue;
		if (read_reference(&t, e, &ref) == false)
			return self;
		if (is_function(&t, "attr") || is_counting(&t)) {
			if (visit_attribute(r, i, &t, &ref, depth))
				self = true;
			t.e = ref.after;
			continue;
		}
		if (visit_text(r, i, ref.name, ref.name_end, depth + 1))
			self = true;
		name = get_name(&t, &ref, r, NULL, depth);
		known = false;
		k = r->count;
		if (name != NULL && is_function(&t, "env"))
			known = environment(name) != NULL;
		else if (name != NULL)
			k = find(r->declared, r->count, name);
		if (k < r->count) {
			if (k == i)
				self = true;
			if (r->index[k] == 0) {
				visit(r, k);
				if (r->low[k] < r->low[i])
					r->low[i] = r->low[k];
			} else if (r->stacked[k] && r->index[k] < r->low[i]) {
				r->low[i] = r->index[k];
			}
			known = r->stacked[k] || r->value[k] != NULL;
		} else if (name != NULL && known == false) {
			known = lookup(NULL, r->parent, name) != NULL;
		}
		if (name != NULL)
			lwc_string_unref(name);
		if (known == false && ref.fallback != NULL && visit_text(r, i,
				ref.fallback, ref.end, depth + 1))
			self = true;
		t.e = ref.after;
	}
	return self;
}

/**
 * Resolve a variable after the ones it refers to.
 *
 * This is Tarjan's search for strongly connected components. The variables
 * of a cycle are invalid, the ones that only refer to a cycle are not.
 */
static void visit(resolution *r, uint32_t i)
{
	lwc_string *text = r->declared[i].value;
	const char *s = lwc_string_data(text), *e = s + lwc_string_length(text);
	bool self;
	uint32_t k;

	r->index[i] = r->low[i] = ++r->visited;
	r->stack[r->depth++] = i;
	r->stacked[i] = true;
	self = visit_text(r, i, s, e, 0);
	if (r->low[i] != r->index[i])
		return;
	if (r->stack[r->depth - 1] == i && self == false) {
		r->depth--;
		r->stacked[i] = false;
		compute(r, i);
		return;
	}
	do {
		k = r->stack[--r->depth];
		r->stacked[k] = false;
	} while (k != i);
}

/** Tell if a value gives the same result for every child of a parent. */
static bool is_steady(lwc_string *value)
{
	static const char *const names[] = { "var", "calc", "rgb", "rgba",
			"hsl", "hsla", "url", "min", "max", "clamp",
			"cubic-bezier", "translate", "scale", "rotate",
			"linear-gradient", "radial-gradient" };
	const char *start = lwc_string_data(value), *p = start, *s;
	const char *e = start + lwc_string_length(value);
	size_t i;

	while (p < e && (p = memchr(p, '(', e - p)) != NULL) {
		for (s = p; s > start && (s[-1] == '-' || s[-1] == '_' ||
				isalnum((unsigned char) s[-1])); s--)
			;
		for (i = 0; i < N_ELEMENTS(names); i++)
			if (strlen(names[i]) == (size_t) (p - s) &&
					memcmp(names[i], s, p - s) == 0)
				break;
		if (i == N_ELEMENTS(names))
			return false;
		p++;
	}
	return true;
}

/** Drop what an answer refers to. */
static void drop_answer(answer *a)
{
	uint32_t i;

	for (i = 0; i < a->count; i++) {
		lwc_string_unref(a->declared[i].name);
		lwc_string_unref(a->declared[i].value);
	}
	a->count = 0;
	css__variables_unref(a->parent);
	css__variables_unref(a->result);
	a->parent = a->result = NULL;
}

/** Find the place for the variables of an element among recent answers. */
static answer *find_answer(const css_variables *parent,
		const css_variable *declared, uint32_t count)
{
	uint32_t i, hash = (uintptr_t) parent >> 4;

	for (i = 0; i < count; i++)
		hash = (hash * 31 + ((uintptr_t) declared[i].name >> 3)) * 31 +
				((uintptr_t) declared[i].value >> 3);
	return &answers[(hash ^ hash >> 11) % ANSWERS];
}

/** Remember the variables of an element, if others can have the same. */
static void keep_answer(answer *a, css_variables *parent,
		const css_variable *declared, uint32_t count,
		css_variables *result)
{
	uint32_t i;

	for (i = 0; i < count; i++)
		if (is_steady(declared[i].value) == false)
			return;
	drop_answer(a);
	for (i = 0; i < count; i++) {
		a->declared[i].name = lwc_string_ref(declared[i].name);
		a->declared[i].value = lwc_string_ref(declared[i].value);
	}
	a->count = count;
	a->parent = parent != NULL ? css__variables_ref(parent) : NULL;
	a->result = css__variables_ref(result);
}

/** Drop what a substituted value refers to. */
static void drop_text(replaced *t)
{
	if (t->value == NULL)
		return;
	lwc_string_unref(t->value);
	lwc_string_unref(t->text);
	css__variables_unref(t->vars);
	t->value = NULL;
}

/* exported function documented in select/variables.h */
void css__variables_forget(void)
{
	uint32_t i;

	for (i = 0; i < TEXTS; i++)
		drop_text(&texts[i]);
	for (i = 0; i < ANSWERS; i++)
		drop_answer(&answers[i]);
}

/**
 * Make the variables of an element.
 *
 * \param parent      Variables of the parent, or NULL
 * \param declared    Declared variables, sorted by the address of the name.
 *                    The values may have references.
 * \param n_declared  Number of declared variables
 * \param result      Updated to the variables, with a reference
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css__variables_create(css_variables *parent,
		const css_variable *declared, uint32_t n_declared,
		css_variables **result)
{
	resolution r = { parent, declared, n_declared, NULL, NULL, NULL, NULL,
			NULL, 0, 0 };
	uint32_t n_parent = parent != NULL ? parent->count : 0;
	uint32_t i, p = 0, n = 0;
	css_variables *vars;
	bool same = parent != NULL && parent->local == 0;
	answer *a = NULL;

	if (registry == NULL && n_declared > 0 && n_declared <=
			ANSWER_VARIABLES) {
		a = find_answer(parent, declared, n_declared);
		if (a->count == n_declared && a->parent == parent &&
				memcmp(a->declared, declared, n_declared *
				sizeof(*declared)) == 0) {
			*result = css__variables_ref(a->result);
			return CSS_OK;
		}
	}

	r.value = calloc(n_declared + 1, sizeof(*r.value));
	r.index = calloc(n_declared + 1, 3 * sizeof(*r.index) + sizeof(bool));
	vars = malloc(sizeof(*vars) + (n_parent + n_declared) *
			sizeof(vars->item[0]));
	if (r.value == NULL || r.index == NULL || vars == NULL) {
		free(r.value);
		free(r.index);
		free(vars);
		return CSS_NOMEM;
	}
	r.low = r.index + n_declared;
	r.stack = r.low + n_declared;
	r.stacked = (bool *) (r.stack + n_declared);

	for (i = 0; i < n_declared; i++) {
		if (r.index[i] == 0)
			visit(&r, i);
		if (same && lookup_set(NULL, parent, declared[i].name) !=
				r.value[i])
			same = false;
	}

	if (same) {
		free(vars);
		*result = css__variables_ref(parent);
	} else {
		vars->local = 0;
		for (i = 0; i < n_declared || p < n_parent; ) {
			if (p < n_parent && parent->local > 0 &&
					is_local(
					parent->item[p].name)) {
				p++;
				continue;
			}
			if (i == n_declared || (p < n_parent &&
					(uintptr_t) parent->item[p].name <
					(uintptr_t) declared[i].name)) {
				vars->item[n++] = parent->item[p++];
				continue;
			}
			if (p < n_parent && parent->item[p].name ==
					declared[i].name)
				p++;
			if (r.value[i] != NULL) {
				vars->item[n].name = declared[i].name;
				vars->item[n++].value = r.value[i];
				if (is_local(declared[i].name))
					vars->local++;
			}
			i++;
		}
		vars->count = n;
		*result = share(vars);
	}
	if (a != NULL)
		keep_answer(a, parent, declared, n_declared, *result);
	for (i = 0; i < n_declared; i++) {
		if (r.value[i] != NULL)
			lwc_string_unref(r.value[i]);
	}
	free(r.value);
	free(r.index);
	return CSS_OK;
}

/**
 * Replace the references of a value.
 *
 * \param text  The value
 * \param vars  Variables of the element, or NULL
 * \return The new value with a reference, or NULL if it is not valid
 */
lwc_string *css__variables_substitute(lwc_string *text,
		const css_variables *vars)
{
	const char *s = lwc_string_data(text);
	output out = { NULL, 0, 0, T_SPACE, 0 };
	lwc_string *value = NULL;

	if (substitute(&out, s, s + lwc_string_length(text), NULL, vars, 0) &&
			out.len > 0 && lwc_intern_string(out.data, out.len,
			&value) != lwc_error_ok)
		value = NULL;
	free(out.data);
	return value;
}

/**
 * Find the value in the source text of a declaration.
 *
 * \param raw        Source text that has the declaration
 * \param raw_len    Length of the text
 * \param value      Updated to the value, without space around it
 * \param value_len  Updated to the length of the value
 * \param important  Updated to whether the declaration is important
 * \return false if there is no valid value
 */
bool css__value_from_declaration(const char *raw, size_t raw_len,
		const char **value, size_t *value_len, bool *important)
{
	const char *s = raw, *e = raw + raw_len, *mark = NULL;
	char want[MAX_BRACKETS];
	uint32_t depth = 0;
	token t;

	*important = false;
	while ((t = next_token(s, e)).kind != T_END &&
			(t.kind != T_CHAR || *t.s != ':'))
		s = t.e;
	if (t.kind == T_END)
		return false;
	*value = s = t.e;
	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (t.kind == T_OPEN || t.kind == T_FUNCTION) {
			if (depth == MAX_BRACKETS)
				return false;
			want[depth++] = closing(&t);
		} else if (t.kind == T_CLOSE) {
			if (depth == 0 && *t.s == '}')
				break;
			if (depth > 0 && *t.s == want[depth - 1])
				depth--;
		} else if (depth == 0 && t.kind == T_CHAR) {
			if (*t.s == ';')
				break;
			if (*t.s == '!') {
				if (mark != NULL)
					return false;
				mark = s;
			}
		}
	}
	e = s;
	if (mark != NULL) {
		s = mark + 1;
		trim(&s, &e, true);
		if (e - s != 9 || strncasecmp(s, "important", 9) != 0)
			return false;
		*important = true;
		e = mark;
	}
	trim(value, &e, false);
	*value_len = e - *value;
	return true;
}

/** Find out if a value has references and if they are valid */
css_value_kind css__value_check(const char *value, size_t len)
{
	const char *s = value, *e = value + len;
	css_value_kind kind = CSS_VALUE_PLAIN;
	char want[MAX_BRACKETS];
	uint32_t depth = 0;
	int colour = 0;
	reference ref;
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (t.kind == T_BAD)
			return CSS_VALUE_INVALID;
		if (t.kind == T_OPEN || t.kind == T_FUNCTION) {
			if (depth == MAX_BRACKETS)
				return CSS_VALUE_INVALID;
			want[depth++] = closing(&t);
		} else if (t.kind == T_CLOSE) {
			if (depth == 0 || want[--depth] != *t.s)
				return CSS_VALUE_INVALID;
		} else if (depth == 0 && t.kind == T_CHAR &&
				(*t.s == ';' || *t.s == '!')) {
			return CSS_VALUE_INVALID;
		}
		follow_colour(&t, &colour);
		if ((container_unit(&t) != NULL || (colour > 0 &&
				is_current(&t))) && kind == CSS_VALUE_PLAIN)
			kind = CSS_VALUE_CONTAINER_UNITS;
		if (is_reference(&t)) {
			if (read_reference(&t, e, &ref) == false)
				return CSS_VALUE_INVALID;
			kind = CSS_VALUE_REFERENCES;
		}
	}
	return kind;
}

/** Test if a value has an identifier */
bool css__value_has_word(const char *value, size_t len, const char *word)
{
	const char *s = value, *e = value + len;
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (t.kind == T_IDENT && (size_t) (t.e - t.s) ==
				strlen(word) && strncasecmp(t.s, word,
				strlen(word)) == 0)
			return true;
	}
	return false;
}

/**
 * Parse a text as a small sheet with the settings of another one.
 *
 * \param sheet      Sheet to take the settings from
 * \param is_inline  Whether the text is a list of declarations
 * \param text       The text
 * \param len        Length of the text
 * \return The sheet, or NULL
 */
static css_stylesheet *parse_text(const css_stylesheet *sheet, bool is_inline,
		const char *text, size_t len)
{
	css_stylesheet_params params;
	css_stylesheet *result = NULL;
	css_error error;

	memset(&params, 0, sizeof(params));
	params.params_version = CSS_STYLESHEET_PARAMS_VERSION_1;
	params.level = sheet->level;
	params.charset = "UTF-8";
	params.url = sheet->url;
	params.allow_quirks = sheet->quirks_allowed;
	params.inline_style = is_inline;
	params.resolve = sheet->resolve;
	params.resolve_pw = sheet->resolve_pw;
	params.color = sheet->color;
	params.color_pw = sheet->color_pw;
	params.font = sheet->font;
	params.font_pw = sheet->font_pw;
	if (css_stylesheet_create(&params, &result) != CSS_OK)
		return NULL;
	error = css_stylesheet_append_data(result, (const uint8_t *) text, len);
	if (error == CSS_OK || error == CSS_NEEDDATA)
		error = css_stylesheet_data_done(result);
	if (error != CSS_OK) {
		css_stylesheet_destroy(result);
		return NULL;
	}
	return result;
}

/** Get the declarations of a sheet for an inline style, or NULL */
static const css_style *inline_declarations(const css_stylesheet *sheet)
{
	return sheet != NULL && sheet->rule_list != NULL &&
			sheet->rule_list->type == CSS_RULE_SELECTOR ?
			((css_rule_selector *) sheet->rule_list)->style : NULL;
}

/** Parse one declaration. Returns NULL if there is no memory. */
static css_stylesheet *parse_declaration(const css_stylesheet *sheet,
		lwc_string *property, const char *value, size_t len)
{
	const char *s = value, *e = value + len;
	output out = { NULL, 0, 0, T_SPACE, 0 };
	css_stylesheet *result = NULL;
	char want[MAX_BRACKETS];
	uint32_t depth = 0;
	bool ok = true;
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if ((t.kind == T_OPEN || t.kind == T_FUNCTION) &&
				depth < MAX_BRACKETS)
			want[depth++] = closing(&t);
		else if (t.kind == T_CLOSE && depth > 0)
			depth--;
		if (*t.s == '{' || t.kind == T_BAD)
			ok = false;
	}
	ok = put(&out, lwc_string_data(property),
			lwc_string_length(property)) && put(&out, ":", 1) &&
			(ok == false || put(&out, value, len));
	while (ok && depth > 0)
		ok = put(&out, &want[--depth], 1);
	if (ok)
		result = parse_text(sheet, true, out.data, out.len);
	free(out.data);
	return result;
}

/** Free the resolved declarations of a sheet */
void css__declaration_cache_destroy(css_stylesheet *sheet)
{
	resolved *r, *next;

	if (sheet->resolved == NULL)
		return;
	for (int i = 0; i < RESOLVED_BINS; i++) {
		for (r = sheet->resolved->bin[i]; r != NULL; r = next) {
			next = r->next;
			lwc_string_unref(r->property);
			lwc_string_unref(r->text);
			css_stylesheet_destroy(r->sheet);
			free(r);
		}
	}
	free(sheet->resolved);
	sheet->resolved = NULL;
}

/**
 * Get the declarations for a value with references.
 *
 * \param sheet     Sheet of the declaration
 * \param property  Name of the property
 * \param value     Value with references
 * \param vars      Variables of the element, or NULL
 * \param units     What the container units stand for
 * \param style     Updated to the declarations, or NULL if the value is
 *                  invalid. They are valid until the next call.
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css__declaration_resolve(css_stylesheet *sheet,
		lwc_string *property, lwc_string *value,
		const css_variables *vars, css_container_units *units,
		const css_style **style)
{
	const char *s = lwc_string_data(value);
	const char *e = s + lwc_string_length(value);
	output out = { NULL, 0, 0, T_SPACE, 0 };
	lwc_string *text = NULL;
	replaced *known = &texts[(((uintptr_t) value >> 4) ^
			((uintptr_t) vars >> 5)) % TEXTS];
	const char *plain;
	resolved *r;
	uint32_t bin;

	*style = NULL;
	reader = sheet;
	if (registry == NULL && known->value == value && known->vars == vars) {
		text = lwc_string_ref(known->text);
		goto found;
	}
	if (substitute(&out, s, e, NULL, vars, 0) == false || out.len == 0) {
		free(out.data);
		return CSS_OK;
	}
	plain = out.data;
	if (use_container_units(&out, units) == false ||
			use_current_colour(&out, units->state,
			is_text(lwc_string_data(property),
			lwc_string_data(property) +
			lwc_string_length(property), "color")) == false) {
		free(out.data);
		return CSS_OK;
	}
	if (lwc_intern_string(out.data, out.len, &text) != lwc_error_ok) {
		free(out.data);
		return CSS_NOMEM;
	}
	if (registry == NULL && out.data == plain && is_steady(value)) {
		drop_text(known);
		known->value = lwc_string_ref(value);
		known->vars = vars == NULL ? NULL :
				css__variables_ref((css_variables *) vars);
		known->text = lwc_string_ref(text);
	}
	free(out.data);
found:
	if (sheet->resolved != NULL && sheet->resolved->count >= RESOLVED_MAX)
		css__declaration_cache_destroy(sheet);
	if (sheet->resolved == NULL)
		sheet->resolved = calloc(1, sizeof(*sheet->resolved));
	if (sheet->resolved == NULL) {
		lwc_string_unref(text);
		return CSS_NOMEM;
	}
	bin = (((uintptr_t) text >> 4) ^ ((uintptr_t) property >> 5)) %
			RESOLVED_BINS;
	for (r = sheet->resolved->bin[bin]; r != NULL; r = r->next) {
		if (r->text == text && r->property == property) {
			lwc_string_unref(text);
			*style = inline_declarations(r->sheet);
			return CSS_OK;
		}
	}
	r = malloc(sizeof(*r));
	if (r != NULL)
		r->sheet = parse_declaration(sheet, property,
				lwc_string_data(text), lwc_string_length(text));
	if (r == NULL || r->sheet == NULL) {
		free(r);
		lwc_string_unref(text);
		return CSS_NOMEM;
	}
	r->property = lwc_string_ref(property);
	r->text = text;
	r->next = sheet->resolved->bin[bin];
	sheet->resolved->bin[bin] = r;
	sheet->resolved->count++;
	*style = inline_declarations(r->sheet);
	return CSS_OK;
}

/** Exported function documented in variables.h */
bool css__has_container_unit(const char *value, size_t len)
{
	token t = next_token(value, value + len);

	return container_unit(&t) != NULL;
}

/** Exported function documented in variables.h */
bool css__container_value_check(css_stylesheet *sheet, lwc_string *property,
		const char *value, size_t len)
{
	css_container_units units = { .known = true, .width = 100 <<
			CSS_RADIX_POINT, .height = 100 << CSS_RADIX_POINT };
	output out = { NULL, 0, 0, T_SPACE, 0 };
	css_stylesheet *parsed = NULL;
	bool ok;

	if (put(&out, value, len) && use_container_units(&out, &units) &&
			use_current_colour(&out, NULL, false))
		parsed = parse_declaration(sheet, property, out.data, out.len);
	free(out.data);
	ok = inline_declarations(parsed) != NULL;
	if (parsed != NULL)
		css_stylesheet_destroy(parsed);
	return ok;
}

/** Skip white space and comments */
static const char *skip_blank(const char *s, const char *e)
{
	token t;

	while ((t = next_token(s, e)).kind == T_SPACE || t.kind == T_COMMENT)
		s = t.e;
	return s;
}

/** Test if a token is a given word */
static bool is_ident(const token *t, const char *word)
{
	return t->kind == T_IDENT && (size_t) (t->e - t->s) == strlen(word) &&
			strncasecmp(t->s, word, strlen(word)) == 0;
}

/** Test if a declaration is supported */
static bool supports_declaration(const css_stylesheet *sheet, const char *s,
		const char *e)
{
	const char *value, *colon;
	css_stylesheet *parsed;
	lwc_string *name;
	css_value_kind kind;
	size_t len;
	bool important, ok;
	token t, p;

	s = skip_blank(s, e);
	t = next_token(s, e);
	colon = skip_blank(t.e, e);
	if (t.kind != T_IDENT || colon == e || *colon != ':')
		return false;
	value = colon + 1;
	for (; (p = next_token(value, e)).kind != T_END; value = p.e) {
		if (p.kind == T_CHAR && *p.s == ';')
			return false;
		if (p.kind == T_OPEN || p.kind == T_FUNCTION)
			skip_content(&p, e, NULL, &p.e);
	}
	if (css__value_from_declaration(colon, e - colon, &value, &len,
			&important) == false)
		return false;
	kind = css__value_check(value, len);
	if (kind == CSS_VALUE_INVALID)
		return false;
	if (t.e - t.s > 1 && t.s[0] == '-' && t.s[1] == '-')
		return t.e - t.s > 2;
	name = intern_name(t.s, t.e);
	if (name == NULL)
		return false;
	parsed = parse_declaration(sheet, name, value, len);
	lwc_string_unref(name);
	ok = inline_declarations(parsed) != NULL;
	if (parsed != NULL)
		css_stylesheet_destroy(parsed);
	return ok;
}

/** Test if a selector is supported */
static bool supports_selector(const css_stylesheet *sheet, const char *s,
		const char *e)
{
	output out = { NULL, 0, 0, T_SPACE, 0 };
	css_stylesheet *parsed = NULL;
	bool ok;

	if (put(&out, s, e - s) && put(&out, "{}", 2))
		parsed = parse_text(sheet, false, out.data, out.len);
	free(out.data);
	ok = parsed != NULL && parsed->forgave == false &&
			parsed->rule_list != NULL &&
			parsed->rule_list->type == CSS_RULE_SELECTOR;
	if (parsed != NULL)
		css_stylesheet_destroy(parsed);
	return ok;
}

/** Test if an at-rule is supported: a name, or a name and what follows it */
static bool supports_at_rule(const css_stylesheet *sheet, const char *s,
		const char *e)
{
	static const char *const names[] = { "charset", "container",
			"font-face", "font-feature-values", "import", "keyframes", "layer", "media",
			"namespace", "page", "supports", "starting-style",
			"-webkit-keyframes" };
	output out = { NULL, 0, 0, T_SPACE, 0 };
	css_stylesheet *parsed = NULL;
	const char *end;
	bool ok = false;
	size_t i;

	trim(&s, &e, true);
	if (s == e || *s != '@')
		return false;
	for (end = s + 1; end < e && (*end == '-' ||
			isalpha((unsigned char) *end)); end++)
		;
	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
		if ((size_t) (end - s - 1) == strlen(names[i]) &&
				strncasecmp(s + 1, names[i], end - s - 1) == 0)
			break;
	if (i == sizeof(names) / sizeof(names[0]))
		return false;
	if (end == e)
		return strcmp(names[i], "charset") != 0;
	if (put(&out, s, e - s) && put(&out, "{}", 2))
		parsed = parse_text(sheet, false, out.data, out.len);
	free(out.data);
	if (parsed != NULL) {
		ok = parsed->rule_list != NULL;
		css_stylesheet_destroy(parsed);
	}
	return ok;
}

static int supports(const css_stylesheet *sheet, const char *s, const char *e,
		int depth);

/**
 * Evaluate one operand of a condition.
 *
 * \param sheet  Sheet with the settings for parsing
 * \param s      Start of the operand, updated to its end
 * \param e      End of the condition
 * \param depth  Depth of brackets
 * \return 1 if it is true, 0 if it is false, -1 if it is not valid
 */
static int supports_operand(const css_stylesheet *sheet, const char **s,
		const char *e, int depth)
{
	const char *end;
	token t;
	int result;

	*s = skip_blank(*s, e);
	t = next_token(*s, e);
	if (t.kind != T_FUNCTION && (t.kind != T_OPEN || *t.s != '('))
		return -1;
	end = skip_content(&t, e, NULL, s);
	if (is_function(&t, "selector"))
		return supports_selector(sheet, t.e, end);
	if (is_function(&t, "at-rule"))
		return supports_at_rule(sheet, t.e, end);
	if (t.kind == T_FUNCTION)
		return 0;
	result = supports(sheet, t.e, end, depth + 1);
	return result >= 0 ? result : supports_declaration(sheet, t.e, end);
}

/**
 * Evaluate a condition of \@supports.
 *
 * \return 1 if it is true, 0 if it is false, -1 if it is not valid
 */
static int supports(const css_stylesheet *sheet, const char *s, const char *e,
		int depth)
{
	const char *word = NULL;
	int result, other;
	token t;

	if (depth > MAX_DEPTH)
		return -1;
	s = skip_blank(s, e);
	t = next_token(s, e);
	if (is_ident(&t, "not")) {
		s = t.e;
		result = supports_operand(sheet, &s, e, depth);
		return result < 0 || skip_blank(s, e) != e ? -1 : 1 - result;
	}
	result = supports_operand(sheet, &s, e, depth);
	while (result >= 0 && (s = skip_blank(s, e)) != e) {
		t = next_token(s, e);
		if (word == NULL)
			word = is_ident(&t, "and") ? "and" : "or";
		if (is_ident(&t, word) == false)
			return -1;
		s = t.e;
		other = supports_operand(sheet, &s, e, depth);
		if (other < 0)
			return -1;
		result = *word == 'a' ? result && other : result || other;
	}
	return result;
}

/**
 * Evaluate the condition of an \@supports rule.
 *
 * \param sheet  Sheet with the settings for parsing
 * \param text   Source text that has the rule up to its block. The
 *               condition may also stand alone.
 * \param len    Length of the text
 * \return Whether the condition is true
 */
bool css__supports_condition(css_stylesheet *sheet, const char *text,
		size_t len)
{
	const char *s = text, *e = text + len;
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e) {
		if (t.kind == T_AT) {
			text = t.e;
			break;
		}
		if (t.kind == T_OPEN || t.kind == T_FUNCTION)
			break;
	}
	return supports(sheet, text, e, 0) == 1;
}

/* Exported function documented in stylesheet.h */
bool css_stylesheet_supports(css_stylesheet *sheet, const char *condition,
		size_t len)
{
	return supports(sheet, condition, condition + len, 0) == 1;
}

/* Exported function documented in stylesheet.h */
bool css_stylesheet_valid_value(const char *value, size_t len)
{
	return css__value_check(value, len) != CSS_VALUE_INVALID;
}

/* Exported function documented in stylesheet.h */
bool css_stylesheet_length(css_stylesheet *sheet, const char *text, size_t len,
		const css_unit_ctx *ctx, css_fixed *px)
{
	css_stylesheet *parsed;
	const css_style *style;
	lwc_string *name;
	css_style read;
	css_fixed value = 0;
	uint32_t unit = UNIT_PCT;

	name = intern_name("width", "width" + 5);
	if (name == NULL)
		return false;
	parsed = parse_declaration(sheet, name, text, len);
	lwc_string_unref(name);
	style = inline_declarations(parsed);
	if (style != NULL && style->used == 3) {
		read = *style;
		if (isCalc(*read.bytecode)) {
			advance_bytecode(&read, sizeof(css_code_t));
			css__read_calc(&read, &value, &unit);
		} else if (getValue(*read.bytecode) == WIDTH_SET) {
			value = read.bytecode[1];
			unit = read.bytecode[2];
		}
	}
	if (parsed != NULL)
		css_stylesheet_destroy(parsed);
	if ((unit & UNIT_LENGTH) == 0)
		return false;
	*px = css_unit_len2css_px(NULL, ctx, value, css__to_css_unit(unit));
	return true;
}

/* Exported function documented in stylesheet.h */
bool css_media_is_valid(const char *text, size_t len)
{
	css_mq_query *query = NULL;
	lwc_string **strings;
	bool valid = false;

	if (css__propstrings_get(&strings) != CSS_OK)
		return false;
	if (css_parse_media_query(strings, (const uint8_t *) text, len,
			&query) == CSS_OK && query != NULL)
		valid = query->negate_type == 0 || query->cond != NULL ||
				query->type != CSS_MEDIA_ALL;
	if (query != NULL)
		css__mq_query_destroy(query);
	css__propstrings_unref();
	return valid;
}

/* Exported function documented in stylesheet.h */
bool css_media_matches(const char *text, size_t len, const css_unit_ctx *ctx,
		const css_media *media)
{
	static css_select_strings names;
	static bool ready;
	lwc_string **strings;
	css_mq_query *query = NULL;
	bool match = false;

	if (ready == false && css_select_strings_intern(&names) != CSS_OK)
		return false;
	ready = true;
	if (css__propstrings_get(&strings) != CSS_OK)
		return false;
	if (css_parse_media_query(strings, (const uint8_t *) text, len,
			&query) == CSS_OK)
		match = mq__list_match(query, ctx, media, &names);
	if (query != NULL)
		css__mq_query_destroy(query);
	css__propstrings_unref();
	return match;
}

/******************************************************************************
 * Custom properties with a type                                              *
 ******************************************************************************/

/** Unit of a type, and how much of the usual unit it is */
typedef struct typed_unit {
	const char *name;
	double size;
} typed_unit;

static const typed_unit angle_units[] = { { "deg", 1 }, { "grad", 0.9 },
		{ "rad", 57.29577951308232 }, { "turn", 360 }, { NULL, 0 } };
static const typed_unit time_units[] = { { "s", 1 }, { "ms", 0.001 },
		{ NULL, 0 } };
static const typed_unit resolution_units[] = { { "dppx", 1 }, { "x", 1 },
		{ "dpi", 1 / 96.0 }, { "dpcm", 2.54 / 96 }, { NULL, 0 } };
static const typed_unit length_units[] = { { "px", 1 }, { "in", 96 },
		{ "cm", 96 / 2.54 }, { "mm", 96 / 25.4 },
		{ "q", 96 / 101.6 }, { "pt", 96 / 72.0 }, { "pc", 16 },
		{ NULL, 0 } };

/** Find the type of a custom property, or NULL */
static const css_registered *registered(const lwc_string *name)
{
	uint32_t i;

	for (i = 0; registry != NULL && i < registry->count; i++)
		if (registry->item[i].name == name)
			return &registry->item[i];
	return NULL;
}

/** Tell if children do not get the value of a property */
static bool is_local(lwc_string *name)
{
	const css_registered *type = registered(name);

	return type != NULL ? type->inherits == false :
			css__svg_is_local(name);
}

/** Test if a piece of text is a given word, in any case */
static bool is_text(const char *s, const char *e, const char *word)
{
	return (size_t) (e - s) == strlen(word) &&
			strncasecmp(s, word, e - s) == 0;
}

/** Test if a word can not be a name of an author */
static bool is_reserved(const char *s, const char *e)
{
	static const char *const words[] = { "initial", "inherit", "unset",
			"revert", "revert-layer", "default" };
	size_t i;

	for (i = 0; i < N_ELEMENTS(words); i++)
		if (is_text(s, e, words[i]))
			return true;
	return false;
}

/** Add a number and its unit to the output */
static bool put_number(output *out, double number, const char *unit)
{
	char text[64];
	size_t len;

	snprintf(text, sizeof(text), "%.6f", number);
	len = strlen(text);
	while (text[len - 1] == '0')
		len--;
	if (text[len - 1] == '.')
		len--;
	if (len == 2 && memcmp(text, "-0", 2) == 0)
		return put(out, "0", 1) && put(out, unit, strlen(unit));
	return put(out, text, len) && put(out, unit, strlen(unit));
}

/** Test if a function is one of mathematics */
static bool is_math(const token *t)
{
	static const char *const names[] = { "calc", "min", "max", "clamp",
			"round", "mod", "rem", "abs", "sign", "sin", "cos",
			"tan", "asin", "acos", "atan", "atan2", "pow",
			"sqrt", "hypot", "log", "exp", "-webkit-calc" };
	size_t i;

	for (i = 0; i < N_ELEMENTS(names); i++)
		if (is_function(t, names[i]))
			return true;
	return false;
}

/** Test if a text has a percentage, or a number with a unit */
static bool has_kind(const char *s, const char *e, token_kind kind)
{
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e)
		if (t.kind == kind)
			return true;
	return false;
}

/** Get the size of the text of the element in CSS pixels */
static css_fixed text_size(css_select_state *state)
{
	const css_unit_ctx *ctx = state->unit_ctx;
	css_hint size = { .status = CSS_FONT_SIZE_DIMENSION };
	css_hint_length around = { ctx->font_size_default, CSS_UNIT_PX };
	const prop_state *prop = &state->props[CSS_PROP_FONT_SIZE]
			[state->current_pseudo];

	if (state->parent_style != NULL)
		get_font_size(state->parent_style, &around.value,
				&around.unit);
	size.data.length = around;
	if (prop->set && prop->explicit_default == FLAG_VALUE__NONE &&
			state->computed != NULL) {
		size.status = get_font_size(state->computed,
				&size.data.length.value,
				&size.data.length.unit);
		if (size.status == CSS_FONT_SIZE_INHERIT ||
				css_unit_compute_absolute_font_size(&around,
				ctx->root_style, ctx->font_size_default,
				&size) != CSS_OK)
			size.data.length = around;
	}
	return css_unit_len2css_px(NULL, ctx, size.data.length.value,
			size.data.length.unit);
}

/**
 * Compute a length that depends on the element or is an expression.
 *
 * \param sheet  Sheet with the settings for parsing
 * \param s      Start of the length
 * \param e      End of the length
 * \param out    Output to add the pixels or an expression to
 * \return false if it is not a length
 */
static bool put_length(css_stylesheet *sheet, const char *s, const char *e,
		output *out)
{
	css_select_state *state = typing;
	prop_state *prop = &state->props[CSS_PROP_MARGIN_LEFT]
			[state->current_pseudo];
	prop_state saved = *prop;
	css_computed_style *computed = state->computed, *scratch;
	css_stylesheet *parsed;
	uint16_t resolving = state->resolving;
	lwc_string *property;
	css_fixed length = 0;
	css_unit unit = CSS_UNIT_PX;
	css_container_units units = { .state = state, .pseudo =
			state->current_pseudo };
	uint32_t references = state->n_references;
	output plain = { NULL, 0, 0, T_SPACE, 0 };
	css_style style;
	char text[256];
	bool ok = false;

	if (put(&plain, s, e - s) == false ||
			use_container_units(&plain, &units) == false ||
			lwc_intern_string("margin-left", 11, &property) !=
			lwc_error_ok) {
		free(plain.data);
		return false;
	}
	parsed = parse_declaration(sheet, property, plain.data, plain.len);
	lwc_string_unref(property);
	free(plain.data);
	if (inline_declarations(parsed) == NULL ||
			css__computed_style_create(&scratch, state->calc) !=
			CSS_OK) {
		if (parsed != NULL)
			css_stylesheet_destroy(parsed);
		return false;
	}
	set_font_size(scratch, CSS_FONT_SIZE_DIMENSION, text_size(state),
			CSS_UNIT_PX);
	style = *inline_declarations(parsed);
	memset(prop, 0, sizeof(*prop));
	prop->set = 1;
	prop->reference = state->resolving = UINT16_MAX;
	state->computed = scratch;
	if (css__select_cascade(&style, state) == CSS_OK &&
			get_margin_left(scratch, &length, &unit) ==
			CSS_MARGIN_SET)
		ok = true;
	state->computed = computed;
	state->resolving = resolving;
	state->n_references = references;
	*prop = saved;
	if (ok && unit == CSS_UNIT_PCT) {
		ok = put_number(out, FIXTOFLT(length), "%");
	} else if (ok && css_unit_has_percent(length, unit)) {
		css_unit_calc_text(scratch, state->unit_ctx, length, text,
				sizeof(text));
		ok = put(out, text, strlen(text));
	} else if (ok) {
		ok = put_number(out, FIXTOFLT(css_unit_len2css_px(scratch,
				state->unit_ctx, length, unit)), "px");
	}
	css_computed_style_destroy(scratch);
	css_stylesheet_destroy(parsed);
	return ok;
}

/** Compute a number with one of a few units */
static bool put_with_unit(const token *t, const typed_unit *units,
		output *out)
{
	const char *unit = skip_number(t->s, t->e);
	const typed_unit *u;

	for (u = units; t->kind == T_DIMENSION && u->name != NULL; u++)
		if (is_text(unit, t->e, u->name))
			return put_number(out, strtod(t->s, NULL) * u->size,
					units[0].name);
	return false;
}

/** Test if a text is a value of a property */
static bool fits(css_stylesheet *sheet, const char *name, const char *s,
		const char *e)
{
	lwc_string *property;
	bool ok;

	if (lwc_intern_string(name, strlen(name), &property) != lwc_error_ok)
		return false;
	ok = css__container_value_check(sheet, property, s, e - s);
	lwc_string_unref(property);
	return ok;
}

/** Compute a color, given with numbers or by name, in the usual form */
static bool put_color(css_stylesheet *sheet, const token *t, output *out,
		const char *e)
{
	const css_style *style;
	css_stylesheet *parsed;
	lwc_string *property;
	css_color color;
	char text[64];
	bool plain = false;

	if (fits(sheet, "color", t->s, e) == false)
		return false;
	if ((t->kind != T_IDENT && t->kind != T_HASH && is_function(t, "rgb")
			== false && is_function(t, "rgba") == false) ||
			is_text(t->s, e, "currentcolor") ||
			lwc_intern_string("color", 5, &property) !=
			lwc_error_ok)
		return put(out, t->s, e - t->s);
	parsed = parse_declaration(sheet, property, t->s, e - t->s);
	lwc_string_unref(property);
	style = inline_declarations(parsed);
	if (style != NULL && style->used >= 2 && getValue(style->bytecode[0]) ==
			COLOR_SET) {
		color = style->bytecode[1];
		plain = true;
	} else if (style != NULL && getValue(style->bytecode[0]) ==
			COLOR_TRANSPARENT) {
		color = 0;
		plain = true;
	}
	if (parsed != NULL)
		css_stylesheet_destroy(parsed);
	if (plain == false)
		return put(out, t->s, e - t->s);
	snprintf(text, sizeof(text), color >> 24 == 255 ? "rgb(%u, %u, %u)" :
			"rgba(%u, %u, %u, ", color >> 16 & 255,
			color >> 8 & 255, color & 255);
	return put(out, text, strlen(text)) && (color >> 24 == 255 ||
			(put_number(out, ((color >> 24) * 1000 / 255 + 5) /
			10 / 100.0, "") && put(out, ")", 1)));
}

/** Test if a number has a unit that depends on the window only */
static bool has_viewport_unit(const token *t)
{
	const char *unit = skip_number(t->s, t->e);

	if (unit < t->e && strchr("sldSLD", *unit) != NULL)
		unit++;
	return is_text(unit, t->e, "vw") || is_text(unit, t->e, "vh") ||
			is_text(unit, t->e, "vi") || is_text(unit, t->e, "vb")
			|| is_text(unit, t->e, "vmin") ||
			is_text(unit, t->e, "vmax");
}

/**
 * Compute one value of a type.
 *
 * \param sheet  Sheet with the settings for parsing
 * \param type   Name of the type
 * \param s      Start of the value, without white space around it
 * \param e      End of the value
 * \param out    Output to add the computed value to
 * \return false if the value does not have the type
 */
static bool put_typed(css_stylesheet *sheet, const char *type, const char *s,
		const char *e, output *out)
{
	token t = next_token(s, e);
	const char *after = t.e;
	bool one, math, length = strcmp(type, "length") == 0;
	bool mixed = strcmp(type, "length-percentage") == 0;

	if (t.kind == T_FUNCTION)
		skip_content(&t, e, NULL, &after);
	one = after == e;
	math = t.kind == T_FUNCTION && is_math(&t);
	if (strcmp(type, "transform-list") == 0)
		return is_text(s, e, "none") == false &&
				fits(sheet, "transform", s, e) &&
				put(out, s, e - s);
	if (one == false)
		return false;
	if (strcmp(type, "transform-function") == 0)
		return t.kind == T_FUNCTION && fits(sheet, "transform", s, e)
				&& put(out, s, e - s);
	if (strcmp(type, "color") == 0)
		return put_color(sheet, &t, out, e);
	if (strcmp(type, "image") == 0)
		return t.kind != T_IDENT && fits(sheet, "background-image", s,
				e) && put(out, s, e - s);
	if (strcmp(type, "url") == 0)
		return (t.kind == T_URL || is_function(&t, "url")) &&
				put(out, s, e - s);
	if (strcmp(type, "string") == 0)
		return t.kind == T_STRING && put(out, s, e - s);
	if (strcmp(type, "custom-ident") == 0)
		return t.kind == T_IDENT && is_reserved(s, e) == false &&
				put(out, s, e - s);
	if (length || mixed) {
		if (put_with_unit(&t, length_units, out))
			return true;
		if (t.kind == T_NUMBER && strtod(s, NULL) == 0)
			return put(out, "0px", 3);
		if (mixed && t.kind == T_PERCENTAGE)
			return put_number(out, strtod(s, NULL), "%");
		if ((t.kind != T_DIMENSION && math == false) || (length &&
				has_kind(s, e, T_PERCENTAGE)))
			return false;
		return typing != NULL ? put_length(sheet, s, e, out) :
				(math || has_viewport_unit(&t)) && fits(sheet, "margin-left", s, e) &&
				put(out, s, e - s);
	}
	if (strcmp(type, "percentage") == 0)
		return t.kind == T_PERCENTAGE ? put_number(out, strtod(s,
				NULL), "%") : math && has_kind(s, e,
				T_PERCENTAGE) && has_kind(s, e, T_DIMENSION) ==
				false && put(out, s, e - s);
	if (strcmp(type, "number") == 0 || strcmp(type, "integer") == 0) {
		if (t.kind == T_NUMBER)
			return (type[0] == 'n' || strpbrk(s, ".eE") == NULL ||
					strpbrk(s, ".eE") >= e) &&
					put_number(out, strtod(s, NULL), "");
		return math && has_kind(s, e, T_PERCENTAGE) == false &&
				fits(sheet, "line-height", s, e) &&
				put(out, s, e - s);
	}
	if (strcmp(type, "angle") == 0)
		return put_with_unit(&t, angle_units, out) || (math &&
				fits(sheet, "rotate", s, e) &&
				put(out, s, e - s));
	if (strcmp(type, "time") == 0)
		return put_with_unit(&t, time_units, out) || (math &&
				fits(sheet, "transition-delay", s, e) &&
				put(out, s, e - s));
	return strcmp(type, "resolution") == 0 && (put_with_unit(&t,
			resolution_units, out) || (math &&
			has_kind(s, e, T_DIMENSION) && put(out, s, e - s)));
}

/** One of the alternatives of a syntax */
typedef struct syntax_part {
	char type[32];		/**< Name of the type, or "" for a word */
	const char *word;	/**< Start of the word */
	const char *word_end;	/**< End of the word */
	char many;		/**< '+', '#' or 0 */
} syntax_part;

/**
 * Read an alternative of a syntax.
 *
 * \param s     Place in the syntax, updated to the next alternative or NULL
 * \param e     End of the syntax
 * \param part  Updated to the alternative
 * \return false if the syntax is not valid
 */
static bool read_part(const char **s, const char *e, syntax_part *part)
{
	static const char *const types[] = { "angle", "color", "custom-ident",
			"image", "integer", "length", "length-percentage",
			"number", "percentage", "resolution", "string",
			"time", "transform-function", "transform-list",
			"url" };
	const char *p = skip_space(*s, e), *end;
	size_t i;

	memset(part, 0, sizeof(*part));
	if (p < e && *p == '<') {
		end = memchr(p, '>', e - p);
		for (i = 0; end != NULL && i < N_ELEMENTS(types); i++)
			if (strlen(types[i]) == (size_t) (end - p - 1) &&
					memcmp(types[i], p + 1, end - p - 1)
					== 0)
				strcpy(part->type, types[i]);
		if (part->type[0] == '\0')
			return false;
		p = end + 1;
	} else {
		if (starts_ident(p, e) == false)
			return false;
		part->word = p;
		p = part->word_end = skip_name(p, e);
		if (is_reserved(part->word, p))
			return false;
	}
	if (p < e && (*p == '+' || *p == '#') &&
			strcmp(part->type, "transform-list") != 0)
		part->many = *p++;
	p = skip_space(p, e);
	if (p < e && *p != '|')
		return false;
	*s = p < e ? p + 1 : NULL;
	return true;
}

/** Test if two words are the same after their escapes are read */
static bool same_word(const syntax_part *part, const char *s, const char *e)
{
	lwc_string *a = intern_name(part->word, part->word_end);
	lwc_string *b = intern_name(s, e);
	bool same = a != NULL && a == b;

	if (a != NULL)
		lwc_string_unref(a);
	if (b != NULL)
		lwc_string_unref(b);
	return same;
}

/** Compute a value for one alternative of a syntax */
static bool put_part(css_stylesheet *sheet, const syntax_part *part,
		const char *s, const char *e, output *out)
{
	const char *from, *to, *item, *item_end;
	bool first = true;
	token t;

	for (from = s; from != NULL; from = to) {
		for (item_end = from; (t = next_token(item_end, e)).kind !=
				T_END; item_end = t.e) {
			if ((part->many == '#' && t.kind == T_CHAR &&
					*t.s == ',') || (part->many == '+' &&
					t.kind == T_SPACE))
				break;
			if (t.kind == T_OPEN || t.kind == T_FUNCTION)
				skip_content(&t, e, NULL, &t.e);
		}
		to = t.kind == T_END ? NULL : t.e;
		item = from;
		trim(&item, &item_end, true);
		if (item == item_end)
			return false;
		if (first == false && put(out, ", " + (part->many == '+'),
				part->many == '+' ? 1 : 2) == false)
			return false;
		first = false;
		if (part->type[0] != '\0') {
			if (put_typed(sheet, part->type, item, item_end,
					out) == false)
				return false;
		} else {
			t = next_token(item, item_end);
			if (t.kind != T_IDENT || t.e != item_end || same_word(
					part, item, item_end) == false ||
					put(out, item, item_end - item) ==
					false)
				return false;
		}
	}
	return true;
}

/** Tell if a text is a syntax that attr() can have */
static bool is_syntax(const char *s, const char *e)
{
	syntax_part part;

	if (is_universal(s, e))
		return true;
	while (s != NULL)
		if (read_part(&s, e, &part) == false ||
				strcmp(part.type, "url") == 0)
			return false;
	return true;
}

/** Tell if a value has an address, which attributes can not give */
static bool has_address(const char *s, const char *e)
{
	token t;

	for (; (t = next_token(s, e)).kind != T_END; s = t.e)
		if (t.kind == T_URL || is_function(&t, "url") ||
				is_function(&t, "src") ||
				is_function(&t, "image-set") ||
				is_function(&t, "image"))
			return true;
	return false;
}

/** Tell if a syntax allows all values */
static bool is_universal(const char *s, const char *e)
{
	trim(&s, &e, false);
	return e - s == 1 && *s == '*';
}

/** Compute a value with a syntax */
static bool put_value(css_stylesheet *sheet, const char *syntax,
		const char *syntax_end, const char *s, const char *e,
		output *out)
{
	syntax_part part;

	trim(&s, &e, true);
	while (syntax != NULL && read_part(&syntax, syntax_end, &part)) {
		out->len = 0;
		if (put_part(sheet, &part, s, e, out))
			return true;
	}
	return false;
}

/** Compute the value of a custom property with a type, NULL if wrong */
static lwc_string *typed_value(const css_registered *type, lwc_string *text)
{
	const char *syntax = lwc_string_data(type->syntax);
	const char *s = lwc_string_data(text);
	output out = { NULL, 0, 0, T_SPACE, 0 };
	lwc_string *value = NULL;

	if (put_value(type->sheet, syntax, syntax +
			lwc_string_length(type->syntax), s, s +
			lwc_string_length(text), &out) == false ||
			lwc_intern_string(out.data, out.len, &value) !=
			lwc_error_ok)
		value = NULL;
	free(out.data);
	return value;
}

/* Exported function documented in variables.h */
css_error css__typed_check(css_stylesheet *sheet, const char *syntax,
		size_t syntax_len, const char *value, size_t value_len)
{
	const char *s = syntax, *e = syntax + syntax_len;
	output out = { NULL, 0, 0, T_SPACE, 0 };
	css_select_state *state = typing;
	syntax_part part;
	bool ok;

	if (is_universal(s, e))
		return value == NULL || css__value_check(value, value_len) ==
				CSS_VALUE_PLAIN ? CSS_OK : CSS_BADPARM;
	while (s != NULL)
		if (read_part(&s, e, &part) == false)
			return CSS_INVALID;
	if (value == NULL)
		return CSS_OK;
	typing = NULL;
	ok = css__value_check(value, value_len) == CSS_VALUE_PLAIN &&
			put_value(sheet, syntax, e, value, value + value_len,
			&out);
	typing = state;
	free(out.data);
	return ok ? CSS_OK : CSS_BADPARM;
}

/* Exported function documented in variables.h */
void css__registry_use(const css_registry *types, css_select_state *state,
		css_stylesheet *sheet)
{
	reader = sheet;
	registry = types != NULL && types->count > 0 ? types : NULL;
	typing = state;
}

/* Exported function documented in variables.h */
css_error css__registry_add(css_registry *types, const css_registered *item)
{
	css_registered *grown;
	uint32_t i;

	if (item->syntax != NULL && item->initial != NULL && css__typed_check(
			item->sheet, lwc_string_data(item->syntax),
			lwc_string_length(item->syntax),
			lwc_string_data(item->initial),
			lwc_string_length(item->initial)) != CSS_OK)
		return CSS_OK;
	for (i = 0; i < types->count; i++)
		if (types->item[i].name == item->name)
			break;
	if (i < types->count && types->item[i].layer > item->layer)
		return CSS_OK;
	if (i == types->count) {
		grown = realloc(types->item, (i + 1) * sizeof(*grown));
		if (grown == NULL)
			return CSS_NOMEM;
		types->item = grown;
		types->count++;
	}
	types->item[i] = *item;
	return CSS_OK;
}

/* Exported function documented in variables.h */
void css__registry_finish(css_registry *types, css_select_state *state)
{
	css_registered *item;
	uint32_t i;

	css__registry_use(NULL, state, NULL);
	for (i = 0; i < types->count; i++) {
		item = &types->item[i];
		lwc_string_ref(item->name);
		if (item->syntax != NULL && is_universal(lwc_string_data(
				item->syntax), lwc_string_data(item->syntax) +
				lwc_string_length(item->syntax)))
			item->syntax = NULL;
		if (item->syntax != NULL)
			lwc_string_ref(item->syntax);
		if (item->initial != NULL)
			item->initial = item->syntax != NULL ?
					typed_value(item, item->initial) :
					lwc_string_ref(item->initial);
	}
}

/* Exported function documented in variables.h */
void css__registry_clear(css_registry *types)
{
	uint32_t i;

	if (registry == types)
		registry = NULL;
	for (i = 0; i < types->count; i++) {
		lwc_string_unref(types->item[i].name);
		if (types->item[i].syntax != NULL)
			lwc_string_unref(types->item[i].syntax);
		if (types->item[i].initial != NULL)
			lwc_string_unref(types->item[i].initial);
	}
	free(types->item);
	types->item = NULL;
	types->count = 0;
}
