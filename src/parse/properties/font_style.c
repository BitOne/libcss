/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

#include <assert.h>
#include <strings.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"

/** Put an angle in degrees. */
static css_fixed to_degrees(css_fixed angle, uint32_t unit)
{
	return unit == UNIT_GRAD ? FMUL(angle, FLTTOFIX(0.9)) :
			unit == UNIT_RAD ? FMUL(angle, FLTTOFIX(57.29578)) :
			unit == UNIT_TURN ? angle * 360 :
			angle;
}

/* exported function documented in utils.h */
css_error css__parse_slant(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_fixed *angle)
{
	const css_token *token;
	int32_t orig_ctx = *ctx;
	uint32_t unit = UNIT_DEG;
	css_error error;
	bool calc;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	calc = css__is_calc(c, token);
	if (calc == false && (token == NULL ||
			token->type != CSS_TOKEN_DIMENSION)) {
		*ctx = orig_ctx;
		*angle = CSS_FONT_STYLE_OBLIQUE_ANGLE;
		return CSS_OK;
	}
	error = calc ? css__parse_calc_now(c, vector, ctx, angle, &unit) :
			css__parse_unit_specifier(c, vector, ctx, UNIT_DEG,
			angle, &unit);
	if (error == CSS_OK && (unit & UNIT_ANGLE) == 0) {
		*ctx = orig_ctx;
		*angle = CSS_FONT_STYLE_OBLIQUE_ANGLE;
		return CSS_OK;
	}
	if (error == CSS_OK) {
		*angle = to_degrees(*angle, unit);
		if (calc && *angle > INTTOFIX(90))
			*angle = INTTOFIX(90);
		else if (calc && *angle < -INTTOFIX(90))
			*angle = -INTTOFIX(90);
		else if (*angle > INTTOFIX(90) || *angle < -INTTOFIX(90))
			error = CSS_INVALID;
	}
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}

/**
 * Parse font-style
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
css_error css__parse_font_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	int32_t orig_ctx = *ctx;
	const css_token *token = parserutils_vector_iterate(vector, ctx);
	enum flag_value flag;
	uint16_t value = FONT_STYLE_ANGLE;
	css_fixed angle = 0;
	css_error error = CSS_OK;
	bool match;

	if (token == NULL || token->type != CSS_TOKEN_IDENT) {
		*ctx = orig_ctx;
		return CSS_INVALID;
	}
	flag = get_css_flag_value(c, token);
	if (flag != FLAG_VALUE__NONE)
		return css_stylesheet_style_flag_value(result, flag,
				CSS_PROP_FONT_STYLE);
	if (lwc_string_caseless_isequal(token->idata, c->strings[NORMAL],
			&match) == lwc_error_ok && match)
		value = FONT_STYLE_NORMAL;
	else if (lwc_string_caseless_isequal(token->idata, c->strings[ITALIC],
			&match) == lwc_error_ok && match)
		value = FONT_STYLE_ITALIC;
	else if (lwc_string_caseless_isequal(token->idata, c->strings[OBLIQUE],
			&match) == lwc_error_ok && match)
		error = css__parse_slant(c, vector, ctx, &angle);
	else
		error = CSS_INVALID;
	if (error == CSS_OK && value == FONT_STYLE_ANGLE &&
			angle == CSS_FONT_STYLE_OBLIQUE_ANGLE)
		value = FONT_STYLE_OBLIQUE;
	if (error == CSS_OK)
		error = css__stylesheet_style_appendOPV(result,
				CSS_PROP_FONT_STYLE, 0, value);
	if (error == CSS_OK && value == FONT_STYLE_ANGLE)
		error = css__stylesheet_style_append(result, angle);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}
