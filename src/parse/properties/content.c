/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#include <assert.h>
#include <string.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"

/** Tell if a token is a certain word. */
static bool is_keyword(css_language *c, const css_token *token, int string)
{
	bool match;

	return (token->type == CSS_TOKEN_IDENT ||
			token->type == CSS_TOKEN_FUNCTION) &&
			lwc_string_caseless_isequal(token->idata,
			c->strings[string], &match) == lwc_error_ok && match;
}

/** Take the next token if it is a certain character. */
static bool take_char(const parserutils_vector *vector, int32_t *ctx, char ch)
{
	const css_token *token;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL || tokenIsChar(token, ch) == false)
		return false;
	parserutils_vector_iterate(vector, ctx);
	return true;
}

/** Write an item. The first one starts the value of the property. */
static css_error put_item(css_style *result, bool *first, uint32_t value)
{
	css_error error = css__stylesheet_style_append(result, *first ?
			buildOPV(CSS_PROP_CONTENT, 0, value) : value);

	*first = false;
	return error;
}

/** Write a string, the reference to it is given up. */
static css_error put_string(css_language *c, css_style *result,
		lwc_string *string)
{
	uint32_t number;
	css_error error = css__stylesheet_string_add(c->sheet, string, &number);

	return error != CSS_OK ? error :
			css__stylesheet_style_append(result, number);
}

/** Parse counter() or counters() after its name. */
static css_error take_counter(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, bool *first, bool nested)
{
	const css_token *token;
	lwc_string *name, *separator = NULL, *text = NULL;
	uint16_t style = LIST_STYLE_TYPE_DECIMAL;
	css_error error;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || css__is_custom_ident(c, token) == false)
		return CSS_INVALID;
	name = token->idata;
	if (nested) {
		if (take_char(vector, ctx, ',') == false)
			return CSS_INVALID;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || token->type != CSS_TOKEN_STRING)
			return CSS_INVALID;
		separator = token->idata;
	}
	if (take_char(vector, ctx, ',')) {
		consumeWhitespace(vector, ctx);
		error = css__parse_counter_style(c, vector, ctx, &style,
				&text);
		if (error != CSS_OK)
			return error;
	}
	if (take_char(vector, ctx, ')') == false) {
		if (text != NULL)
			lwc_string_unref(text);
		return CSS_INVALID;
	}
	error = put_item(result, first, nested ? CONTENT_COUNTERS |
			style << CONTENT_COUNTERS_STYLE_SHIFT :
			CONTENT_COUNTER | style << CONTENT_COUNTER_STYLE_SHIFT);
	if (error == CSS_OK)
		error = put_string(c, result, lwc_string_ref(name));
	if (error == CSS_OK && nested)
		error = put_string(c, result, lwc_string_ref(separator));
	if (error == CSS_OK && text != NULL)
		return put_string(c, result, text);
	if (text != NULL)
		lwc_string_unref(text);
	return error;
}

/** Parse attr() after its name. */
static css_error take_attribute(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, bool *first)
{
	const css_token *token;
	css_error error;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || token->type != CSS_TOKEN_IDENT ||
			take_char(vector, ctx, ')') == false)
		return CSS_INVALID;
	error = put_item(result, first, CONTENT_ATTR);
	return error != CSS_OK ? error :
			put_string(c, result, lwc_string_ref(token->idata));
}

/**
 * Parse one item of the content property.
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context
 * \param result  Style to write to
 * \param first   Whether nothing was written yet, updated
 * \param alt     Whether the item is part of the alternative text
 * \return CSS_OK on success, CSS_INVALID or CSS_NOMEM
 */
static css_error take_item(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_style *result, bool *first, bool alt)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	lwc_string *image;
	css_error error;

	if (token->type == CSS_TOKEN_STRING) {
		parserutils_vector_iterate(vector, ctx);
		error = put_item(result, first, CONTENT_STRING);
		return error != CSS_OK ? error : put_string(c, result,
				lwc_string_ref(token->idata));
	}
	if (token->type == CSS_TOKEN_FUNCTION) {
		bool nested = is_keyword(c, token, COUNTERS);

		if (nested || is_keyword(c, token, COUNTER)) {
			parserutils_vector_iterate(vector, ctx);
			return take_counter(c, vector, ctx, result, first,
					nested);
		}
		if (is_keyword(c, token, ATTR)) {
			parserutils_vector_iterate(vector, ctx);
			return take_attribute(c, vector, ctx, result, first);
		}
	}
	if (alt)
		return CSS_INVALID;
	if (token->type == CSS_TOKEN_IDENT) {
		parserutils_vector_iterate(vector, ctx);
		if (is_keyword(c, token, OPEN_QUOTE))
			return put_item(result, first, CONTENT_OPEN_QUOTE);
		if (is_keyword(c, token, CLOSE_QUOTE))
			return put_item(result, first, CONTENT_CLOSE_QUOTE);
		if (is_keyword(c, token, NO_OPEN_QUOTE))
			return put_item(result, first, CONTENT_NO_OPEN_QUOTE);
		if (is_keyword(c, token, NO_CLOSE_QUOTE))
			return put_item(result, first, CONTENT_NO_CLOSE_QUOTE);
		return CSS_INVALID;
	}
	error = css__parse_any_image(c, vector, ctx, &image);
	if (error != CSS_OK)
		return error;
	error = put_item(result, first, CONTENT_URI);
	if (error == CSS_OK)
		return put_string(c, result, image);
	lwc_string_unref(image);
	return error;
}

/**
 * Parse content
 *
 * \param c	  Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx	  Pointer to vector iteration context
 * \param result  Pointer to location to receive resulting style
 * \return CSS_OK on success,
 *	   CSS_NOMEM on memory exhaustion,
 *	   CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *		   If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_content(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	int32_t orig_ctx = *ctx;
	css_error error = CSS_OK;
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	enum flag_value flag_value;
	bool first = true, alt = false, some = false;

	if (token == NULL)
		return CSS_INVALID;
	flag_value = get_css_flag_value(c, token);
	if (flag_value != FLAG_VALUE__NONE || is_keyword(c, token, NORMAL) ||
			(token->type == CSS_TOKEN_IDENT &&
			is_keyword(c, token, NONE))) {
		parserutils_vector_iterate(vector, ctx);
		return flag_value != FLAG_VALUE__NONE ?
				css_stylesheet_style_flag_value(result,
				flag_value, CSS_PROP_CONTENT) :
				css__stylesheet_style_appendOPV(result,
				CSS_PROP_CONTENT, 0, is_keyword(c, token,
				NONE) ? CONTENT_NONE : CONTENT_NORMAL);
	}

	while (error == CSS_OK && (token = parserutils_vector_peek(vector,
			*ctx)) != NULL && tokenIsChar(token, '!') == false) {
		if (tokenIsChar(token, '/')) {
			if (alt || some == false) {
				error = CSS_INVALID;
				break;
			}
			parserutils_vector_iterate(vector, ctx);
			error = put_item(result, &first, CONTENT_ALT);
			alt = true;
			some = false;
		} else {
			error = take_item(c, vector, ctx, result, &first, alt);
			some = true;
		}
		consumeWhitespace(vector, ctx);
	}
	if (error == CSS_OK && some == false)
		error = CSS_INVALID;
	if (error == CSS_OK)
		error = css__stylesheet_style_append(result, CONTENT_NORMAL);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}
