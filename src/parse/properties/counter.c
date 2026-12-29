/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Parsers of counter-reset, counter-increment and counter-set, and of the
 * names of counters and counter styles.
 */

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"
#include "parse/properties/value_text.h"

/** Tell if a name is a certain word. */
static bool is_word(lwc_string *s, const char *word)
{
	size_t length = strlen(word);

	return lwc_string_length(s) == length &&
			strncasecmp(lwc_string_data(s), word, length) == 0;
}

/* exported function documented in parse/properties/utils.h */
bool css__is_custom_ident(css_language *c, const css_token *token)
{
	return token->type == CSS_TOKEN_IDENT &&
			get_css_flag_value(c, token) == FLAG_VALUE__NONE &&
			is_word(token->idata, "none") == false &&
			is_word(token->idata, "default") == false &&
			is_word(token->idata, "revert-layer") == false;
}

/** Take a whole number. A number that is too large is cut. */
static bool take_integer(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, int32_t *value)
{
	int32_t start;
	css_fixed number;
	uint32_t unit;
	const css_token *token;
	char text[24], *end;
	long long v;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	start = *ctx;
	if (token != NULL && css__is_calc(c, token)) {
		if (css__parse_calc_now(c, vector, ctx, &number, &unit) ==
				CSS_OK && unit == UNIT_CALC_NUMBER) {
			*value = FIXTOINT(FADD(number, F_0_5));
			return true;
		}
		*ctx = start;
		return false;
	}
	if (token == NULL || token->type != CSS_TOKEN_NUMBER ||
			lwc_string_length(token->idata) >= sizeof(text))
		return false;
	memcpy(text, lwc_string_data(token->idata),
			lwc_string_length(token->idata));
	text[lwc_string_length(token->idata)] = '\0';
	v = strtoll(text, &end, 10);
	if (*end != '\0')
		return false;
	*value = v < INT_MIN ? INT_MIN : v > INT_MAX ? INT_MAX : v;
	parserutils_vector_iterate(vector, ctx);
	return true;
}

/**
 * Parse a list of counters with values.
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context
 * \param result  Style to write to
 * \param prop    The property
 * \param usual   Value of a counter without a number
 * \return CSS_OK on success, CSS_INVALID or CSS_NOMEM
 */
static css_error parse_counters(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum css_properties_e prop, int32_t usual)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	int32_t orig_ctx = *ctx, value;
	enum flag_value flag_value;
	css_error error = CSS_OK;
	uint32_t number, kind;
	bool first = true;

	if (token == NULL)
		return CSS_INVALID;
	flag_value = get_css_flag_value(c, token);
	if (flag_value != FLAG_VALUE__NONE) {
		parserutils_vector_iterate(vector, ctx);
		return css_stylesheet_style_flag_value(result, flag_value,
				prop);
	}
	if (token->type == CSS_TOKEN_IDENT && is_word(token->idata, "none")) {
		parserutils_vector_iterate(vector, ctx);
		return css__stylesheet_style_appendOPV(result, prop, 0,
				COUNTER_RESET_NONE);
	}
	while (error == CSS_OK && (token = parserutils_vector_peek(vector,
			*ctx)) != NULL) {
		bool reversed = prop == CSS_PROP_COUNTER_RESET &&
				token->type == CSS_TOKEN_FUNCTION &&
				is_word(token->idata, "reversed");

		if (reversed) {
			parserutils_vector_iterate(vector, ctx);
			consumeWhitespace(vector, ctx);
			token = parserutils_vector_peek(vector, *ctx);
		}
		if (token == NULL || css__is_custom_ident(c, token) == false) {
			error = first || reversed ? CSS_INVALID : CSS_OK;
			break;
		}
		parserutils_vector_iterate(vector, ctx);
		if (reversed) {
			const css_token *end;

			consumeWhitespace(vector, ctx);
			end = parserutils_vector_iterate(vector, ctx);
			if (end == NULL || tokenIsChar(end, ')') == false) {
				error = CSS_INVALID;
				break;
			}
		}
		value = usual;
		kind = take_integer(c, vector, ctx, &value) == false && reversed ?
				COUNTER_RESET_REVERSED_AUTO : reversed ?
				COUNTER_RESET_REVERSED : COUNTER_RESET_NAMED;
		consumeWhitespace(vector, ctx);
		error = css__stylesheet_string_add(c->sheet,
				lwc_string_ref(token->idata), &number);
		if (error == CSS_OK)
			error = css__stylesheet_style_append(result, first ?
					buildOPV(prop, 0, kind) : kind);
		if (error == CSS_OK)
			error = css__stylesheet_style_append(result, number);
		if (error == CSS_OK)
			error = css__stylesheet_style_append(result, value);
		first = false;
	}
	if (error == CSS_OK)
		error = first ? CSS_INVALID : css__stylesheet_style_append(
				result, COUNTER_RESET_NONE);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}

/** Parse counter-reset. */
css_error css__parse_counter_reset(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_counters(c, vector, ctx, result, CSS_PROP_COUNTER_RESET,
			0);
}

/** Parse counter-increment. */
css_error css__parse_counter_increment(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_counters(c, vector, ctx, result,
			CSS_PROP_COUNTER_INCREMENT, 1);
}

/** Parse counter-set. */
css_error css__parse_counter_set(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_counters(c, vector, ctx, result, CSS_PROP_COUNTER_SET, 0);
}

/** Add a string in quotes to a text. */
static void add_quoted(struct text *t, lwc_string *string)
{
	const char *s = lwc_string_data(string);
	size_t i, length = lwc_string_length(string);

	css__text_add(t, "\"", 1);
	for (i = 0; i < length; i++) {
		if (s[i] == '"' || s[i] == '\\')
			css__text_add(t, "\\", 1);
		css__text_add(t, s + i, 1);
	}
	css__text_add(t, "\"", 1);
}

/** Take symbols() after its name and write it in its usual form. */
static css_error take_symbols(const parserutils_vector *vector, int32_t *ctx,
		lwc_string **text)
{
	static const char *const systems[] = { "cyclic", "numeric",
			"alphabetic", "symbolic", "fixed" };
	struct text t = { 0 };
	const css_token *token;
	size_t i, system = 3, count = 0;
	bool ok;

	consumeWhitespace(vector, ctx);
	css__text_add(&t, "symbols(", 8);
	token = parserutils_vector_peek(vector, *ctx);
	if (token != NULL && token->type == CSS_TOKEN_IDENT) {
		for (i = 0; i < 5; i++)
			if (is_word(token->idata, systems[i]))
				break;
		if (i == 5) {
			free(t.data);
			return CSS_INVALID;
		}
		system = i;
		if (i != 3) {
			css__text_add(&t, systems[i], strlen(systems[i]));
			css__text_add(&t, " ", 1);
		}
		parserutils_vector_iterate(vector, ctx);
	}
	for (;;) {
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || token->type != CSS_TOKEN_STRING)
			break;
		if (count++ > 0)
			css__text_add(&t, " ", 1);
		add_quoted(&t, token->idata);
	}
	css__text_add(&t, ")", 1);
	ok = token != NULL && tokenIsChar(token, ')') &&
			count >= (system == 1 || system == 2 ? 2 : 1);
	if (ok && t.failed == false && lwc_intern_string(t.data, t.length,
			text) != lwc_error_ok)
		t.failed = true;
	free(t.data);
	return ok == false ? CSS_INVALID : t.failed ? CSS_NOMEM : CSS_OK;
}

/* exported function documented in parse/properties/utils.h */
css_error css__parse_counter_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		uint16_t *value, lwc_string **text)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);

	*text = NULL;
	if (token == NULL)
		return CSS_INVALID;
	if (token->type == CSS_TOKEN_FUNCTION &&
			is_word(token->idata, "symbols")) {
		parserutils_vector_iterate(vector, ctx);
		*value = LIST_STYLE_TYPE_NAMED;
		return take_symbols(vector, ctx, text);
	}
	if (token->type != CSS_TOKEN_IDENT)
		return CSS_INVALID;
	if (css__parse_list_style_type_value(c, token, value) != CSS_OK) {
		if (css__is_custom_ident(c, token) == false)
			return CSS_INVALID;
		*value = LIST_STYLE_TYPE_NAMED;
		*text = lwc_string_ref(token->idata);
	}
	parserutils_vector_iterate(vector, ctx);
	return CSS_OK;
}
