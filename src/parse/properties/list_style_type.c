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

/**
 * Parse list-style-type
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
css_error css__parse_list_style_type(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	int32_t orig_ctx = *ctx;
	css_error error = CSS_OK;
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	enum flag_value flag_value;
	lwc_string *text = NULL;
	uint16_t value = 0;
	uint32_t number;

	if (token == NULL)
		return CSS_INVALID;
	flag_value = get_css_flag_value(c, token);
	if (flag_value != FLAG_VALUE__NONE) {
		parserutils_vector_iterate(vector, ctx);
		return css_stylesheet_style_flag_value(result, flag_value,
				CSS_PROP_LIST_STYLE_TYPE);
	}
	if (token->type == CSS_TOKEN_STRING) {
		parserutils_vector_iterate(vector, ctx);
		value = LIST_STYLE_TYPE_STRING;
		text = lwc_string_ref(token->idata);
	} else {
		error = css__parse_counter_style(c, vector, ctx, &value,
				&text);
	}
	if (error == CSS_OK)
		error = css__stylesheet_style_appendOPV(result,
				CSS_PROP_LIST_STYLE_TYPE, 0, value);
	if (error == CSS_OK && text != NULL) {
		error = css__stylesheet_string_add(c->sheet, text, &number);
		if (error == CSS_OK)
			error = css__stylesheet_style_append(result, number);
	}
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}

/** Parse list-style-image. */
css_error css__parse_list_style_image(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	int32_t orig_ctx = *ctx;
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	enum flag_value flag_value;
	lwc_string *image;
	uint32_t number;
	css_error error;
	bool match;

	if (token == NULL)
		return CSS_INVALID;
	flag_value = get_css_flag_value(c, token);
	if (flag_value != FLAG_VALUE__NONE) {
		parserutils_vector_iterate(vector, ctx);
		return css_stylesheet_style_flag_value(result, flag_value,
				CSS_PROP_LIST_STYLE_IMAGE);
	}
	if (token->type == CSS_TOKEN_IDENT && lwc_string_caseless_isequal(
			token->idata, c->strings[NONE], &match) ==
			lwc_error_ok && match) {
		parserutils_vector_iterate(vector, ctx);
		return css__stylesheet_style_appendOPV(result,
				CSS_PROP_LIST_STYLE_IMAGE, 0,
				LIST_STYLE_IMAGE_NONE);
	}
	error = css__parse_any_image(c, vector, ctx, &image);
	if (error == CSS_OK)
		error = css__stylesheet_string_add(c->sheet, image, &number);
	if (error == CSS_OK)
		error = css__stylesheet_style_appendOPV(result,
				CSS_PROP_LIST_STYLE_IMAGE, 0,
				LIST_STYLE_IMAGE_URI);
	if (error == CSS_OK)
		error = css__stylesheet_style_append(result, number);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}
