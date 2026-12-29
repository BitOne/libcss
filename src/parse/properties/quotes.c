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

/** Take a string and note its number. */
static css_error take_string(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, uint32_t *number)
{
	const css_token *token;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || token->type != CSS_TOKEN_STRING)
		return CSS_INVALID;
	return css__stylesheet_string_add(c->sheet,
			lwc_string_ref(token->idata), number);
}

/**
 * Parse quotes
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
css_error css__parse_quotes(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const struct {
		const char *name;
		uint16_t value;
	} words[] = { { "none", QUOTES_NONE }, { "auto", QUOTES_AUTO },
			{ "match-parent", QUOTES_MATCH_PARENT } };
	int32_t orig_ctx = *ctx;
	css_error error = CSS_OK;
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	enum flag_value flag_value;
	uint32_t open, close;
	bool first = true;
	size_t i;

	if (token == NULL)
		return CSS_INVALID;
	flag_value = get_css_flag_value(c, token);
	if (flag_value != FLAG_VALUE__NONE) {
		parserutils_vector_iterate(vector, ctx);
		return css_stylesheet_style_flag_value(result, flag_value,
				CSS_PROP_QUOTES);
	}
	if (token->type == CSS_TOKEN_IDENT) {
		for (i = 0; i < sizeof(words) / sizeof(*words); i++) {
			if (lwc_string_length(token->idata) !=
					strlen(words[i].name) || strncasecmp(
					lwc_string_data(token->idata),
					words[i].name, strlen(words[i].name)))
				continue;
			parserutils_vector_iterate(vector, ctx);
			return css__stylesheet_style_appendOPV(result,
					CSS_PROP_QUOTES, 0, words[i].value);
		}
		return CSS_INVALID;
	}
	while (error == CSS_OK && (token = parserutils_vector_peek(vector,
			*ctx)) != NULL && token->type == CSS_TOKEN_STRING) {
		error = take_string(c, vector, ctx, &open);
		if (error == CSS_OK)
			error = take_string(c, vector, ctx, &close);
		if (error == CSS_OK)
			error = css__stylesheet_style_append(result, first ?
					buildOPV(CSS_PROP_QUOTES, 0,
					QUOTES_STRING) : QUOTES_STRING);
		if (error == CSS_OK)
			error = css__stylesheet_style_append(result, open);
		if (error == CSS_OK)
			error = css__stylesheet_style_append(result, close);
		first = false;
		consumeWhitespace(vector, ctx);
	}
	if (error == CSS_OK)
		error = first ? CSS_INVALID : css__stylesheet_style_append(
				result, QUOTES_NONE);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}
