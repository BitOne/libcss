/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/** \file
 * Rules inside of other rules (CSS Nesting).
 *
 * A nested rule is written as a rule that stands alone, with the selectors of
 * the rule around it, and is parsed again.
 */

#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "parse/nesting.h"

/** Longest text of a rule after the selectors are written out */
#define MAX_TEXT (1 << 20)

/** Selectors of the rule around a nested one */
typedef struct outer {
	const char *s;			/**< The selectors */
	size_t len;			/**< Length of the selectors */
	bool single;			/**< One selector, not a list */
	bool compound;			/**< No combinator outside brackets */
	bool pseudo;			/**< Has a pseudo element */
} outer;

/* Exported function documented in nesting.h */
void css__nested_put(css_nested_text *out, const char *data, size_t len)
{
	size_t size;
	char *grown;

	if (out->failed)
		return;
	if (out->used + len > out->size) {
		size = (out->used + len) * 2 + 64;
		grown = size > MAX_TEXT ? NULL : realloc(out->data, size);
		if (grown == NULL) {
			out->failed = true;
			return;
		}
		out->data = grown;
		out->size = size;
	}
	memcpy(out->data + out->used, data, len);
	out->used += len;
}

/** Add a string to a text. */
static void put(css_nested_text *out, const char *s)
{
	css__nested_put(out, s, strlen(s));
}

/** Tell if a character is white space. */
static bool is_space(char c)
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

/** Tell if a character can be the start of a name. */
static bool is_name(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
			c == '-' || c == '\\' || (c & 0x80) != 0;
}

/** Skip one character, or a whole string, comment or escape. */
static const char *skip(const char *s, const char *e)
{
	const char *from = s;
	char quote;

	if (*s == '\\')
		return e - s > 1 ? s + 2 : e;
	if (*s == '"' || *s == '\'') {
		for (quote = *s++; s < e && *s != quote; s++)
			if (*s == '\\' && s + 1 < e)
				s++;
		return s < e ? s + 1 : e;
	}
	if (*s == '/' && e - s > 1 && s[1] == '*') {
		for (s += 2; s < e; s++)
			if (*s == '/' && s[-1] == '*' && s - from > 2)
				return s + 1;
		return e;
	}
	return s + 1;
}

/** Leave out white space and comments at the start of a text. */
static const char *skip_space(const char *s, const char *e)
{
	while (s < e && (is_space(*s) || (*s == '/' && e - s > 1 &&
			s[1] == '*')))
		s = skip(s, e);
	return s;
}

/** Leave out white space at the end of a text. */
static const char *trim_end(const char *s, const char *e)
{
	while (e > s && is_space(e[-1]))
		e--;
	return e;
}

/** Find a character outside of brackets, or the end. */
static const char *find(const char *s, const char *e, char wanted)
{
	int depth = 0;

	for (; s < e; s = skip(s, e)) {
		if (depth == 0 && *s == wanted)
			return s;
		if (*s == '(' || *s == '[')
			depth++;
		else if ((*s == ')' || *s == ']') && depth > 0)
			depth--;
	}
	return e;
}

/** Tell if a selector has a pseudo element. */
static bool has_pseudo(const char *s, const char *e)
{
	static const char *const names[] = { ":before", ":after",
			":first-line", ":first-letter" };
	size_t i;

	for (; s < e; s = skip(s, e)) {
		if (*s != ':')
			continue;
		if (e - s > 1 && s[1] == ':')
			return true;
		for (i = 0; i < sizeof(names) / sizeof(*names); i++)
			if ((size_t) (e - s) >= strlen(names[i]) &&
					strncasecmp(s, names[i],
					strlen(names[i])) == 0)
				return true;
	}
	return false;
}

/** Read what is needed to know about the selectors around a rule. */
static outer read_outer(const char *s, size_t len)
{
	const char *e = s + len;
	outer o;
	int depth = 0;

	s = skip_space(s, e);
	e = trim_end(s, e);
	o.s = s;
	o.len = e - s;
	o.single = find(s, e, ',') == e;
	o.pseudo = has_pseudo(s, e);
	o.compound = o.single;
	for (; s < e; s = skip(s, e)) {
		if (*s == '(' || *s == '[')
			depth++;
		else if (*s == ')' || *s == ']')
			depth--;
		else if (depth == 0 && (is_space(*s) || *s == '>' ||
				*s == '+' || *s == '~' || *s == '/'))
			o.compound = false;
	}
	return o;
}

/** Add the selectors around a rule in a form that fits everywhere. */
static void put_outer(css_nested_text *out, const outer *o, bool plain)
{
	if (o->pseudo) {
		put(out, ":not(*)");
	} else if (plain) {
		css__nested_put(out, o->s, o->len);
	} else {
		put(out, ":is(");
		css__nested_put(out, o->s, o->len);
		put(out, ")");
	}
}

/** Tell if there is a nesting selector in a selector. */
static bool has_nesting(const char *s, const char *e)
{
	for (; s < e; s = skip(s, e))
		if (*s == '&')
			return true;
	return false;
}

/**
 * Write one selector of a nested rule.
 *
 * \param s    Start of the selector
 * \param e    End of the selector
 * \param o    The selectors around the rule
 * \param out  Text to add the selector to
 */
static void put_selector(const char *s, const char *e, const outer *o,
		css_nested_text *out)
{
	const char *next, *from = s;
	bool start = true, plain;

	if (e - s == 1 && *s == '&') {
		css__nested_put(out, o->s, o->len);
		return;
	}
	if (*s == '>' || *s == '+' || *s == '~' || !has_nesting(s, e)) {
		put_outer(out, o, o->single);
		put(out, " ");
	}
	for (; s < e; s = next) {
		next = skip(s, e);
		if (*s == '&') {
			if (next < e && is_name(*next)) {
				from = next;
				while (next < e && (is_name(*next) ||
						(*next >= '0' &&
						*next <= '9')))
					next = skip(next, e);
				css__nested_put(out, from, next - from);
				put_outer(out, o, false);
				start = false;
				continue;
			}
			plain = o->single && (s == from ||
					(o->compound && (start ||
					strchr(".#:[", *o->s) != NULL)));
			put_outer(out, o, plain);
			start = false;
			continue;
		}
		css__nested_put(out, s, next - s);
		start = is_space(*s) || strchr(">+~(,", *s) != NULL;
	}
}

/** Find the bracket that closes the one at the start, or the end. */
static const char *close_bracket(const char *s, const char *e)
{
	int depth = 0;

	for (; s < e; s = skip(s, e)) {
		depth += (*s == '(') - (*s == ')');
		if (depth == 0)
			return s;
	}
	return e;
}

/** Write a list of selectors. Returns false if one is missing. */
static bool put_list(const char *s, const char *e, const outer *o,
		css_nested_text *out)
{
	const char *next;

	while (s < e) {
		next = find(s, e, ',');
		s = skip_space(s, next);
		if (s == next)
			return false;
		put_selector(s, trim_end(s, next), o, out);
		if (next < e)
			put(out, ",");
		s = next < e ? next + 1 : e;
	}
	return true;
}

/** Tell if a word is the name of an at-rule that can hold style rules. */
static bool is_group(const char *s, size_t len)
{
	static const char *const names[] = { "media", "supports", "layer",
			"container", "starting-style" };
	size_t i;

	for (i = 0; i < sizeof(names) / sizeof(*names); i++)
		if (strlen(names[i]) == len &&
				strncasecmp(s, names[i], len) == 0)
			return true;
	return false;
}

/* Exported function documented in nesting.h */
bool css__nested_rule(const char *text, size_t len, const char *parent,
		size_t parent_len, css_nested_text *out)
{
	const char *e = text + len, *s = skip_space(text, e), *brace, *word;
	outer o;

	brace = find(s, e, '{');
	if (brace == e || brace == s)
		return false;

	if (*s == '@') {
		for (word = s + 1; word < brace && is_name(*word); word++)
			;
		if (word - s == 6 && strncasecmp(s, "@scope", 6) == 0) {
			o = read_outer(parent, parent_len);
			s = skip_space(word, brace);
			put(out, "@scope ");
			if (s < brace && *s == '(') {
				put(out, "(");
				e = close_bracket(s, brace);
				put_list(s + 1, e, &o, out);
				s = e;
				e = text + len;
			}
			for (; s < brace; s = word) {
				word = skip(s, brace);
				if (*s == '&')
					put_outer(out, &o, false);
				else
					css__nested_put(out, s, word - s);
			}
			css__nested_put(out, brace, e - brace);
			return true;
		}
		if (is_group(s + 1, word - s - 1) == false)
			return false;
		css__nested_put(out, s, brace - s);
		put(out, "{");
		css__nested_put(out, parent, parent_len);
		css__nested_put(out, brace, e - brace);
		put(out, "}");
		return true;
	}

	o = read_outer(parent, parent_len);
	if (put_list(s, brace, &o, out) == false)
		return false;
	css__nested_put(out, brace, e - brace);
	return true;
}

/* Exported function documented in nesting.h */
bool css__nested_scope(const char *text, size_t len, css_nested_text *out)
{
	const char *s = text, *e = text + len, *next;
	bool found = false;

	for (; s < e; s = next < e ? next + 1 : e) {
		next = find(s, e, ',');
		s = skip_space(s, next);
		if (s < next && strchr(">+~", *s) != NULL) {
			put(out, ":where(:scope) ");
			found = true;
		}
		css__nested_put(out, s, next - s);
		if (next < e)
			put(out, ",");
	}
	return found && out->failed == false;
}
