/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 * Copyright 2012 Michael Drake <tlsa@netsurf-browser.org>
 */

#include <assert.h>
#include <string.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"

/**
 * Parse overflow shorthand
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
css_error css__parse_overflow(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	int32_t orig_ctx = *ctx;
	enum flag_value flag_value;
	const css_token *token;
	css_error error;

	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL)
		return CSS_INVALID;

	flag_value = get_css_flag_value(c, token);
	if (flag_value != FLAG_VALUE__NONE) {
		parserutils_vector_iterate(vector, ctx);
		error = css_stylesheet_style_flag_value(result, flag_value,
				CSS_PROP_OVERFLOW_X);
		if (error != CSS_OK)
			return error;
		return css_stylesheet_style_flag_value(result, flag_value,
				CSS_PROP_OVERFLOW_Y);
	}

	error = css__parse_overflow_x(c, vector, ctx, result);
	if (error != CSS_OK)
		return error;
	consumeWhitespace(vector, ctx);

	/* The second value is for the other direction, by default the same */
	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL || tokenIsChar(token, '!')) {
		int32_t again = orig_ctx;

		return css__parse_overflow_y(c, vector, &again, result);
	}
	error = css__parse_overflow_y(c, vector, ctx, result);
	if (error != CSS_OK)
		*ctx = orig_ctx;

	return error;
}
