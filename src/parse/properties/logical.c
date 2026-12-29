/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Shorthands for opposite sides, and inset.
 *
 * These parsers take the inline direction as left to right, the selection of
 * styles swaps the sides if it is not. The block direction is always top to
 * bottom.
 */

#include "parse/properties/properties.h"
#include "parse/properties/utils.h"

/** Read one to count values, for the sides in the order given. */
static css_error parse_sides(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, const css_prop_handler *side, int count)
{
	int32_t orig = *ctx, start[4], end;
	const css_token *token;
	css_error error;
	int i, from, given = 0;

	for (i = 0; i < count; i++) {
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_peek(vector, *ctx);
		if (token == NULL || tokenIsChar(token, '!'))
			break;
		start[given++] = *ctx;
		error = side[i](c, vector, ctx, result);
		if (error != CSS_OK) {
			*ctx = orig;
			return error;
		}
	}
	if (given == 0) {
		*ctx = orig;
		return CSS_INVALID;
	}
	for (i = given; i < count; i++) {
		from = i == 3 && given > 1 ? 1 : 0;
		end = start[from];
		error = side[i](c, vector, &end, result);
		if (error != CSS_OK) {
			*ctx = orig;
			return error;
		}
	}
	return CSS_OK;
}

/** Parse margin-inline. */
css_error css__parse_margin_inline(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_margin_left, css__parse_margin_right
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse margin-block. */
css_error css__parse_margin_block(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_margin_top, css__parse_margin_bottom
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse padding-inline. */
css_error css__parse_padding_inline(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_padding_left, css__parse_padding_right
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse padding-block. */
css_error css__parse_padding_block(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_padding_top, css__parse_padding_bottom
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse inset-inline. */
css_error css__parse_inset_inline(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_left, css__parse_right
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse inset-block. */
css_error css__parse_inset_block(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_top, css__parse_bottom
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse border-inline. */
css_error css__parse_border_inline(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	int32_t again = *ctx;
	css_error error = css__parse_border_left(c, vector, &again, result);

	if (error != CSS_OK)
		return error;
	return css__parse_border_right(c, vector, ctx, result);
}

/** Parse border-block. */
css_error css__parse_border_block(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	int32_t again = *ctx;
	css_error error = css__parse_border_top(c, vector, &again, result);

	if (error != CSS_OK)
		return error;
	return css__parse_border_bottom(c, vector, ctx, result);
}

/** Parse border-inline-color. */
css_error css__parse_border_inline_color(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_border_left_color,
		css__parse_border_right_color
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse border-block-color. */
css_error css__parse_border_block_color(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_border_top_color,
		css__parse_border_bottom_color
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse border-inline-style. */
css_error css__parse_border_inline_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_border_left_style,
		css__parse_border_right_style
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse border-block-style. */
css_error css__parse_border_block_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_border_top_style,
		css__parse_border_bottom_style
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse border-inline-width. */
css_error css__parse_border_inline_width(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_border_left_width,
		css__parse_border_right_width
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse border-block-width. */
css_error css__parse_border_block_width(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_border_top_width,
		css__parse_border_bottom_width
	};

	return parse_sides(c, vector, ctx, result, side, 2);
}

/** Parse inset. */
css_error css__parse_inset(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const css_prop_handler side[] = {
		css__parse_top, css__parse_right, css__parse_bottom,
		css__parse_left
	};

	return parse_sides(c, vector, ctx, result, side, 4);
}
