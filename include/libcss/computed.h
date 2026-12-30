/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#ifndef libcss_computed_h_
#define libcss_computed_h_

#ifdef __cplusplus
extern "C"
{
#endif

#include <libwapcaplet/libwapcaplet.h>

#include <libcss/errors.h>
#include <libcss/functypes.h>
#include <libcss/properties.h>
#include <libcss/types.h>
#include <libcss/unit.h>

struct css_hint;
struct css_select_handler;

typedef struct css_computed_counter {
	lwc_string *name;
	int32_t value; /**< a whole number */
	bool reversed; /**< the counter goes down for list items */
	bool automatic; /**< the start of a reversed counter is not given */
} css_computed_counter;

typedef struct css_computed_clip_rect {
	css_fixed top;
	css_fixed right;
	css_fixed bottom;
	css_fixed left;

	css_unit tunit;
	css_unit runit;
	css_unit bunit;
	css_unit lunit;

	bool top_auto;
	bool right_auto;
	bool bottom_auto;
	bool left_auto;
} css_computed_clip_rect;

enum css_computed_content_type {
	CSS_COMPUTED_CONTENT_NONE		= 0,
	CSS_COMPUTED_CONTENT_STRING		= 1,
	CSS_COMPUTED_CONTENT_URI		= 2,
	CSS_COMPUTED_CONTENT_COUNTER		= 3,
	CSS_COMPUTED_CONTENT_COUNTERS		= 4,
	CSS_COMPUTED_CONTENT_ATTR		= 5,
	CSS_COMPUTED_CONTENT_OPEN_QUOTE		= 6,
	CSS_COMPUTED_CONTENT_CLOSE_QUOTE	= 7,
	CSS_COMPUTED_CONTENT_NO_OPEN_QUOTE	= 8,
	CSS_COMPUTED_CONTENT_NO_CLOSE_QUOTE	= 9,
	CSS_COMPUTED_CONTENT_ALT		= 10 /**< alternative text follows */
};

typedef struct css_computed_content_item {
	uint8_t type;
	union {
		lwc_string *string;
		lwc_string *uri;
		lwc_string *attr;
		struct {
			lwc_string *name;
			uint8_t style;
			lwc_string *text; /**< name of the style or NULL */
		} counter;
		struct {
			lwc_string *name;
			lwc_string *sep;
			uint8_t style;
			lwc_string *text; /**< name of the style or NULL */
		} counters;
	} data;
} css_computed_content_item;

css_error css_computed_style_destroy(css_computed_style *style);

/** Hold a style. css_computed_style_destroy() lets it go. */
css_computed_style *css_computed_style_ref(const css_computed_style *style);

lwc_string *css_computed_custom_property(const css_computed_style *style,
		lwc_string *name);

/** Tell if a style has a value of an animation-* or transition-* property */
bool css_computed_has_animation(const css_computed_style *style);

/**
 * Get the value of an animation-* or transition-* property.
 *
 * \param style  The style
 * \param name   Name of the longhand
 * \return The value, which belongs to the style, or NULL for the initial one
 */
lwc_string *css_computed_animation(const css_computed_style *style,
		const char *name);

/**
 * Check a value of an animation-* or transition-* longhand.
 *
 * \param property  Name of the property
 * \param text      The value
 * \param len       Length of the value
 * \param value     Updated to the value in its usual form, with a reference
 * \return CSS_OK on success, CSS_INVALID if the value is not valid,
 *         appropriate error otherwise
 */
css_error css_animation_normalise(const char *property, const char *text,
		size_t len, lwc_string **value);

css_error css_computed_style_compose(
		const css_computed_style *restrict parent,
		const css_computed_style *restrict child,
		const css_unit_ctx *unit_ctx,
		css_computed_style **restrict result);

/******************************************************************************
 * speciality formatters                                                      *
 ******************************************************************************/

/**
 * Format the value of a counter.
 *
 * \param[in] type            counter style, from css_list_style_type_e
 * \param[in] text            name of the style or symbols(), or NULL
 * \param[in] value           The value to format
 * \param[in] affixes         whether to add the prefix and suffix of the style
 * \param[out] buffer         The buffer to recive the formatted value
 * \param[in] buffer_length   The length of \a buffer
 * \param[out] format_length  The length of the formatted value. It can be larger
 *                            than the buffer, then the value was cut.
 * \return CSS_OK on success, CSS_INVALID if the type has no text
 */
css_error css_format_counter(uint8_t type, lwc_string *text, int value,
		bool affixes, char *buffer, size_t buffer_length,
		size_t *format_length);

/**
 * Format a value into a text string controled by a list style
 *
 * \param[in] style The computed style to use for formatting
 * \param[in] value The value to format
 * \param[out] buffer The buffer to recive the formatted result
 * \param[in] buffer_length The length of the buffer
 * \param[out] format_length The complete length of the formatted result which
 *                             may exceed buffer_length in which case the
 *                             buffer data will not be complete.
 * \return CSS_OK on success and the buffer and format_length updated
 */
css_error css_computed_format_list_style(
		const css_computed_style *style,
		int value,
		char *buffer,
		size_t buffer_length,
		size_t *format_length);

/******************************************************************************
 * Property accessors                                                         *
 ******************************************************************************/

uint8_t css_computed_letter_spacing(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_outline_color(
		const css_computed_style *style, css_color *color);

uint8_t css_computed_outline_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_border_spacing(
		const css_computed_style *style,
		css_fixed *hlength, css_unit *hunit,
		css_fixed *vlength, css_unit *vunit);

uint8_t css_computed_word_spacing(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_counter_increment(
		const css_computed_style *style,
		const css_computed_counter **counters);

uint8_t css_computed_counter_set(
		const css_computed_style *style,
		const css_computed_counter **counters);

uint8_t css_computed_counter_reset(
		const css_computed_style *style,
		const css_computed_counter **counters);

uint8_t css_computed_cursor(
		const css_computed_style *style,
		lwc_string ***urls);

uint8_t css_computed_clip(
		const css_computed_style *style,
		css_computed_clip_rect *rect);

uint8_t css_computed_content(
		const css_computed_style *style,
		const css_computed_content_item **content);

uint8_t css_computed_vertical_align(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_font_size(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_border_top_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_border_right_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_border_bottom_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_border_left_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

/**
 * Get a top border width in device pixels.
 *
 * \param[in]  style     A computed style.
 * \param[in]  unit_ctx  Unit conversion context.
 * \param[out] px_out    Returns the border width in device pixels if and
 *                       only if the call returns CSS_BORDER_WIDTH_WIDTH.
 * \return CSS_BORDER_WIDTH_WIDTH, or CSS_BORDER_WIDTH_INHERIT for a style
 *         that has not been composed.
 */
uint8_t css_computed_border_top_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int *px_out);

/**
 * Get a right border width in device pixels.
 *
 * \param[in]  style     A computed style.
 * \param[in]  unit_ctx  Unit conversion context.
 * \param[out] px_out    Returns the border width in device pixels if and
 *                       only if the call returns CSS_BORDER_WIDTH_WIDTH.
 * \return CSS_BORDER_WIDTH_WIDTH, or CSS_BORDER_WIDTH_INHERIT for a style
 *         that has not been composed.
 */
uint8_t css_computed_border_right_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int *px_out);

/**
 * Get a bottom border width in device pixels.
 *
 * \param[in]  style     A computed style.
 * \param[in]  unit_ctx  Unit conversion context.
 * \param[out] px_out    Returns the border width in device pixels if and
 *                       only if the call returns CSS_BORDER_WIDTH_WIDTH.
 * \return CSS_BORDER_WIDTH_WIDTH, or CSS_BORDER_WIDTH_INHERIT for a style
 *         that has not been composed.
 */
uint8_t css_computed_border_bottom_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int *px_out);

/**
 * Get a left border width in device pixels.
 *
 * \param[in]  style     A computed style.
 * \param[in]  unit_ctx  Unit conversion context.
 * \param[out] px_out    Returns the border width in device pixels if and
 *                       only if the call returns CSS_BORDER_WIDTH_WIDTH.
 * \return CSS_BORDER_WIDTH_WIDTH, or CSS_BORDER_WIDTH_INHERIT for a style
 *         that has not been composed.
 */
uint8_t css_computed_border_left_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int *px_out);

uint8_t css_computed_background_image(
		const css_computed_style *style,
		lwc_string **url);

/*
 * Properties for drawing boxes that are kept as text, see
 * src/parse/properties/layers.c. The text is NULL for the usual value.
 * For background_images, background_positions and background_repeats it is
 * NULL when the simple property without s has the whole value.
 */
uint8_t css_computed_background_attachment(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_background_size(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_background_origin(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_background_clip(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_border_top_left_radius(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_border_top_right_radius(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_border_bottom_right_radius(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_border_bottom_left_radius(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_box_shadow(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_background_images(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_background_positions(
		const css_computed_style *style,
		lwc_string **text);
uint8_t css_computed_background_repeats(
		const css_computed_style *style,
		lwc_string **text);

uint8_t css_computed_color(
		const css_computed_style *style,
		css_color *color);

uint8_t css_computed_list_style_image(
		const css_computed_style *style,
		lwc_string **url);

uint8_t css_computed_quotes(
		const css_computed_style *style,
		lwc_string ***quotes);

/**
 * Get an inset the way it was given, without what the position makes of it.
 *
 * \param style   The style
 * \param side    0 for top, 1 for right, 2 for bottom, 3 for left
 * \param length  Updated to the length
 * \param unit    Updated to its unit
 * \return CSS_TOP_AUTO or CSS_TOP_SET, which are the same for all sides
 */
uint8_t css_computed_inset(
		const css_computed_style *style, int side,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_top(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_right(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_bottom(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_left(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_border_top_color(
		const css_computed_style *style,
		css_color *color);

uint8_t css_computed_border_right_color(
		const css_computed_style *style,
		css_color *color);

uint8_t css_computed_border_bottom_color(
		const css_computed_style *style,
		css_color *color);

uint8_t css_computed_border_left_color(
		const css_computed_style *style,
		css_color *color);

uint8_t css_computed_box_sizing(
		const css_computed_style *style);

uint8_t css_computed_height(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_line_height(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_background_color(
		const css_computed_style *style,
		css_color *color);

uint8_t css_computed_z_index(
		const css_computed_style *style,
		int32_t *z_index);

uint8_t css_computed_margin_top(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_margin_right(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_margin_bottom(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_margin_left(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_border_collapse(
		const css_computed_style *style);

uint8_t css_computed_caption_side(
		const css_computed_style *style);

uint8_t css_computed_direction(
		const css_computed_style *style);

uint8_t css_computed_max_height(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_max_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

/**
 * Get the width property value in device pixels.
 *
 * \note  If available_px is set to a negative number (invalid) then,
 *        if the computation would have required a valid available
 *        width, it will return CSS_WIDTH_AUTO.
 *
 * This will resolve `calc()` expressions to used values.
 *
 * \param[in]  style         A computed style.
 * \param[in]  unit_ctx      Unit conversion context.
 * \param[in]  available_px  The available width in pixels.
 * \param[out] px_out        Returns width in pixels if and only if the
 *                           call returns CSS_WIDTH_SET.
 * \return CSS_WIDTH_SET or CSS_WIDTH_AUTO.
 */
uint8_t css_computed_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int available_px,
		int *px_out);

uint8_t css_computed_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_empty_cells(
		const css_computed_style *style);

uint8_t css_computed_float(
		const css_computed_style *style);

uint8_t css_computed_writing_mode(
		const css_computed_style *style);

/**
 * Get the physical sides of a writing mode.
 *
 * \param mode  Writing mode
 * \param rtl   Whether the inline direction is right to left
 * \param side  Updated to the side that is the start of the lines, the end of
 *              each line, the end of the lines and the start of each line.
 *              Sides are counted from 0: top, right, bottom, left.
 */
void css_writing_mode_sides(uint8_t mode, bool rtl, unsigned char side[4]);

/**
 * Make a style with other sides, for the layout of vertical text.
 *
 * \param style   Computed style
 * \param from    For each side of the result, the side of the style that is
 *                there
 * \param result  Updated to the new style, owned by the client. It is not
 *                shared with other styles that are the same.
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_computed_style_turn(const css_computed_style *style,
		const unsigned char from[4], css_computed_style **result);

uint8_t css_computed_font_style(
		const css_computed_style *style);

/**
 * Whether the style leaves the least width or height of an item to the layout.
 */
bool css_computed_min_is_auto(const css_computed_style *style, bool height);
uint8_t css_computed_min_height(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

/**
 * Whether top, right, bottom, left, min-width or min-height was auto before
 * it was replaced by the value it stands for. False for other properties.
 */
bool css_computed_is_auto(const css_computed_style *style, const char *name);

uint8_t css_computed_min_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_background_repeat(
		const css_computed_style *style);

uint8_t css_computed_clear(
		const css_computed_style *style);

uint8_t css_computed_padding_top(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_padding_right(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_padding_bottom(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_padding_left(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_overflow_x(
		const css_computed_style *style);

uint8_t css_computed_overflow_y(
		const css_computed_style *style);

/** Kinds of containment */
enum {
	CSS_CONTAINS_SIZE = 1,
	CSS_CONTAINS_INLINE_SIZE = 2,
	CSS_CONTAINS_LAYOUT = 4,
	CSS_CONTAINS_STYLE = 8,
	CSS_CONTAINS_PAINT = 16
};

/** Get the kinds of containment that contain and content-visibility give. */
uint32_t css_computed_containment(
		const css_computed_style *style);

/** Get overflow without what contain makes of it. */
uint8_t css_computed_own_overflow_x(
		const css_computed_style *style);

/** Get overflow without what contain makes of it. */
uint8_t css_computed_own_overflow_y(
		const css_computed_style *style);

uint8_t css_computed_position(
		const css_computed_style *style);

uint8_t css_computed_opacity(
		const css_computed_style *style,
		css_fixed *opacity);

uint8_t css_computed_fill_opacity(
		const css_computed_style *style,
		css_fixed *fill_opacity);

uint8_t css_computed_stroke_opacity(
		const css_computed_style *style,
		css_fixed *stroke_opacity);

uint8_t css_computed_text_transform(
		const css_computed_style *style);

uint8_t css_computed_text_indent(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_white_space_collapse(
		const css_computed_style *style);

uint8_t css_computed_text_wrap_mode(
		const css_computed_style *style);

uint8_t css_computed_white_space(
		const css_computed_style *style);

uint8_t css_computed_background_position(
		const css_computed_style *style,
		css_fixed *hlength, css_unit *hunit,
		css_fixed *vlength, css_unit *vunit);

uint8_t css_computed_break_after(
		const css_computed_style *style);

uint8_t css_computed_break_before(
		const css_computed_style *style);

uint8_t css_computed_break_inside(
		const css_computed_style *style);

uint8_t css_computed_column_count(
		const css_computed_style *style,
		int32_t *column_count);

uint8_t css_computed_column_fill(
		const css_computed_style *style);

uint8_t css_computed_column_gap(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_column_rule_color(
		const css_computed_style *style,
		css_color *color);

uint8_t css_computed_column_rule_style(
		const css_computed_style *style);

uint8_t css_computed_column_rule_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_column_span(
		const css_computed_style *style);

uint8_t css_computed_column_width(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_row_gap(
		const css_computed_style *style,
		css_fixed *length, css_unit *unit);

uint8_t css_computed_display(
		const css_computed_style *style, bool root);

uint8_t css_computed_display_static(
		const css_computed_style *style);

uint8_t css_computed_font_variant(
		const css_computed_style *style);

uint8_t css_computed_text_decoration(
		const css_computed_style *style);

uint8_t css_computed_font_family(
		const css_computed_style *style,
		lwc_string ***names);

uint8_t css_computed_border_top_style(
		const css_computed_style *style);

uint8_t css_computed_border_right_style(
		const css_computed_style *style);

uint8_t css_computed_border_bottom_style(
		const css_computed_style *style);

uint8_t css_computed_border_left_style(
		const css_computed_style *style);

/** Get the weight of the font, from 1 to 1000. */
css_fixed css_computed_font_weight(
		const css_computed_style *style);

/** Properties of fonts that are kept as text */
enum css_font_text {
	CSS_FONT_TEXT_KERNING,
	CSS_FONT_TEXT_FEATURES,
	CSS_FONT_TEXT_AXES,
	CSS_FONT_TEXT_OPTICAL,
	CSS_FONT_TEXT_LIGATURES,
	CSS_FONT_TEXT_CAPS,
	CSS_FONT_TEXT_ALTERNATES,
	CSS_FONT_TEXT_NUMERIC,
	CSS_FONT_TEXT_EAST_ASIAN,
	CSS_FONT_TEXT_POSITION,
	CSS_FONT_TEXT_EMOJI,
	CSS_FONT_TEXT_STRETCH,
	CSS_FONT_TEXT_ADJUST,
	CSS_FONT_TEXT_SYSTEM,
	CSS_FONT_TEXT_BOLD,
	CSS_FONT_TEXT_SLANT,
	CSS_FONT_TEXT_SMALL,
	CSS_FONT_TEXT_RAISED,
	CSS_FONT_TEXT_LANGUAGE,
	CSS_FONT_TEXT_COUNT
};

/**
 * Get the properties of the font that are kept as text, all at once.
 *
 * \param style  The style
 * \param texts  Updated to the values, NULL for initial ones
 * \return whether one of them is not NULL
 */
bool css_computed_font_texts(const css_computed_style *style,
		lwc_string *texts[CSS_FONT_TEXT_COUNT]);

/** Get the slant of an oblique font in degrees, 0 for other styles. */
css_fixed css_computed_font_angle(
		const css_computed_style *style);

/** Get the string or the name of a list-style-type, or NULL. */
lwc_string *css_computed_list_style_text(
		const css_computed_style *style);

uint8_t css_computed_list_style_type(
		const css_computed_style *style);

uint8_t css_computed_outline_style(
		const css_computed_style *style);

uint8_t css_computed_table_layout(
		const css_computed_style *style);

uint8_t css_computed_unicode_bidi(
		const css_computed_style *style);

uint8_t css_computed_visibility(
		const css_computed_style *style);

uint8_t css_computed_list_style_position(
		const css_computed_style *style);

uint8_t css_computed_text_align(
		const css_computed_style *style);

uint8_t css_computed_page_break_after(
		const css_computed_style *style);

uint8_t css_computed_page_break_before(
		const css_computed_style *style);

uint8_t css_computed_page_break_inside(
		const css_computed_style *style);

uint8_t css_computed_orphans(
		const css_computed_style *style,
		int32_t *orphans);

uint8_t css_computed_widows(
		const css_computed_style *style,
		int32_t *widows);

uint8_t css_computed_align_content(
		const css_computed_style *style);

uint8_t css_computed_align_items(
		const css_computed_style *style);

uint8_t css_computed_justify_items(
		const css_computed_style *style);

uint8_t css_computed_justify_self(
		const css_computed_style *style);

/*
 * The values of these properties are text in its usual form. NULL stands for
 * the initial value.
 */
lwc_string *css_computed_grid_template_columns(
		const css_computed_style *style);
lwc_string *css_computed_grid_template_rows(
		const css_computed_style *style);
lwc_string *css_computed_grid_template_areas(
		const css_computed_style *style);
lwc_string *css_computed_grid_auto_columns(
		const css_computed_style *style);
lwc_string *css_computed_grid_auto_rows(
		const css_computed_style *style);
lwc_string *css_computed_grid_auto_flow(
		const css_computed_style *style);
lwc_string *css_computed_grid_column_start(
		const css_computed_style *style);
lwc_string *css_computed_grid_column_end(
		const css_computed_style *style);
lwc_string *css_computed_grid_row_start(
		const css_computed_style *style);
lwc_string *css_computed_grid_row_end(
		const css_computed_style *style);
lwc_string *css_computed_transform(
		const css_computed_style *style);
lwc_string *css_computed_transform_origin(
		const css_computed_style *style);
lwc_string *css_computed_translate(
		const css_computed_style *style);
lwc_string *css_computed_rotate(
		const css_computed_style *style);
lwc_string *css_computed_scale(
		const css_computed_style *style);
lwc_string *css_computed_aspect_ratio(
		const css_computed_style *style);
lwc_string *css_computed_object_fit(
		const css_computed_style *style);
lwc_string *css_computed_object_position(
		const css_computed_style *style);
lwc_string *css_computed_text_overflow(
		const css_computed_style *style);
lwc_string *css_computed_overflow_wrap(
		const css_computed_style *style);
lwc_string *css_computed_word_break(
		const css_computed_style *style);
lwc_string *css_computed_pointer_events(
		const css_computed_style *style);
lwc_string *css_computed_mix_blend_mode(
		const css_computed_style *style);
lwc_string *css_computed_isolation(
		const css_computed_style *style);
lwc_string *css_computed_appearance(
		const css_computed_style *style);
lwc_string *css_computed_line_clamp(
		const css_computed_style *style);
lwc_string *css_computed_text_orientation(
		const css_computed_style *style);
lwc_string *css_computed_scrollbar_width(
		const css_computed_style *style);
lwc_string *css_computed_clip_path(
		const css_computed_style *style);
lwc_string *css_computed_filter(
		const css_computed_style *style);
lwc_string *css_computed_backdrop_filter(
		const css_computed_style *style);
lwc_string *css_computed_mask_origin(
		const css_computed_style *style);
lwc_string *css_computed_mask_clip(
		const css_computed_style *style);
lwc_string *css_computed_mask_mode(
		const css_computed_style *style);
lwc_string *css_computed_will_change(
		const css_computed_style *style);
lwc_string *css_computed_mask_composite(
		const css_computed_style *style);
lwc_string *css_computed_background_blend_mode(
		const css_computed_style *style);
lwc_string *css_computed_text_fill_color(
		const css_computed_style *style);
lwc_string *css_computed_mask_image(
		const css_computed_style *style);
lwc_string *css_computed_mask_position(
		const css_computed_style *style);
lwc_string *css_computed_mask_size(
		const css_computed_style *style);
lwc_string *css_computed_mask_repeat(
		const css_computed_style *style);
lwc_string *css_computed_container_name(
		const css_computed_style *style);
lwc_string *css_computed_container_type(
		const css_computed_style *style);

lwc_string *css_computed_text_align_last(
		const css_computed_style *style);

lwc_string *css_computed_text_justify(
		const css_computed_style *style);

lwc_string *css_computed_tab_size(
		const css_computed_style *style);

lwc_string *css_computed_line_break(
		const css_computed_style *style);

lwc_string *css_computed_hyphens(
		const css_computed_style *style);

lwc_string *css_computed_hyphenate_character(
		const css_computed_style *style);

lwc_string *css_computed_text_wrap_style(
		const css_computed_style *style);

lwc_string *css_computed_text_indent_lines(
		const css_computed_style *style);

lwc_string *css_computed_text_decoration_style(
		const css_computed_style *style);

lwc_string *css_computed_text_decoration_color(
		const css_computed_style *style);

lwc_string *css_computed_text_decoration_thickness(
		const css_computed_style *style);

lwc_string *css_computed_text_decoration_skip_ink(
		const css_computed_style *style);

lwc_string *css_computed_text_shadow(
		const css_computed_style *style);

lwc_string *css_computed_text_decoration_inset(
		const css_computed_style *style);

lwc_string *css_computed_text_underline_offset(
		const css_computed_style *style);

lwc_string *css_computed_text_underline_position(
		const css_computed_style *style);

lwc_string *css_computed_text_emphasis_style(
		const css_computed_style *style);

lwc_string *css_computed_text_emphasis_color(
		const css_computed_style *style);

lwc_string *css_computed_text_emphasis_position(
		const css_computed_style *style);
lwc_string *css_computed_contain(
		const css_computed_style *style);
lwc_string *css_computed_contain_intrinsic_width(
		const css_computed_style *style);
lwc_string *css_computed_contain_intrinsic_height(
		const css_computed_style *style);
lwc_string *css_computed_scroll_behavior(
		const css_computed_style *style);
lwc_string *css_computed_scroll_margin_top(
		const css_computed_style *style);
lwc_string *css_computed_scroll_margin_right(
		const css_computed_style *style);
lwc_string *css_computed_scroll_margin_bottom(
		const css_computed_style *style);
lwc_string *css_computed_scroll_margin_left(
		const css_computed_style *style);
lwc_string *css_computed_scroll_padding_top(
		const css_computed_style *style);
lwc_string *css_computed_scroll_padding_right(
		const css_computed_style *style);
lwc_string *css_computed_scroll_padding_bottom(
		const css_computed_style *style);
lwc_string *css_computed_scroll_padding_left(
		const css_computed_style *style);
lwc_string *css_computed_perspective(
		const css_computed_style *style);
lwc_string *css_computed_perspective_origin(
		const css_computed_style *style);
lwc_string *css_computed_backface_visibility(
		const css_computed_style *style);
lwc_string *css_computed_transform_style(
		const css_computed_style *style);
lwc_string *css_computed_transform_box(
		const css_computed_style *style);
lwc_string *css_computed_scrollbar_gutter(
		const css_computed_style *style);
lwc_string *css_computed_overflow_clip_margin(
		const css_computed_style *style);
lwc_string *css_computed_caret_color(
		const css_computed_style *style);
lwc_string *css_computed_image_orientation(
		const css_computed_style *style);
lwc_string *css_computed_user_select(
		const css_computed_style *style);
lwc_string *css_computed_resize(
		const css_computed_style *style);
lwc_string *css_computed_outline_offset(
		const css_computed_style *style);
lwc_string *css_computed_accent_color(
		const css_computed_style *style);
lwc_string *css_computed_field_sizing(
		const css_computed_style *style);
lwc_string *css_computed_baseline_source(
		const css_computed_style *style);
lwc_string *css_computed_border_image_source(
		const css_computed_style *style);
lwc_string *css_computed_border_image_slice(
		const css_computed_style *style);
lwc_string *css_computed_border_image_width(
		const css_computed_style *style);
lwc_string *css_computed_border_image_outset(
		const css_computed_style *style);
lwc_string *css_computed_border_image_repeat(
		const css_computed_style *style);
lwc_string *css_computed_content_visibility(
		const css_computed_style *style);
lwc_string *css_computed_text_box_trim(
		const css_computed_style *style);
lwc_string *css_computed_text_box_edge(
		const css_computed_style *style);

/** Get CSS_ALIGN_SAFE, CSS_ALIGN_UNSAFE or 0 for an alignment property. */
uint8_t css_computed_align_overflow(const css_computed_style *style,
		enum css_properties_e property);
lwc_string *css_computed_font_kerning(
		const css_computed_style *style);
lwc_string *css_computed_font_feature_settings(
		const css_computed_style *style);
lwc_string *css_computed_font_variation_settings(
		const css_computed_style *style);
lwc_string *css_computed_font_optical_sizing(
		const css_computed_style *style);
lwc_string *css_computed_font_variant_ligatures(
		const css_computed_style *style);
lwc_string *css_computed_font_variant_caps(
		const css_computed_style *style);
lwc_string *css_computed_font_variant_alternates(
		const css_computed_style *style);
lwc_string *css_computed_font_variant_numeric(
		const css_computed_style *style);
lwc_string *css_computed_font_variant_east_asian(
		const css_computed_style *style);
lwc_string *css_computed_font_variant_position(
		const css_computed_style *style);
lwc_string *css_computed_font_variant_emoji(
		const css_computed_style *style);
lwc_string *css_computed_font_stretch(
		const css_computed_style *style);
lwc_string *css_computed_font_size_adjust(
		const css_computed_style *style);
lwc_string *css_computed_font_language_override(
		const css_computed_style *style);
lwc_string *css_computed_font_palette(
		const css_computed_style *style);
lwc_string *css_computed_font_synthesis_weight(
		const css_computed_style *style);
lwc_string *css_computed_font_synthesis_style(
		const css_computed_style *style);
lwc_string *css_computed_font_synthesis_small_caps(
		const css_computed_style *style);
lwc_string *css_computed_font_synthesis_position(
		const css_computed_style *style);
lwc_string *css_computed_content_language(
		const css_computed_style *style);

uint8_t css_computed_align_self(
		const css_computed_style *style);

uint8_t css_computed_flex_basis(
		const css_computed_style *style,
		css_fixed *length,
		css_unit *unit);

uint8_t css_computed_flex_direction(
		const css_computed_style *style);

uint8_t css_computed_flex_grow(
		const css_computed_style *style,
		css_fixed *number);

uint8_t css_computed_flex_shrink(
		const css_computed_style *style,
		css_fixed *number);

uint8_t css_computed_flex_wrap(
		const css_computed_style *style);

uint8_t css_computed_justify_content(
		const css_computed_style *style);

uint8_t css_computed_order(
		const css_computed_style *style,
		int32_t *order);

#ifdef __cplusplus
}
#endif

#endif
