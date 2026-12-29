/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Styles with other sides, for vertical writing.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "select/computed.h"
#include "select/propget.h"
#include "select/propset.h"
#include "select/variables.h"

typedef uint8_t (*get_length)(const css_computed_style *style,
		css_fixed *length, css_unit *unit);
typedef css_error (*set_length)(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit);
typedef uint8_t (*get_colour)(const css_computed_style *style,
		css_color *color);
typedef css_error (*set_colour)(css_computed_style *style, uint8_t type,
		css_color color);
typedef uint8_t (*get_word)(const css_computed_style *style);
typedef css_error (*set_word)(css_computed_style *style, uint8_t type);

/** Lengths that belong to a side: top, right, bottom, left */
static const struct {
	get_length get[4];
	set_length set[4];
} side_lengths[] = {
	{ { get_margin_top, get_margin_right, get_margin_bottom,
			get_margin_left },
	{ set_margin_top, set_margin_right, set_margin_bottom,
			set_margin_left } },
	{ { get_padding_top, get_padding_right, get_padding_bottom,
			get_padding_left },
	{ set_padding_top, set_padding_right, set_padding_bottom,
			set_padding_left } },
	{ { get_border_top_width, get_border_right_width,
			get_border_bottom_width, get_border_left_width },
	{ set_border_top_width, set_border_right_width,
			set_border_bottom_width, set_border_left_width } },
	{ { get_top, get_right, get_bottom, get_left },
	{ set_top, set_right, set_bottom, set_left } }
};

/** Lengths that belong to an axis: from left to right, from top to bottom */
static const struct {
	get_length get[2];
	set_length set[2];
} axis_lengths[] = {
	{ { get_width, get_height }, { set_width, set_height } },
	{ { get_min_width, get_min_height },
			{ set_min_width, set_min_height } },
	{ { get_max_width, get_max_height },
			{ set_max_width, set_max_height } }
};

static const get_colour colour_get[4] = { get_border_top_color,
		get_border_right_color, get_border_bottom_color,
		get_border_left_color };
static const set_colour colour_set[4] = { set_border_top_color,
		set_border_right_color, set_border_bottom_color,
		set_border_left_color };
static const get_word style_get[4] = { get_border_top_style,
		get_border_right_style, get_border_bottom_style,
		get_border_left_style };
static const set_word style_set[4] = { set_border_top_style,
		set_border_right_style, set_border_bottom_style,
		set_border_left_style };

/* exported function documented in libcss/computed.h */
void css_writing_mode_sides(uint8_t mode, bool rtl, unsigned char side[4])
{
	static const unsigned char sides[][4] = {
		[CSS_WRITING_MODE_INHERIT] = { 0, 1, 2, 3 },
		[CSS_WRITING_MODE_HORIZONTAL_TB] = { 0, 1, 2, 3 },
		[CSS_WRITING_MODE_VERTICAL_RL] = { 1, 2, 3, 0 },
		[CSS_WRITING_MODE_VERTICAL_LR] = { 3, 2, 1, 0 },
		[CSS_WRITING_MODE_SIDEWAYS_RL] = { 1, 2, 3, 0 },
		[CSS_WRITING_MODE_SIDEWAYS_LR] = { 3, 0, 1, 2 }
	};

	memcpy(side, sides[mode], 4);
	if (rtl) {
		side[1] = sides[mode][3];
		side[3] = sides[mode][1];
	}
}

/** Turn a ratio like "auto 4 / 3" around. */
static css_error turn_ratio(css_computed_style *style)
{
	lwc_string *text = NULL, *turned;
	const char *s, *slash;
	char other[96];
	int start, length;

	if (get_aspect_ratio(style, &text) != CSS_VALUE_TEXT_SET ||
			text == NULL)
		return CSS_OK;
	s = lwc_string_data(text);
	slash = strchr(s, '/');
	start = strncmp(s, "auto ", 5) == 0 ? 5 : 0;
	if (slash == NULL && s[start] >= 'a')
		return CSS_OK;
	length = slash == NULL ? (int) strlen(s + start) :
			(int) (slash - s) - start;
	while (length > 0 && s[start + length - 1] == ' ')
		length--;
	if (snprintf(other, sizeof(other), "%.*s%s / %.*s", start, s,
			slash == NULL ? "1" : slash + 1 +
			strspn(slash + 1, " "), length, s + start) >=
			(int) sizeof(other))
		return CSS_OK;
	if (lwc_intern_string(other, strlen(other), &turned) != lwc_error_ok)
		return CSS_NOMEM;
	set_aspect_ratio(style, CSS_VALUE_TEXT_SET, turned);
	lwc_string_unref(turned);
	return CSS_OK;
}

/** Swap the sizes that contain gives to a box. */
static void turn_intrinsic(const css_computed_style *style,
		css_computed_style *turned)
{
	lwc_string *width = NULL, *height = NULL;
	uint8_t wide = get_contain_intrinsic_width(style, &width);
	uint8_t high = get_contain_intrinsic_height(style, &height);

	set_contain_intrinsic_width(turned, high, height);
	set_contain_intrinsic_height(turned, wide, width);
}

/* exported function documented in libcss/computed.h */
css_error css_computed_style_turn(const css_computed_style *style,
		const unsigned char from[4], css_computed_style **result)
{
	css_computed_style *turned;
	css_fixed length;
	css_color colour;
	css_unit unit;
	css_error error;
	uint8_t type;
	size_t i, j;

	error = css__computed_style_clone(style, &turned);
	if (error != CSS_OK)
		return error;
	turned->variables = css__variables_ref(style->variables);
	turned->own = css__variables_ref(style->own);
	for (i = 0; i < sizeof(side_lengths) / sizeof(*side_lengths); i++) {
		for (j = 0; j < 4; j++) {
			length = 0;
			unit = CSS_UNIT_PX;
			type = side_lengths[i].get[from[j]](style, &length,
					&unit);
			side_lengths[i].set[j](turned, type, length, unit);
		}
	}
	for (j = 0; j < 4; j++) {
		colour = 0;
		type = colour_get[from[j]](style, &colour);
		colour_set[j](turned, type, colour);
		style_set[j](turned, style_get[from[j]](style));
	}
	if ((from[0] & 1) != 0) {
		for (i = 0; i < sizeof(axis_lengths) / sizeof(*axis_lengths);
				i++) {
			for (j = 0; j < 2; j++) {
				length = 0;
				unit = CSS_UNIT_PX;
				type = axis_lengths[i].get[1 - j](style,
						&length, &unit);
				axis_lengths[i].set[j](turned, type, length,
						unit);
			}
		}
		set_overflow_x(turned, get_overflow_y(style));
		set_overflow_y(turned, get_overflow_x(style));
		turn_intrinsic(style, turned);
		error = turn_ratio(turned);
		if (error != CSS_OK) {
			css_computed_style_destroy(turned);
			return error;
		}
	}
	*result = turned;
	return CSS_OK;
}
