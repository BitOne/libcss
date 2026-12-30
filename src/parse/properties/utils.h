/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2008 John-Mark Bell <jmb@netsurf-browser.org>
 */

#ifndef css_css__parse_properties_utils_h_
#define css_css__parse_properties_utils_h_

#include "parse/language.h"
#include "parse/math.h"

static inline enum flag_value get_css_flag_value(
		css_language *c,
		const css_token *token)
{
	if (token->type == CSS_TOKEN_IDENT) {
		bool match;

		if (lwc_string_caseless_isequal(
				token->idata, c->strings[INHERIT],
				&match) == lwc_error_ok && match) {
			return FLAG_VALUE_INHERIT;
		} else if (lwc_string_caseless_isequal(
				token->idata, c->strings[INITIAL],
				&match) == lwc_error_ok && match) {
			return FLAG_VALUE_INITIAL;
		} else if (lwc_string_caseless_isequal(
				token->idata, c->strings[REVERT],
				&match) == lwc_error_ok && match) {
			return FLAG_VALUE_REVERT;
		} else if (lwc_string_caseless_isequal(
				token->idata, c->strings[UNSET],
				&match) == lwc_error_ok && match) {
			return FLAG_VALUE_UNSET;
		}
	}

	return FLAG_VALUE__NONE;
}

static inline bool is_css_flag_value(
		css_language *c,
		const css_token *token)
{
	return get_css_flag_value(c, token) != FLAG_VALUE__NONE;
}

enum border_side_e { BORDER_SIDE_TOP = 0, BORDER_SIDE_RIGHT = 1, BORDER_SIDE_BOTTOM = 2, BORDER_SIDE_LEFT = 3 };

/**
 * Parse border-{top,right,bottom,left} shorthand
 *
 * \param c	  Parsing context.
 * \param vector  Vector of tokens to process.
 * \param ctx	  Pointer to vector iteration context.
 * \param result  Result style.
 * \param side	  The side we're parsing for.
 * \return CSS_OK on success,
 *	   CSS_NOMEM on memory exhaustion,
 *	   CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *		   If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_border_side(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum border_side_e side);

/**
 * Parse border-{top,right,bottom,left}-color
 *
 * \param c	  Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx	  Pointer to vector iteration context
 * \param result  Pointer to location to receive resulting style
 * \param op	  Opcode to parse for (encodes side)
 * \return CSS_OK on success,
 *	   CSS_NOMEM on memory exhaustion,
 *	   CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *		   If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_border_side_color(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum css_properties_e op);

/**
 * Parse border-{top,right,bottom,left}-style
 *
 * \param c	  Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx	  Pointer to vector iteration context
 * \param result  Pointer to location to receive resulting style
 * \param op	  Opcode to parse for (encodes side)
 * \return CSS_OK on success,
 *	   CSS_NOMEM on memory exhaustion,
 *	   CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *		   If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_border_side_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum css_properties_e op);


/**
 * Parse border-{top,right,bottom,left}-width
 *
 * \param c	  Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx	  Pointer to vector iteration context
 * \param result  Pointer to location to receive resulting style
 * \param op	  Opcode to parse for (encodes side)
 * \return CSS_OK on success,
 *	   CSS_NOMEM on memory exhaustion,
 *	   CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *		   If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_border_side_width(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum css_properties_e op);


/**
 * Parse {top,right,bottom,left}
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context
 * \param op      Opcode to parse for
 * \param result  Pointer to location to receive resulting style
 * \return CSS_OK on success,
 *         CSS_NOMEM on memory exhaustion,
 *         CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *                 If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_side(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum css_properties_e op);


/**
 * Parse margin-{top,right,bottom,left}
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
css_error css__parse_margin_side(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum css_properties_e op);

/**
 * Parse padding-{top,right,bottom,left}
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
css_error css__parse_padding_side(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum css_properties_e op);







css_error css__parse_list_style_type_value(css_language *c,
		const css_token *token, uint16_t *value);

css_error css__parse_colour_specifier(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		uint16_t *value, uint32_t *result);

css_error css__parse_named_colour(css_language *c, lwc_string *data,
		uint32_t *result);

css_error css__parse_hash_colour(lwc_string *data, uint32_t *result);

css_error css__parse_unit_specifier(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		uint32_t default_unit,
		css_fixed *length, uint32_t *unit);

css_error css__parse_unit_keyword(const char *ptr, size_t len,
		uint32_t *unit);

css_error css__ident_list_or_string_to_string(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		bool (*reserved)(css_language *c, const css_token *ident),
		lwc_string **result);

css_error css__ident_list_to_string(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		bool (*reserved)(css_language *c, const css_token *ident),
		lwc_string **result);

css_error css__comma_list_to_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		bool (*reserved)(css_language *c, const css_token *ident),
		css_code_t (*get_value)(css_language *c,
				const css_token *token,
				bool first),
		css_style *result);

/**
 * Parse a function of mathematics to a value and a unit.
 *
 * \param[in] c        Parsing context
 * \param[in] vector   Vector of tokens to process
 * \param[in] ctx      Pointer to vector iteration context, at the function
 * \param[out] value   The value, or the number of the expression
 * \param[out] unit    UNIT_CALC_NUMBER for a number. UNIT_CALC_LENGTH and
 *                     UNIT_CALC_PCT for expressions that are not constant.
 *                     Another unit for a constant.
 * \return CSS_OK, CSS_INVALID or CSS_NOMEM
 */
css_error css__parse_calc_now(css_language *c,
		const parserutils_vector *vector, int *ctx,
		css_fixed *value, uint32_t *unit);

/**
 * Parse a CSS calc() invocation
 *
 * Calc can generate a number of kinds of units, so we have to tell the
 * parser the kind of unit we're aiming for (e.g. UNIT_PX, UNIT_ANGLE, etc.)
 *
 * \param[in] c        Parsing context
 * \param[in] vector   Vector of tokens to process
 * \param[in] ctx      Pointer to vector iteration context
 * \param[in] result   Pointer to location to receive resulting style
 * \param[in] OPV      The CSS property we are calculating for
 * \param[in] unit     The kind of unit which we want to come out of this calc()
 * \return CSS_OK on success,
 *         CSS_NOMEM on memory exhaustion,
           CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *                 If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_calc(css_language *c,
		const parserutils_vector *vector, int *ctx,
		css_style *result,
		css_code_t OPV,
		uint32_t unit);
/**
 * Parse the angle that can follow oblique.
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Updated to the end of the angle, if there is one
 * \param angle   Updated to the angle in degrees, 14 if there is none
 * \return CSS_OK, or CSS_INVALID if the angle is wrong
 */
css_error css__parse_slant(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_fixed *angle);

/** Test if a token starts an image set. */
bool css__is_image_set(const css_token *token);

/**
 * Parse the rest of an image set after its name.
 *
 * \param c       Parsing context
 * \param vector  Tokens
 * \param ctx     Place in the vector, updated
 * \param url     Updated to the address of the best picture
 * \return CSS_OK on success, CSS_INVALID if there is no picture with an address
 */
css_error css__parse_image_set(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **url);

/**
 * Check a value that is kept as text and add it to a style.
 *
 * \param c       Parsing context
 * \param result  Style to add to
 * \param prop    The property
 * \param value   The value, in any form
 * \return CSS_OK, CSS_INVALID or CSS_NOMEM
 */
css_error css__style_check_text(css_language *c, css_style *result,
		uint32_t prop, const char *value);

/**
 * Parse an image of any kind.
 *
 * \param c       Parsing context
 * \param vector  Tokens
 * \param ctx     Place in the vector, updated
 * \param image   Updated to the full address of a picture, or to the text of a
 *                gradient in its usual form
 * \return CSS_OK on success, CSS_INVALID if there is no image
 */
css_error css__parse_any_image(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **image);

/** Tell if a token is a name that a page may give to its counters. */
bool css__is_custom_ident(css_language *c, const css_token *token);

/**
 * Parse the name of a counter style or symbols().
 *
 * \param c       Parsing context
 * \param vector  Tokens
 * \param ctx     Place in the vector, updated
 * \param value   Updated to a value of op_list_style_type
 * \param text    Updated to the name or symbols() for LIST_STYLE_TYPE_NAMED,
 *                NULL for others
 * \return CSS_OK on success, CSS_INVALID or CSS_NOMEM
 */
css_error css__parse_counter_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		uint16_t *value, lwc_string **text);

#endif
