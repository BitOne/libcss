/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#include <string.h>

#include "select/arena.h"
#include "select/calc.h"
#include "select/computed.h"
#include "select/matched.h"
#include "select/dispatch.h"
#include "select/helpers.h"
#include "select/propget.h"
#include "select/variables.h"
#include "select/propset.h"
#include "select/unit.h"
#include "utils/utils.h"

bool css__ex_is_used;

/** The style that is made absolute, to measure its font if it uses ex */
static struct {
	const css_computed_style *style;
	const css_unit_ctx *unit_ctx;
} ex_asked;

/** Get the size of an ex, which is measured when it is needed first. */
static const css_hint_length *measured_ex(const css_hint_length *ex_size)
{
	css_hint_length *size = (css_hint_length *) ex_size;

	if (size->unit == CSS_UNIT_EX) {
		size->value = ex_asked.unit_ctx->measure(
				ex_asked.unit_ctx->pw, ex_asked.style,
				CSS_UNIT_EX);
		size->unit = CSS_UNIT_PX;
	}
	return size;
}

static css_error compute_absolute_color(css_computed_style *style,
		uint8_t (*get)(const css_computed_style *style,
				css_color *color),
		css_error (*set)(css_computed_style *style,
				uint8_t type, css_color color));
static css_error compute_border_colors(css_computed_style *style);

static css_error compute_absolute_border_width(css_computed_style *style,
		const css_hint_length *ex_size);
static css_error compute_absolute_border_side_width(css_computed_style *style,
		const css_hint_length *ex_size,
		uint8_t (*get)(const css_computed_style *style,
				css_fixed *len, css_unit *unit),
		css_error (*set)(css_computed_style *style, uint8_t type,
				css_fixed len, css_unit unit));
static css_error compute_absolute_sides(css_computed_style *style,
		const css_hint_length *ex_size);
static css_error compute_absolute_gap(css_computed_style *style,
		const css_hint_length *ex_size,
		uint8_t (*get)(const css_computed_style *style,
				css_fixed *len, css_unit *unit),
		css_error (*set)(css_computed_style *style, uint8_t type,
				css_fixed len, css_unit unit));
static css_error compute_absolute_clip(css_computed_style *style,
		const css_hint_length *ex_size);
static css_error compute_absolute_line_height(css_computed_style *style,
		const css_hint_length *ex_size);
static css_error compute_absolute_margins(css_computed_style *style,
		const css_hint_length *ex_size);
static css_error compute_absolute_padding(css_computed_style *style,
		const css_hint_length *ex_size);
static css_error compute_absolute_vertical_align(css_computed_style *style,
		const css_hint_length *ex_size);
static css_error compute_absolute_length(css_computed_style *style,
		const css_hint_length *ex_size,
		uint8_t (*get)(const css_computed_style *style,
				css_fixed *len, css_unit *unit),
		css_error (*set)(css_computed_style *style, uint8_t type,
				css_fixed len, css_unit unit));
static css_error compute_absolute_length_pair(css_computed_style *style,
		const css_hint_length *ex_size,
		uint8_t (*get)(const css_computed_style *style,
				css_fixed *len1, css_unit *unit1,
				css_fixed *len2, css_unit *unit2),
		css_error (*set)(css_computed_style *style, uint8_t type,
				css_fixed len1, css_unit unit1,
				css_fixed len2, css_unit unit2));


/**
 * Create a computed style
 *
 * \param result  Pointer to location to receive result
 * \return CSS_OK on success,
 *         CSS_NOMEM on memory exhaustion,
 *         CSS_BADPARM on bad parameters.
 */
css_error css__computed_style_create(css_computed_style **result, css_calculator *calc)
{
	css_computed_style *s;

	if (result == NULL)
		return CSS_BADPARM;

	s = calloc(1, sizeof(css_computed_style));
	if (s == NULL)
		return CSS_NOMEM;

	s->bin = UINT32_MAX;
	s->calc = css_calculator_ref(calc);

	*result = s;

	return CSS_OK;
}

/* exported function documented in libcss/computed.h */
css_computed_style *css_computed_style_ref(const css_computed_style *style)
{
	return css__computed_style_ref((css_computed_style *) style);
}

/**
 * Destroy a computed style
 *
 * \param style  Style to destroy
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_computed_style_destroy(css_computed_style *style)
{
	if (style == NULL)
		return CSS_BADPARM;

	if (style->count > 1) {
		style->count--;
		return CSS_OK;

	} else if (style->count == 1) {
		css__arena_remove_style(style);
	}

	if (style->counter_increment != NULL) {
		css_computed_counter *c;

		for (c = style->counter_increment; c->name != NULL; c++) {
			lwc_string_unref(c->name);
		}

		free(style->counter_increment);
	}

	if (style->counter_reset != NULL) {
		css_computed_counter *c;

		for (c = style->counter_reset; c->name != NULL; c++) {
			lwc_string_unref(c->name);
		}

		free(style->counter_reset);
	}

	if (style->counter_set != NULL) {
		css_computed_counter *c;

		for (c = style->counter_set; c->name != NULL; c++) {
			lwc_string_unref(c->name);
		}

		free(style->counter_set);
	}

	if (style->cursor != NULL) {
		lwc_string **s;

		for (s = style->cursor; *s != NULL; s++) {
			lwc_string_unref(*s);
		}

		free(style->cursor);
	}

	if (style->content != NULL) {
		css_computed_content_item *c;

		for (c = style->content;
				c->type != CSS_COMPUTED_CONTENT_NONE;
				c++) {
			switch (c->type) {
			case CSS_COMPUTED_CONTENT_STRING:
				lwc_string_unref(c->data.string);
				break;
			case CSS_COMPUTED_CONTENT_URI:
				lwc_string_unref(c->data.uri);
				break;
			case CSS_COMPUTED_CONTENT_ATTR:
				lwc_string_unref(c->data.attr);
				break;
			case CSS_COMPUTED_CONTENT_COUNTER:
				lwc_string_unref(c->data.counter.name);
				if (c->data.counter.text != NULL)
					lwc_string_unref(c->data.counter.text);
				break;
			case CSS_COMPUTED_CONTENT_COUNTERS:
				lwc_string_unref(c->data.counters.name);
				lwc_string_unref(c->data.counters.sep);
				if (c->data.counters.text != NULL)
					lwc_string_unref(c->data.counters.text);
				break;
			default:
				break;
			}
		}

		free(style->content);
	}

	if (style->font_family != NULL) {
		lwc_string **s;

		for (s = style->font_family; *s != NULL; s++) {
			lwc_string_unref(*s);
		}

		free(style->font_family);
	}

	if (style->quotes != NULL) {
		lwc_string **s;

		for (s = style->quotes; *s != NULL; s++) {
			lwc_string_unref(*s);
		}

		free(style->quotes);
	}


	if (style->calc != NULL)
		css_calculator_unref(style->calc);

	css__variables_unref(style->variables);
	css__variables_unref(style->own);

#include "select/autogenerated_destroy.inc"

	free(style);

	return CSS_OK;
}

/**
 * Populate a blank computed style with Initial values
 *
 * \param style    Computed style to populate
 * \param handler  Dispatch table of handler functions
 * \param pw       Client-specific private data for handler functions
 * \return CSS_OK on success.
 */
css_error css__computed_style_initialise(css_computed_style *style,
		css_select_handler *handler, void *pw)
{
	css_select_state state;
	uint32_t i;
	css_error error;

	if (style == NULL)
		return CSS_BADPARM;

	state.node = NULL;
	state.media = NULL;
	state.results = NULL;
	state.computed = style;
	state.handler = handler;
	state.pw = pw;

	for (i = 0; i < CSS_N_PROPERTIES; i++) {
		/* No need to initialise anything other than the normal
		 * properties -- the others are handled by the accessors */
		if (prop_dispatch[i].inherited == false) {
			error = prop_dispatch[i].initial(&state);
			if (error != CSS_OK)
				return error;
		}
	}

	return CSS_OK;
}

/**
 * Clone a computed style
 *
 * \param orig       Style to copy
 * \param clone_out  Returns cloned style on success
 * \return CSS_OK on success.
 */
css_error css__computed_style_clone(
		const css_computed_style *orig,
		css_computed_style **clone_out)
{
	css_error error;
	css_computed_style *clone;

	error = css__computed_style_create(&clone, orig->calc);
	if (error != CSS_OK) {
		return error;
	}

	for (size_t i = 0; i < CSS_N_PROPERTIES; i++) {
		error = prop_dispatch[i].copy(orig, clone);
		if (error != CSS_OK) {
			css_computed_style_destroy(clone);
			return error;
		}
	}

	*clone_out = clone;
	return CSS_OK;
}

/**
 * Compose two computed styles
 *
 * \param parent             Parent style
 * \param child              Child style
 * \param compute_font_size  Function to compute an absolute font size
 * \param pw                 Client data for compute_font_size
 * \param result             Updated to point to new composed style
 *                           Ownership passed to client.
 * \return CSS_OK on success, appropriate error otherwise.
 *
 * \pre \a parent is a fully composed style (thus has no inherited properties)
 */
css_error css_computed_style_compose(
		const css_computed_style *restrict parent,
		const css_computed_style *restrict child,
		const css_unit_ctx *unit_ctx,
		css_computed_style **restrict result)
{
	css_computed_style *composed;
	css_error error;
	size_t i;

	*result = css__composed_find(parent, child, unit_ctx);
	if (*result != NULL)
		return CSS_OK;

	/* TODO:
	 *   Make this function take a composition context, to allow us
	 *   to avoid the churn of unnecesaraly allocating and freeing
	 *   the memory to compose styles into.
	 */
	error = css__computed_style_create(&composed, child->calc);
	if (error != CSS_OK) {
		return error;
	}

	/* Iterate through the properties */
	for (i = 0; i < CSS_N_PROPERTIES; i++) {
		/* Compose the property */
		error = prop_dispatch[i].compose(parent, child, composed);
		if (error != CSS_OK)
			break;
	}

	composed->variables = css__variables_ref(child->variables != NULL ?
			child->variables : parent->variables);
	composed->own = css__variables_ref(child->own);

	/* Finally, compute absolute values for everything */
	error = css__compute_absolute_values(parent, composed, unit_ctx);
	if (error != CSS_OK) {
		return error;
	}

	*result = composed;
	error = css__arena_intern_style(result);
	if (error == CSS_OK)
		css__composed_keep(parent, child, unit_ctx, *result);
	return error;
}

/**
 * Get the value of a custom property
 *
 * \param style  The style
 * \param name   Name of the property, with the two dashes
 * \return The value, which belongs to the style, or NULL if there is none
 */
lwc_string *css_computed_custom_property(const css_computed_style *style,
		lwc_string *name)
{
	return css__variables_find(style->variables, name);
}

/* exported function documented in libcss/computed.h */
bool css_computed_has_animation(const css_computed_style *style)
{
	return style->own != NULL;
}

/* exported function documented in libcss/computed.h */
lwc_string *css_computed_animation(const css_computed_style *style,
		const char *name)
{
	uint32_t i;

	for (i = 0; style->own != NULL && i < style->own->count; i++)
		if (strcmp(lwc_string_data(style->own->item[i].name), name) ==
				0)
			return style->own->item[i].value;
	return NULL;
}

/******************************************************************************
 * Property accessors                                                         *
 ******************************************************************************/


uint8_t css_computed_letter_spacing(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_letter_spacing(style, length, unit);
}

uint8_t css_computed_outline_color(const css_computed_style *style,
		css_color *color)
{
	if (get_outline_color(style, color) == CSS_OUTLINE_COLOR_CURRENT_COLOR)
		css_computed_color(style, color);
	return CSS_OUTLINE_COLOR_COLOR;
}

uint8_t css_computed_outline_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	/* This property is in the uncommon block, so we need to handle
	 * absolute value calculation for initial value (medium) here. */
	if (get_outline_width(style, length, unit) == CSS_BORDER_WIDTH_MEDIUM) {
		*length = INTTOFIX(3);
		*unit = CSS_UNIT_PX;
	}

	return CSS_BORDER_WIDTH_WIDTH;
}

uint8_t css_computed_border_spacing(const css_computed_style *style,
		css_fixed *hlength, css_unit *hunit,
		css_fixed *vlength, css_unit *vunit)
{
	return get_border_spacing(style, hlength, hunit, vlength, vunit);
}

uint8_t css_computed_word_spacing(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_word_spacing(style, length, unit);
}

uint8_t css_computed_writing_mode(const css_computed_style *style)
{
	return get_writing_mode(style);
}

uint8_t css_computed_counter_increment(const css_computed_style *style,
		const css_computed_counter **counters)
{
	return get_counter_increment(style, counters);
}

uint8_t css_computed_counter_set(const css_computed_style *style,
		const css_computed_counter **counters)
{
	return get_counter_set(style, counters);
}

uint8_t css_computed_counter_reset(const css_computed_style *style,
		const css_computed_counter **counters)
{
	return get_counter_reset(style, counters);
}

uint8_t css_computed_cursor(const css_computed_style *style,
		lwc_string ***urls)
{
	return get_cursor(style, urls);
}

uint8_t css_computed_clip(const css_computed_style *style,
		css_computed_clip_rect *rect)
{
	return get_clip(style, rect);
}

uint8_t css_computed_content(const css_computed_style *style,
		const css_computed_content_item **content)
{
	return get_content(style, content);
}

uint8_t css_computed_vertical_align(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_vertical_align(style, length, unit);
}

uint8_t css_computed_font_size(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_font_size(style, length, unit);
}

uint8_t css_computed_border_top_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_border_top_width(style, length, unit);
}

uint8_t css_computed_border_right_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_border_right_width(style, length, unit);
}

uint8_t css_computed_border_bottom_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_border_bottom_width(style, length, unit);
}

uint8_t css_computed_border_left_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_border_left_width(style, length, unit);
}

/**
 * Get a border width in device pixels, snapped as a border width.
 *
 * \param[in]  style        A computed style.
 * \param[in]  unit_ctx     Unit conversion context.
 * \param[in]  get_width    Getter for the border side's width.
 * \param[in]  border_style The border side's style.
 * \param[out] px_out       Returns the width in device pixels if and only
 *                          if the call returns CSS_BORDER_WIDTH_WIDTH.
 * \return CSS_BORDER_WIDTH_WIDTH or CSS_BORDER_WIDTH_INHERIT.
 */
static uint8_t css_computed__border_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		uint8_t (*get_width)(const css_computed_style *style,
				css_fixed *len, css_unit *unit),
		uint8_t border_style,
		int *px_out)
{
	css_unit unit = CSS_UNIT_PX;
	css_fixed length = 0;
	css_fixed px;
	uint8_t type;

	type = get_width(style, &length, &unit);
	if (type != CSS_BORDER_WIDTH_WIDTH) {
		/* Keywords are resolved when the style is computed, so
		 * this is an uncomposed style. */
		return type;
	}

	if (border_style == CSS_BORDER_STYLE_NONE ||
	    border_style == CSS_BORDER_STYLE_HIDDEN) {
		*px_out = 0;
		return type;
	}

	px = css_unit_len2device_px(style, unit_ctx, length, unit);
	if (px <= 0) {
		*px_out = 0;
	} else if (px < F_1) {
		*px_out = 1;
	} else {
		*px_out = FIXTOINT(px);
	}

	return type;
}

uint8_t css_computed_border_top_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int *px_out)
{
	return css_computed__border_width_px(style, unit_ctx,
			get_border_top_width,
			get_border_top_style(style),
			px_out);
}

uint8_t css_computed_border_right_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int *px_out)
{
	return css_computed__border_width_px(style, unit_ctx,
			get_border_right_width,
			get_border_right_style(style),
			px_out);
}

uint8_t css_computed_border_bottom_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int *px_out)
{
	return css_computed__border_width_px(style, unit_ctx,
			get_border_bottom_width,
			get_border_bottom_style(style),
			px_out);
}

uint8_t css_computed_border_left_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int *px_out)
{
	return css_computed__border_width_px(style, unit_ctx,
			get_border_left_width,
			get_border_left_style(style),
			px_out);
}

uint8_t css_computed_background_image(const css_computed_style *style,
		lwc_string **url)
{
	return get_background_image(style, url);
}

/** Define the function that reads a property whose value is a text. */
#define TEXT_GETTER(name)						\
uint8_t css_computed_##name(const css_computed_style *style,		\
		lwc_string **text)					\
{									\
	return get_##name(style, text);					\
}

TEXT_GETTER(background_attachment)
TEXT_GETTER(background_size)
TEXT_GETTER(background_origin)
TEXT_GETTER(background_clip)
TEXT_GETTER(border_top_left_radius)
TEXT_GETTER(border_top_right_radius)
TEXT_GETTER(border_bottom_right_radius)
TEXT_GETTER(border_bottom_left_radius)
TEXT_GETTER(box_shadow)
TEXT_GETTER(background_images)
TEXT_GETTER(background_positions)
TEXT_GETTER(background_repeats)

uint8_t css_computed_color(const css_computed_style *style,
		css_color *color)
{
	return get_color(style, color);
}

uint8_t css_computed_list_style_image(const css_computed_style *style,
		lwc_string **url)
{
	return get_list_style_image(style, url);
}

uint8_t css_computed_quotes(const css_computed_style *style,
		lwc_string ***quotes)
{
	return get_quotes(style, quotes);
}

/* Exported function, documented in libcss/computed.h. */
uint8_t css_computed_inset(const css_computed_style *style, int side,
		css_fixed *length, css_unit *unit)
{
	return side == 0 ? get_top(style, length, unit) :
			side == 1 ? get_right(style, length, unit) :
			side == 2 ? get_bottom(style, length, unit) :
			get_left(style, length, unit);
}

uint8_t css_computed_top(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	uint8_t position = css_computed_position(style);
	uint8_t top = get_top(style, length, unit);

	/* Fix up, based on computed position */
	if (position == CSS_POSITION_STATIC) {
		/* Static -> auto */
		top = CSS_TOP_AUTO;

	} else if (position == CSS_POSITION_RELATIVE) {
		/* Relative -> follow $9.4.3 */

		if (top == CSS_TOP_AUTO) {
			css_fixed bottom_length;
			css_unit bottom_unit;

			uint8_t bottom = get_bottom(style,
					&bottom_length,
					&bottom_unit);

			if (bottom == CSS_BOTTOM_SET) {
				/* Top is auto, bottom is set, use `-bottom`. */
				if (bottom_unit == CSS_UNIT_CALC)
					return CSS_TOP_AUTO;
				*length = -bottom_length;
				*unit = bottom_unit;
			} else {
				/* Both auto => 0px */
				*length = 0;
				*unit = CSS_UNIT_PX;
			}

			top = CSS_TOP_SET;
		}
	}

	return top;
}

uint8_t css_computed_right(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	uint8_t position = css_computed_position(style);
	uint8_t right = get_right(style, length, unit);

	/* Fix up, based on computed position */
	if (position == CSS_POSITION_STATIC) {
		/* Static -> auto */
		right = CSS_RIGHT_AUTO;

	} else if (position == CSS_POSITION_RELATIVE) {
		/* Relative -> follow $9.4.3 */
		css_fixed left_length;
		css_unit left_unit;

		uint8_t left = get_left(style,
				&left_length,
				&left_unit);

		if (right == CSS_RIGHT_SET) {
			if (left == CSS_LEFT_SET) {
				/* Over-constrained; both right and left set */
				uint8_t direction = get_direction(style);

				if (direction == CSS_DIRECTION_LTR) {
					/* Left wins -> -left */
					if (left_unit == CSS_UNIT_CALC)
						return CSS_RIGHT_AUTO;
					*length = -left_length;
					*unit = left_unit;
				}
			}
		} else {
			if (left == CSS_LEFT_SET) {
				/* Right is auto => -left */
				if (left_unit == CSS_UNIT_CALC)
					return CSS_RIGHT_AUTO;
				*length = -left_length;
				*unit = left_unit;
			} else {
				/* Both auto => 0px */
				*length = 0;
				*unit = CSS_UNIT_PX;
			}

			right = CSS_RIGHT_SET;
		}
	}

	return right;
}

uint8_t css_computed_bottom(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	uint8_t position = css_computed_position(style);
	uint8_t bottom = get_bottom(style, length, unit);

	/* Fix up, based on computed position */
	if (position == CSS_POSITION_STATIC) {
		/* Static -> auto */
		bottom = CSS_BOTTOM_AUTO;

	} else if (position == CSS_POSITION_RELATIVE) {
		/* Relative -> follow $9.4.3 */
		css_fixed top_length;
		css_unit top_unit;

		/* Have to get top; if set at all, it overrides bottom */
		uint8_t top = get_top(style,
				&top_length,
				&top_unit);

		if (top == CSS_TOP_SET) {
			/* Top is set; bottom doesn't matter => -top */
			if (top_unit == CSS_UNIT_CALC)
				return CSS_BOTTOM_AUTO;
			*length = -top_length;
			*unit = top_unit;

		} else if (bottom == CSS_BOTTOM_AUTO) {
			/* Both auto => 0px */
			*length = 0;
			*unit = CSS_UNIT_PX;
		}

		bottom = CSS_BOTTOM_SET;
	}

	return bottom;
}

uint8_t css_computed_left(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	uint8_t position = css_computed_position(style);
	uint8_t left = get_left(style, length, unit);

	/* Fix up, based on computed position */
	if (position == CSS_POSITION_STATIC) {
		/* Static -> auto */
		left = CSS_LEFT_AUTO;

	} else if (position == CSS_POSITION_RELATIVE) {
		/* Relative -> follow $9.4.3 */
		css_fixed right_length;
		css_unit right_unit;

		uint8_t right = get_right(style,
				&right_length,
				&right_unit);

		if (left == CSS_LEFT_SET) {
			if (right == CSS_RIGHT_SET) {
				/* Over-constrained; both left and right set */
				uint8_t direction = get_direction(style);

				if (direction == CSS_DIRECTION_RTL) {
					/* Right wins -> -right */
					if (right_unit == CSS_UNIT_CALC)
						return CSS_LEFT_AUTO;
					*length = -right_length;
					*unit = right_unit;
				}
			}
		} else {
			if (right == CSS_RIGHT_SET) {
				/* Left is auto => -right */
				if (right_unit == CSS_UNIT_CALC)
					return CSS_LEFT_AUTO;
				*length = -right_length;
				*unit = right_unit;
			} else {
				/* Both auto => 0px */
				*length = 0;
				*unit = CSS_UNIT_PX;
			}

			left = CSS_LEFT_SET;
		}
	}

	return left;
}

uint8_t css_computed_border_top_color(const css_computed_style *style,
		css_color *color)
{
	return get_border_top_color(style, color);
}

uint8_t css_computed_border_right_color(const css_computed_style *style,
		css_color *color)
{
	return get_border_right_color(style, color);
}

uint8_t css_computed_border_bottom_color(const css_computed_style *style,
		css_color *color)
{
	return get_border_bottom_color(style, color);
}

uint8_t css_computed_border_left_color(const css_computed_style *style,
		css_color *color)
{
	return get_border_left_color(style, color);
}

uint8_t css_computed_box_sizing(const css_computed_style *style)
{
	return get_box_sizing(style);
}

uint8_t css_computed_height(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_height(style, length, unit);
}

uint8_t css_computed_line_height(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_line_height(style, length, unit);
}

uint8_t css_computed_background_color(const css_computed_style *style,
		css_color *color)
{
	return get_background_color(style, color);
}

uint8_t css_computed_z_index(const css_computed_style *style,
		int32_t *z_index)
{
	return get_z_index(style, z_index);
}

uint8_t css_computed_margin_top(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_margin_top(style, length, unit);
}

uint8_t css_computed_margin_right(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_margin_right(style, length, unit);
}

uint8_t css_computed_margin_bottom(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_margin_bottom(style, length, unit);
}

uint8_t css_computed_margin_left(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_margin_left(style, length, unit);
}

uint8_t css_computed_border_collapse(const css_computed_style *style)
{
	return get_border_collapse(style);
}

uint8_t css_computed_caption_side(const css_computed_style *style)
{
	return get_caption_side(style);
}

uint8_t css_computed_direction(const css_computed_style *style)
{
	return get_direction(style);
}

uint8_t css_computed_max_height(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_max_height(style, length, unit);
}

uint8_t css_computed_max_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_max_width(style, length, unit);
}

uint8_t css_computed_width_px(
		const css_computed_style *style,
		const css_unit_ctx *unit_ctx,
		int available_px,
		int *px_out)
{
	enum css_width_e type;
	css_unit unit = CSS_UNIT_PX;
	css_fixed value = 0;

	type = get_width(style, &value, &unit);
	if (type != CSS_WIDTH_SET)
		return type;
	if (css_unit_has_percent(value, unit)) {
		if (available_px < 0)
			return CSS_WIDTH_AUTO;
		*px_out = FIXTOINT(css_unit_len2device_px_of(style, unit_ctx,
				value, unit, INTTOFIX(available_px)));
	} else {
		*px_out = FIXTOINT(FROUND(css_unit_len2device_px(style,
				unit_ctx, value, unit)));
	}
	return type;
}

uint8_t css_computed_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_width(style, length, unit);
}

uint8_t css_computed_empty_cells(const css_computed_style *style)
{
	return get_empty_cells(style);
}

uint8_t css_computed_float(const css_computed_style *style)
{
	uint8_t position = css_computed_position(style);
	uint8_t value = get_float(style);

	/* Fix up as per $9.7:2 */
	if (position == CSS_POSITION_ABSOLUTE ||
			position == CSS_POSITION_FIXED)
		return CSS_FLOAT_NONE;

	return value;
}

uint8_t css_computed_font_style(const css_computed_style *style)
{
	css_fixed angle;

	return get_font_style(style, &angle);
}

bool css_computed_min_is_auto(const css_computed_style *style, bool height)
{
	css_fixed length;
	css_unit unit;

	return height ? get_min_height(style, &length, &unit) ==
			CSS_MIN_HEIGHT_AUTO :
			get_min_width(style, &length, &unit) ==
			CSS_MIN_WIDTH_AUTO;
}

/**
 * Get the display of a style. A -webkit-box is a flex container, but one that
 * limits its lines is laid out as a block.
 */
static uint8_t display_of(const css_computed_style *style)
{
	uint8_t display = get_display(style);
	lwc_string *lines;
	bool clamps;

	if (display != CSS_DISPLAY_OLD_BOX &&
			display != CSS_DISPLAY_INLINE_OLD_BOX)
		return display;
	clamps = get_line_clamp(style, &lines) != 0 && lines != NULL &&
			get_flex_direction(style) == CSS_FLEX_DIRECTION_COLUMN;
	if (display == CSS_DISPLAY_OLD_BOX)
		return clamps ? CSS_DISPLAY_FLOW_ROOT : CSS_DISPLAY_FLEX;
	return clamps ? CSS_DISPLAY_INLINE_BLOCK : CSS_DISPLAY_INLINE_FLEX;
}

uint8_t css_computed_min_height(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	uint8_t min_height = get_min_height(style, length, unit);

	if (min_height == CSS_MIN_HEIGHT_AUTO) {
		uint8_t display = display_of(style);

		if (display != CSS_DISPLAY_FLEX &&
				display != CSS_DISPLAY_INLINE_FLEX) {
			min_height = CSS_MIN_HEIGHT_SET;
			*length = 0;
			*unit = CSS_UNIT_PX;
		}
	}

	return min_height;
}

bool css_computed_is_auto(const css_computed_style *style, const char *name)
{
	css_fixed length;
	css_unit unit;

	if (strcmp(name, "top") == 0)
		return get_top(style, &length, &unit) == CSS_TOP_AUTO;
	if (strcmp(name, "right") == 0)
		return get_right(style, &length, &unit) == CSS_RIGHT_AUTO;
	if (strcmp(name, "bottom") == 0)
		return get_bottom(style, &length, &unit) == CSS_BOTTOM_AUTO;
	if (strcmp(name, "left") == 0)
		return get_left(style, &length, &unit) == CSS_LEFT_AUTO;
	if (strcmp(name, "min-width") == 0)
		return get_min_width(style, &length, &unit) ==
				CSS_MIN_WIDTH_AUTO;
	if (strcmp(name, "min-height") == 0)
		return get_min_height(style, &length, &unit) ==
				CSS_MIN_HEIGHT_AUTO;
	return false;
}

uint8_t css_computed_min_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	uint8_t min_width = get_min_width(style, length, unit);

	if (min_width == CSS_MIN_WIDTH_AUTO) {
		uint8_t display = display_of(style);

		if (display != CSS_DISPLAY_FLEX &&
				display != CSS_DISPLAY_INLINE_FLEX) {
			min_width = CSS_MIN_WIDTH_SET;
			*length = 0;
			*unit = CSS_UNIT_PX;
		}
	}

	return min_width;
}

uint8_t css_computed_background_repeat(const css_computed_style *style)
{
	return get_background_repeat(style);
}

uint8_t css_computed_clear(const css_computed_style *style)
{
	return get_clear(style);
}

uint8_t css_computed_padding_top(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_padding_top(style, length, unit);
}

uint8_t css_computed_padding_right(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_padding_right(style, length, unit);
}

uint8_t css_computed_padding_bottom(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_padding_bottom(style, length, unit);
}

uint8_t css_computed_padding_left(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_padding_left(style, length, unit);
}

/** Get the value for one direction. A direction can not be scrolled alone: if
 * one can, the other one can be too. */
static uint8_t pair_overflow(uint8_t own, uint8_t other)
{
	if (other == CSS_OVERFLOW_VISIBLE || other == CSS_OVERFLOW_CLIP)
		return own;
	if (own == CSS_OVERFLOW_VISIBLE)
		return CSS_OVERFLOW_AUTO;
	return own == CSS_OVERFLOW_CLIP ? CSS_OVERFLOW_HIDDEN : own;
}

/** Get the kinds of containment of a list of words. */
static uint32_t containment(const char *s)
{
	if (strcmp(s, "strict") == 0)
		return CSS_CONTAINS_SIZE | CSS_CONTAINS_LAYOUT |
				CSS_CONTAINS_STYLE | CSS_CONTAINS_PAINT;
	if (strcmp(s, "content") == 0)
		return CSS_CONTAINS_LAYOUT | CSS_CONTAINS_STYLE |
				CSS_CONTAINS_PAINT;
	return (strncmp(s, "size", 4) == 0 ? CSS_CONTAINS_SIZE : 0) |
			(strncmp(s, "inline-size", 11) == 0 ?
			CSS_CONTAINS_INLINE_SIZE : 0) |
			(strstr(s, "layout") ? CSS_CONTAINS_LAYOUT : 0) |
			(strstr(s, "style") ? CSS_CONTAINS_STYLE : 0) |
			(strstr(s, "paint") ? CSS_CONTAINS_PAINT : 0);
}

uint32_t css_computed_containment(const css_computed_style *style)
{
	lwc_string *text = css_computed_contain(style);
	uint32_t kinds = text == NULL ? 0 : containment(lwc_string_data(text));

	text = css_computed_content_visibility(style);
	if (text != NULL && lwc_string_data(text)[0] == 'h')
		return CSS_CONTAINS_SIZE | CSS_CONTAINS_LAYOUT |
				CSS_CONTAINS_STYLE | CSS_CONTAINS_PAINT;
	if (text != NULL && lwc_string_data(text)[0] == 'a')
		kinds |= CSS_CONTAINS_LAYOUT | CSS_CONTAINS_STYLE |
				CSS_CONTAINS_PAINT;
	return kinds;
}

/** Whether contain cuts what sticks out of a box. */
static bool contains_paint(const css_computed_style *style)
{
	return (css_computed_containment(style) & CSS_CONTAINS_PAINT) != 0;
}

uint8_t css_computed_overflow_x(const css_computed_style *style)
{
	uint8_t value = css_computed_own_overflow_x(style);

	return value == CSS_OVERFLOW_VISIBLE && contains_paint(style) ?
			CSS_OVERFLOW_CLIP : value;
}

uint8_t css_computed_overflow_y(const css_computed_style *style)
{
	uint8_t value = css_computed_own_overflow_y(style);

	return value == CSS_OVERFLOW_VISIBLE && contains_paint(style) ?
			CSS_OVERFLOW_CLIP : value;
}

uint8_t css_computed_own_overflow_x(const css_computed_style *style)
{
	return pair_overflow(get_overflow_x(style), get_overflow_y(style));
}

uint8_t css_computed_own_overflow_y(const css_computed_style *style)
{
	return pair_overflow(get_overflow_y(style), get_overflow_x(style));
}

uint8_t css_computed_position(const css_computed_style *style)
{
	return get_position(style);
}

uint8_t css_computed_opacity(const css_computed_style *style,
		css_fixed *opacity)
{
	return get_opacity(style, opacity);
}

uint8_t css_computed_fill_opacity(const css_computed_style *style,
		css_fixed *fill_opacity)
{
	return get_fill_opacity(style, fill_opacity);
}

uint8_t css_computed_stroke_opacity(const css_computed_style *style,
		css_fixed *stroke_opacity)
{
	return get_stroke_opacity(style, stroke_opacity);
}

uint8_t css_computed_text_transform(const css_computed_style *style)
{
	return get_text_transform(style);
}

uint8_t css_computed_text_indent(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_text_indent(style, length, unit);
}

uint8_t css_computed_white_space_collapse(const css_computed_style *style)
{
	return get_white_space_collapse(style);
}

uint8_t css_computed_text_wrap_mode(const css_computed_style *style)
{
	return get_text_wrap_mode(style);
}

uint8_t css_computed_white_space(const css_computed_style *style)
{
	bool wrap = get_text_wrap_mode(style) != CSS_TEXT_WRAP_MODE_NOWRAP;

	switch (get_white_space_collapse(style)) {
	case CSS_WHITE_SPACE_COLLAPSE_PRESERVE:
		return wrap ? CSS_WHITE_SPACE_PRE_WRAP : CSS_WHITE_SPACE_PRE;
	case CSS_WHITE_SPACE_COLLAPSE_PRESERVE_BREAKS:
		return CSS_WHITE_SPACE_PRE_LINE;
	case CSS_WHITE_SPACE_COLLAPSE_BREAK_SPACES:
		return wrap ? CSS_WHITE_SPACE_BREAK_SPACES :
				CSS_WHITE_SPACE_PRE;
	default:
		return wrap ? CSS_WHITE_SPACE_NORMAL : CSS_WHITE_SPACE_NOWRAP;
	}
}

uint8_t css_computed_background_position(const css_computed_style *style,
		css_fixed *hlength, css_unit *hunit,
		css_fixed *vlength, css_unit *vunit)
{
	return get_background_position(style, hlength, hunit, vlength, vunit);
}

uint8_t css_computed_break_after(const css_computed_style *style)
{
	return get_break_after(style);
}

uint8_t css_computed_break_before(const css_computed_style *style)
{
	return get_break_before(style);
}

uint8_t css_computed_break_inside(const css_computed_style *style)
{
	return get_break_inside(style);
}

uint8_t css_computed_column_count(const css_computed_style *style,
		int32_t *column_count)
{
	return get_column_count(style, column_count);
}

uint8_t css_computed_column_fill(const css_computed_style *style)
{
	return get_column_fill(style);
}

uint8_t css_computed_column_gap(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_column_gap(style, length, unit);
}

uint8_t css_computed_row_gap(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_row_gap(style, length, unit);
}

uint8_t css_computed_column_rule_color(const css_computed_style *style,
		css_color *color)
{
	/* This property is in the uncommon block, so we need to handle
	 * absolute value calculation for initial value (currentColor) here. */
	if (get_column_rule_color(style, color) ==
			CSS_COLUMN_RULE_COLOR_CURRENT_COLOR) {
		css_computed_color(style, color);
	}
	return CSS_COLUMN_RULE_COLOR_COLOR;
}

uint8_t css_computed_column_rule_style(const css_computed_style *style)
{
	return get_column_rule_style(style);
}

uint8_t css_computed_column_rule_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	/* This property is in the uncommon block, so we need to handle
	 * absolute value calculation for initial value (medium) here. */
	if (get_column_rule_width(style, length, unit) ==
			CSS_BORDER_WIDTH_MEDIUM) {
		*length = INTTOFIX(3);
		*unit = CSS_UNIT_PX;
	}

	return CSS_BORDER_WIDTH_WIDTH;
}

uint8_t css_computed_column_span(const css_computed_style *style)
{
	return get_column_span(style);
}

uint8_t css_computed_column_width(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_column_width(style, length, unit);
}

uint8_t css_computed_display(const css_computed_style *style,
		bool root)
{
	uint8_t position = css_computed_position(style);
	uint8_t display = display_of(style);

	/* Return computed display as per $9.7 */

	if (display == CSS_DISPLAY_NONE)
		return display; /* 1. */

	if (root && display == CSS_DISPLAY_CONTENTS)
		return CSS_DISPLAY_BLOCK;

	if ((position == CSS_POSITION_ABSOLUTE ||
			position == CSS_POSITION_FIXED) /* 2. */ ||
			css_computed_float(style) != CSS_FLOAT_NONE /* 3. */ ||
			root /* 4. */) {
		if (display == CSS_DISPLAY_INLINE_TABLE) {
			return CSS_DISPLAY_TABLE;
		} else if (display == CSS_DISPLAY_INLINE_FLEX) {
			return CSS_DISPLAY_FLEX;
		} else if (display == CSS_DISPLAY_INLINE_GRID) {
			return CSS_DISPLAY_GRID;
		} else if (display == CSS_DISPLAY_INLINE ||
				display == CSS_DISPLAY_RUN_IN ||
				display == CSS_DISPLAY_RUBY ||
				display == CSS_DISPLAY_RUBY_TEXT ||
				display == CSS_DISPLAY_TABLE_ROW_GROUP ||
				display == CSS_DISPLAY_TABLE_COLUMN ||
				display == CSS_DISPLAY_TABLE_COLUMN_GROUP ||
				display == CSS_DISPLAY_TABLE_HEADER_GROUP ||
				display == CSS_DISPLAY_TABLE_FOOTER_GROUP ||
				display == CSS_DISPLAY_TABLE_ROW ||
				display == CSS_DISPLAY_TABLE_CELL ||
				display == CSS_DISPLAY_TABLE_CAPTION ||
				display == CSS_DISPLAY_INLINE_BLOCK) {
			return CSS_DISPLAY_BLOCK;
		}
	}

	/* 5. */
	return display;
}

uint8_t css_computed_display_static(const css_computed_style *style)
{
	return display_of(style);
}

uint8_t css_computed_font_variant(const css_computed_style *style)
{
	return get_font_variant(style);
}

uint8_t css_computed_text_decoration(const css_computed_style *style)
{
	return get_text_decoration(style);
}

uint8_t css_computed_font_family(const css_computed_style *style,
		lwc_string ***names)
{
	return get_font_family(style, names);
}

uint8_t css_computed_border_top_style(const css_computed_style *style)
{
	return get_border_top_style(style);
}

uint8_t css_computed_border_right_style(const css_computed_style *style)
{
	return get_border_right_style(style);
}

uint8_t css_computed_border_bottom_style(const css_computed_style *style)
{
	return get_border_bottom_style(style);
}

uint8_t css_computed_border_left_style(const css_computed_style *style)
{
	return get_border_left_style(style);
}

css_fixed css_computed_font_weight(const css_computed_style *style)
{
	css_fixed weight = INTTOFIX(400);

	get_font_weight(style, &weight);
	return weight;
}

/* exported function documented in libcss/computed.h */
bool css_computed_font_texts(const css_computed_style *style,
		lwc_string *texts[CSS_FONT_TEXT_COUNT])
{
	uintptr_t any = 0;
	int i;

	texts[CSS_FONT_TEXT_KERNING] = style->i.font_kerning;
	texts[CSS_FONT_TEXT_FEATURES] = style->i.font_feature_settings;
	texts[CSS_FONT_TEXT_AXES] = style->i.font_variation_settings;
	texts[CSS_FONT_TEXT_OPTICAL] = style->i.font_optical_sizing;
	texts[CSS_FONT_TEXT_LIGATURES] = style->i.font_variant_ligatures;
	texts[CSS_FONT_TEXT_CAPS] = style->i.font_variant_caps;
	texts[CSS_FONT_TEXT_ALTERNATES] = style->i.font_variant_alternates;
	texts[CSS_FONT_TEXT_NUMERIC] = style->i.font_variant_numeric;
	texts[CSS_FONT_TEXT_EAST_ASIAN] = style->i.font_variant_east_asian;
	texts[CSS_FONT_TEXT_POSITION] = style->i.font_variant_position;
	texts[CSS_FONT_TEXT_EMOJI] = style->i.font_variant_emoji;
	texts[CSS_FONT_TEXT_STRETCH] = style->i.font_stretch;
	texts[CSS_FONT_TEXT_ADJUST] = style->i.font_size_adjust;
	texts[CSS_FONT_TEXT_SYSTEM] = style->i.font_language_override;
	texts[CSS_FONT_TEXT_BOLD] = style->i.font_synthesis_weight;
	texts[CSS_FONT_TEXT_SLANT] = style->i.font_synthesis_style;
	texts[CSS_FONT_TEXT_SMALL] = style->i.font_synthesis_small_caps;
	texts[CSS_FONT_TEXT_RAISED] = style->i.font_synthesis_position;
	texts[CSS_FONT_TEXT_LANGUAGE] = style->i.content_language;
	for (i = 0; i < CSS_FONT_TEXT_COUNT; i++)
		any |= (uintptr_t) texts[i];
	return any != 0;
}

/* exported function documented in libcss/computed.h */
css_fixed css_computed_font_angle(const css_computed_style *style)
{
	css_fixed angle = 0;

	get_font_style(style, &angle);
	return angle;
}

uint8_t css_computed_list_style_type(const css_computed_style *style)
{
	lwc_string *text;

	return get_list_style_type(style, &text);
}

lwc_string *css_computed_list_style_text(const css_computed_style *style)
{
	lwc_string *text;

	get_list_style_type(style, &text);
	return text;
}

uint8_t css_computed_outline_style(const css_computed_style *style)
{
	return get_outline_style(style);
}

uint8_t css_computed_table_layout(const css_computed_style *style)
{
	return get_table_layout(style);
}

uint8_t css_computed_unicode_bidi(const css_computed_style *style)
{
	return get_unicode_bidi(style);
}

uint8_t css_computed_visibility(const css_computed_style *style)
{
	return get_visibility(style);
}

uint8_t css_computed_list_style_position(const css_computed_style *style)
{
	return get_list_style_position(style);
}

uint8_t css_computed_text_align(const css_computed_style *style)
{
	return get_text_align(style);
}

uint8_t css_computed_page_break_after(const css_computed_style *style)
{
	return get_page_break_after(style);
}

uint8_t css_computed_page_break_before(const css_computed_style *style)
{
	return get_page_break_before(style);
}

uint8_t css_computed_page_break_inside(const css_computed_style *style)
{
	return get_page_break_inside(style);
}

uint8_t css_computed_orphans(const css_computed_style *style,
		int32_t *orphans)
{
	return get_orphans(style, orphans);
}

uint8_t css_computed_widows(const css_computed_style *style,
		int32_t *widows)
{
	return get_widows(style, widows);
}

uint8_t css_computed_align_content(const css_computed_style *style)
{
	return get_align_content(style) & CSS_ALIGN_WORD;
}

uint8_t css_computed_align_items(const css_computed_style *style)
{
	return get_align_items(style) & CSS_ALIGN_WORD;
}

uint8_t css_computed_justify_items(const css_computed_style *style)
{
	return get_justify_items(style) & CSS_ALIGN_WORD;
}

uint8_t css_computed_justify_self(const css_computed_style *style)
{
	return get_justify_self(style) & CSS_ALIGN_WORD;
}

uint8_t css_computed_align_self(const css_computed_style *style)
{
	return get_align_self(style) & CSS_ALIGN_WORD;
}

uint8_t css_computed_align_overflow(const css_computed_style *style,
		enum css_properties_e property)
{
	switch (property) {
	case CSS_PROP_ALIGN_CONTENT:
		return get_align_content(style) & ~CSS_ALIGN_WORD;
	case CSS_PROP_ALIGN_ITEMS:
		return get_align_items(style) & ~CSS_ALIGN_WORD;
	case CSS_PROP_ALIGN_SELF:
		return get_align_self(style) & ~CSS_ALIGN_WORD;
	case CSS_PROP_JUSTIFY_CONTENT:
		return get_justify_content(style) & ~CSS_ALIGN_WORD;
	case CSS_PROP_JUSTIFY_ITEMS:
		return get_justify_items(style) & ~CSS_ALIGN_WORD;
	case CSS_PROP_JUSTIFY_SELF:
		return get_justify_self(style) & ~CSS_ALIGN_WORD;
	default:
		return 0;
	}
}

uint8_t css_computed_flex_basis(const css_computed_style *style,
		css_fixed *length, css_unit *unit)
{
	return get_flex_basis(style, length, unit);
}

uint8_t css_computed_flex_direction(const css_computed_style *style)
{
	return get_flex_direction(style);
}

uint8_t css_computed_flex_grow(const css_computed_style *style,
		css_fixed *number)
{
	return get_flex_grow(style, number);
}

uint8_t css_computed_flex_shrink(const css_computed_style *style,
		css_fixed *number)
{
	return get_flex_shrink(style, number);
}

uint8_t css_computed_flex_wrap(const css_computed_style *style)
{
	return get_flex_wrap(style);
}

uint8_t css_computed_justify_content(const css_computed_style *style)
{
	return get_justify_content(style) & CSS_ALIGN_WORD;
}

uint8_t css_computed_order(const css_computed_style *style,
		int32_t *order)
{
	return get_order(style, order);
}

/******************************************************************************
 * Library internals                                                          *
 ******************************************************************************/

/** Access to a property that is one length. */
struct length_property {
	uint8_t (*get)(const css_computed_style *style, css_fixed *length,
			css_unit *unit);
	css_error (*set)(css_computed_style *style, uint8_t type,
			css_fixed length, css_unit unit);
};

/**
 * Resolve the expressions of a style as far as possible.
 *
 * What depends on a font is computed here, because children inherit the
 * result. Percentages remain, except for line-height.
 */
static css_error compute_absolute_expressions(css_computed_style *style,
		const css_unit_ctx *unit_ctx)
{
	static const struct length_property properties[] = {
		{ get_height, set_height },
		{ get_line_height, set_line_height },
		{ get_max_height, set_max_height },
		{ get_max_width, set_max_width },
		{ get_min_height, set_min_height },
		{ get_min_width, set_min_width },
		{ get_width, set_width },
		{ get_text_indent, set_text_indent },
		{ get_vertical_align, set_vertical_align },
		{ get_flex_basis, set_flex_basis },
		{ get_top, set_top },
		{ get_right, set_right },
		{ get_bottom, set_bottom },
		{ get_left, set_left },
		{ get_margin_top, set_margin_top },
		{ get_margin_right, set_margin_right },
		{ get_margin_bottom, set_margin_bottom },
		{ get_margin_left, set_margin_left },
		{ get_padding_top, set_padding_top },
		{ get_padding_right, set_padding_right },
		{ get_padding_bottom, set_padding_bottom },
		{ get_padding_left, set_padding_left },
		{ get_border_top_width, set_border_top_width },
		{ get_border_right_width, set_border_right_width },
		{ get_border_bottom_width, set_border_bottom_width },
		{ get_border_left_width, set_border_left_width },
		{ get_letter_spacing, set_letter_spacing },
		{ get_word_spacing, set_word_spacing },
		{ get_outline_width, set_outline_width },
		{ get_column_rule_width, set_column_rule_width },
		{ get_column_width, set_column_width },
		{ get_column_gap, set_column_gap },
		{ get_row_gap, set_row_gap },
	};
	css_fixed value = 0, other = 0;
	css_unit unit = CSS_UNIT_PX, other_unit = CSS_UNIT_PX;
	css_error error;
	uint8_t type;
	size_t i;

	if (css__calc_used() == false)
		return CSS_OK;

	for (i = 0; i < sizeof(properties) / sizeof(*properties); i++) {
		unit = CSS_UNIT_PX;
		type = properties[i].get(style, &value, &unit);
		if (unit != CSS_UNIT_CALC)
			continue;
		if (properties[i].get == get_line_height &&
				css_unit_has_percent(value, unit)) {
			value = css_unit_len2css_px_of(style, unit_ctx, value,
					unit, css_unit_len2css_px(style,
					unit_ctx, INTTOFIX(1), CSS_UNIT_EM));
			unit = CSS_UNIT_PX;
		} else {
			error = css__calc_resolve(style, unit_ctx, &value,
					&unit);
			if (error != CSS_OK)
				return error;
		}
		error = properties[i].set(style, type, value, unit);
		if (error != CSS_OK)
			return error;
	}

	type = get_background_position(style, &value, &unit, &other,
			&other_unit);
	if (type == CSS_BACKGROUND_POSITION_SET && (unit == CSS_UNIT_CALC ||
			other_unit == CSS_UNIT_CALC)) {
		error = css__calc_resolve(style, unit_ctx, &value, &unit);
		if (error == CSS_OK)
			error = css__calc_resolve(style, unit_ctx, &other,
					&other_unit);
		if (error == CSS_OK)
			error = set_background_position(style, type, value,
					unit, other, other_unit);
		if (error != CSS_OK)
			return error;
	}
	type = get_border_spacing(style, &value, &unit, &other, &other_unit);
	if (type == CSS_BORDER_SPACING_SET && (unit == CSS_UNIT_CALC ||
			other_unit == CSS_UNIT_CALC)) {
		error = css__calc_resolve(style, unit_ctx, &value, &unit);
		if (error == CSS_OK)
			error = css__calc_resolve(style, unit_ctx, &other,
					&other_unit);
		if (error == CSS_OK)
			error = set_border_spacing(style, type, value, unit,
					other, other_unit);
		if (error != CSS_OK)
			return error;
	}
	return CSS_OK;
}

/** Find the next length of a text that depends on the font. */
static const char *find_font_length(const char *s, const char **end,
		css_unit *unit)
{
	static const struct {
		const char *name;
		css_unit unit;
	} units[] = {
		{ "em", CSS_UNIT_EM }, { "ex", CSS_UNIT_EX },
		{ "ch", CSS_UNIT_CH }, { "lh", CSS_UNIT_LH },
		{ "cap", CSS_UNIT_CAP }, { "ic", CSS_UNIT_IC }
	};
	const char *start, *e;
	size_t i, n;

	while (*s != '\0') {
		if (*s == '"') {
			for (s++; *s != '\0' && *s != '"'; s++)
				if (*s == '\\' && s[1] != '\0')
					s++;
			s += *s == '"';
			continue;
		}
		if (strncmp(s, "url(", 4) == 0) {
			s += strcspn(s, ")\"");
			continue;
		}
		if ((*s < '0' || *s > '9') && *s != '.' && *s != '-' &&
				*s != '+') {
			for (; (*s >= 'a' && *s <= 'z') || (*s >= 'A' &&
					*s <= 'Z') || *s == '-' || *s == '#' ||
					*s == '_' || (*s >= '0' && *s <= '9');)
				s++;
			if (*s != '\0' && *s != '"' && *s != '.' && *s != '+')
				s++;
			continue;
		}
		start = s;
		for (e = s + 1; (*e >= '0' && *e <= '9') || *e == '.'; e++)
			;
		for (n = 0; (e[n] >= 'a' && e[n] <= 'z') || (e[n] >= '0' &&
				e[n] <= '9'); n++)
			;
		for (i = 0; i < sizeof(units) / sizeof(*units); i++) {
			if (strlen(units[i].name) == n && strncmp(e,
					units[i].name, n) == 0) {
				*end = e + n;
				*unit = units[i].unit;
				return start;
			}
		}
		s = e + n;
	}
	return NULL;
}

/** Write a text with the lengths that depend on the font in pixels. */
static css_error compute_absolute_text(const css_computed_style *style,
		const css_unit_ctx *unit_ctx, lwc_string **text)
{
	const char *s = lwc_string_data(*text), *next, *end = s;
	css_unit unit = CSS_UNIT_PX;
	size_t length = 0, room;
	css_fixed one;
	char *out;
	lwc_error error;

	next = find_font_length(s, &end, &unit);
	if (next == NULL)
		return CSS_OK;
	room = lwc_string_length(*text) * 8 + 64;
	out = malloc(room);
	if (out == NULL)
		return CSS_NOMEM;
	while (next != NULL) {
		one = css_unit_len2css_px(style, unit_ctx, INTTOFIX(64), unit);
		memcpy(out + length, s, next - s);
		length += next - s;
		length += snprintf(out + length, room - length, "%.6gpx",
				strtod(next, NULL) * one / 64 / (1 <<
				CSS_RADIX_POINT));
		s = end;
		next = find_font_length(s, &end, &unit);
	}
	memcpy(out + length, s, strlen(s));
	length += strlen(s);
	error = lwc_intern_string(out, length, text);
	free(out);
	return error == lwc_error_ok ? CSS_OK : CSS_NOMEM;
}

/** Make the lengths absolute that depend on the font, in values kept as text. */
static css_error compute_absolute_texts(css_computed_style *style,
		const css_unit_ctx *unit_ctx)
{
#define TEXT(name) { get_##name, set_##name }
	static const struct {
		uint8_t (*get)(const css_computed_style *style,
				lwc_string **text);
		css_error (*set)(css_computed_style *style, uint8_t type,
				lwc_string *text);
	} properties[] = {
		TEXT(transform), TEXT(transform_origin), TEXT(translate),
		TEXT(perspective), TEXT(perspective_origin),
		TEXT(text_shadow), TEXT(box_shadow), TEXT(tab_size),
		TEXT(text_underline_offset), TEXT(text_decoration_thickness),
		TEXT(text_decoration_inset), TEXT(object_position),
		TEXT(background_size), TEXT(background_positions),
		TEXT(mask_position), TEXT(mask_size), TEXT(filter),
		TEXT(backdrop_filter), TEXT(clip_path),
		TEXT(border_top_left_radius), TEXT(border_top_right_radius),
		TEXT(border_bottom_right_radius),
		TEXT(border_bottom_left_radius), TEXT(scroll_margin_top),
		TEXT(scroll_margin_right), TEXT(scroll_margin_bottom),
		TEXT(scroll_margin_left), TEXT(scroll_padding_top),
		TEXT(scroll_padding_right), TEXT(scroll_padding_bottom),
		TEXT(scroll_padding_left), TEXT(outline_offset),
		TEXT(border_image_width), TEXT(border_image_outset)
	};
#undef TEXT
	lwc_string *text, *old;
	css_error error;
	uint8_t type;
	size_t i;

	for (i = 0; i < sizeof(properties) / sizeof(*properties); i++) {
		text = NULL;
		type = properties[i].get(style, &text);
		if (text == NULL)
			continue;
		old = text;
		error = compute_absolute_text(style, unit_ctx, &text);
		if (error != CSS_OK)
			return error;
		if (text == old)
			continue;
		error = properties[i].set(style, type, text);
		lwc_string_unref(text);
		if (error != CSS_OK)
			return error;
	}
	return CSS_OK;
}

/** Make lh and rlh absolute in the font size and in the line height. */
static css_error compute_line_units(const css_computed_style *parent,
		css_computed_style *style, const css_unit_ctx *unit_ctx)
{
	css_fixed length = 0;
	css_unit unit = CSS_UNIT_PX;
	uint8_t type = get_font_size(style, &length, &unit);
	css_error error = CSS_OK;

	if (type == CSS_FONT_SIZE_DIMENSION && (unit == CSS_UNIT_LH ||
			unit == CSS_UNIT_RLH))
		error = set_font_size(style, type, css_unit_len2css_px(parent,
				unit_ctx, length, unit), CSS_UNIT_PX);
	type = get_line_height(style, &length, &unit);
	if (error == CSS_OK && type == CSS_LINE_HEIGHT_DIMENSION &&
			(unit == CSS_UNIT_LH || unit == CSS_UNIT_RLH))
		error = set_line_height(style, type, css_unit_len2css_px(
				parent, unit_ctx, length, unit), CSS_UNIT_PX);
	return error;
}

/** Make the width of the outline a whole number of pixels, at least one. */
static css_error compute_outline_width(css_computed_style *style,
		const css_unit_ctx *unit_ctx)
{
	css_fixed length = 0;
	css_unit unit = CSS_UNIT_PX;
	uint8_t type = get_outline_width(style, &length, &unit);

	if (unit == CSS_UNIT_CALC || (unit == CSS_UNIT_PX &&
			(length & ((1 << CSS_RADIX_POINT) - 1)) == 0))
		return CSS_OK;
	length = css_unit_len2css_px(style, unit_ctx, length, unit);
	if (length > 0)
		length = max(INTTOFIX(1), INTTOFIX(FIXTOINT(length)));
	return set_outline_width(style, type, length, CSS_UNIT_PX);
}

/**
 * Compute the absolute values of a style
 *
 * \param parent             Parent style, or NULL for tree root
 * \param style              Computed style to process
 * \param unit_ctx       Client length conversion context.
 * \return CSS_OK on success.
 */
css_error css__compute_absolute_values(const css_computed_style *parent,
		css_computed_style *style,
		const css_unit_ctx *unit_ctx)
{
	css_hint_length *ref_length = NULL;
	css_hint psize, size, ex_size;
	css_error error;
	bool exact;

	/* Get reference font-size for relative sizes. */
	if (parent != NULL) {
		psize.status = get_font_size(parent,
				&psize.data.length.value,
				&psize.data.length.unit);
		if (psize.status != CSS_FONT_SIZE_DIMENSION) {
			return CSS_BADPARM;
		}
		ref_length = &psize.data.length;
	}

	error = compute_line_units(parent, style, unit_ctx);
	if (error != CSS_OK)
		return error;

	size.status = get_font_size(style,
			&size.data.length.value,
			&size.data.length.unit);

	if (parent != NULL && unit_ctx->measure != NULL &&
			size.status == CSS_FONT_SIZE_DIMENSION &&
			(size.data.length.unit == CSS_UNIT_EX ||
			size.data.length.unit == CSS_UNIT_CH ||
			size.data.length.unit == CSS_UNIT_IC ||
			size.data.length.unit == CSS_UNIT_CAP)) {
		size.data.length.value = css_unit_len2css_px(parent, unit_ctx,
				size.data.length.value, size.data.length.unit);
		size.data.length.unit = CSS_UNIT_PX;
	} else if (unit_ctx->root_style != NULL && unit_ctx->measure != NULL &&
			size.status == CSS_FONT_SIZE_DIMENSION &&
			(size.data.length.unit == CSS_UNIT_REX ||
			size.data.length.unit == CSS_UNIT_RCH ||
			size.data.length.unit == CSS_UNIT_RCAP)) {
		size.data.length.value = css_unit_len2css_px(parent, unit_ctx,
				size.data.length.value, size.data.length.unit);
		size.data.length.unit = CSS_UNIT_PX;
	}

	error = css_unit_compute_absolute_font_size(ref_length,
			unit_ctx->root_style,
			unit_ctx->font_size_default,
			&size);
	if (error != CSS_OK)
		return error;

	error = set_font_size(style, size.status,
			size.data.length.value,
			size.data.length.unit);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_expressions(style, unit_ctx);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_texts(style, unit_ctx);
	if (error != CSS_OK)
		return error;

	/* Compute the size of an ex unit */
	ex_size.status = CSS_FONT_SIZE_DIMENSION;
	ex_size.data.length.value = INTTOFIX(1);
	ex_size.data.length.unit = CSS_UNIT_EX;

	error = css_unit_compute_absolute_font_size(
			&size.data.length,
			unit_ctx->root_style,
			unit_ctx->font_size_default,
			&ex_size);
	if (error != CSS_OK)
		return error;

	exact = css__ex_is_used && unit_ctx->measure != NULL;
	ex_asked.style = style;
	ex_asked.unit_ctx = unit_ctx;

	/* Convert ex size into ems, or measure it when a length needs it */
	if (exact)
		ex_size.data.length.unit = CSS_UNIT_EX;
	else if (size.data.length.value != 0)
		ex_size.data.length.value = FDIV(ex_size.data.length.value,
					size.data.length.value);
	else
		ex_size.data.length.value = 0;
	if (exact == false)
		ex_size.data.length.unit = CSS_UNIT_EM;

	/* Fix up background-position */
	error = compute_absolute_length_pair(style, &ex_size.data.length,
			get_background_position,
			set_background_position);
	if (error != CSS_OK)
		return error;

	/* Fix up background-color */
	error = compute_absolute_color(style,
			get_background_color,
			set_background_color);
	if (error != CSS_OK)
		return error;

	/* Fix up border-{top,right,bottom,left}-color */
	error = compute_border_colors(style);
	if (error != CSS_OK)
		return error;

	/* Fix up border-{top,right,bottom,left}-width */
	error = compute_absolute_border_width(style, &ex_size.data.length);
	if (error != CSS_OK)
		return error;

	/* Fix up sides */
	error = compute_absolute_sides(style, &ex_size.data.length);
	if (error != CSS_OK)
		return error;

	/* Fix up height */
	error = compute_absolute_length(style, &ex_size.data.length,
			get_height, set_height);
	if (error != CSS_OK)
		return error;

	/* Fix up line-height (must be before vertical-align) */
	error = compute_absolute_line_height(style, &ex_size.data.length);
	if (error != CSS_OK)
		return error;

	/* Fix up margins */
	error = compute_absolute_margins(style, &ex_size.data.length);
	if (error != CSS_OK)
		return error;

	/* Fix up max-height */
	error = compute_absolute_length(style, &ex_size.data.length,
			get_max_height, set_max_height);
	if (error != CSS_OK)
		return error;

	/* Fix up max-width */
	error = compute_absolute_length(style, &ex_size.data.length,
			get_max_width, set_max_width);
	if (error != CSS_OK)
		return error;

	/* Fix up min-height */
	error = compute_absolute_length(style, &ex_size.data.length,
			get_min_height, set_min_height);
	if (error != CSS_OK)
		return error;

	/* Fix up min-width */
	error = compute_absolute_length(style, &ex_size.data.length,
			get_min_width, set_min_width);
	if (error != CSS_OK)
		return error;

	/* Fix up padding */
	error = compute_absolute_padding(style, &ex_size.data.length);
	if (error != CSS_OK)
		return error;

	/* Fix up text-indent */
	error = compute_absolute_length(style, &ex_size.data.length,
			get_text_indent, set_text_indent);
	if (error != CSS_OK)
		return error;

	/* Fix up vertical-align */
	error = compute_absolute_vertical_align(style, &ex_size.data.length);
	if (error != CSS_OK)
		return error;

	/* Fix up width */
	error = compute_absolute_length(style, &ex_size.data.length,
			get_width, set_width);
	if (error != CSS_OK)
		return error;

	/* Fix up flex-basis */
	error = compute_absolute_length(style, &ex_size.data.length,
			get_flex_basis, set_flex_basis);
	if (error != CSS_OK)
		return error;

	/* Fix up border-spacing */
	error = compute_absolute_length_pair(style,
			&ex_size.data.length,
			get_border_spacing,
			set_border_spacing);
	if (error != CSS_OK)
		return error;

	/* Fix up clip */
	error = compute_absolute_clip(style, &ex_size.data.length);
	if (error != CSS_OK)
		return error;

	/* Fix up letter-spacing */
	error = compute_absolute_length(style,
			&ex_size.data.length,
			get_letter_spacing,
			set_letter_spacing);
	if (error != CSS_OK)
		return error;

	/* Fix up outline-width */
	error = compute_absolute_border_side_width(style,
			&ex_size.data.length,
			get_outline_width,
			set_outline_width);
	if (error == CSS_OK)
		error = compute_outline_width(style, unit_ctx);
	if (error != CSS_OK)
		return error;

	/* Fix up word-spacing */
	error = compute_absolute_length(style,
			&ex_size.data.length,
			get_word_spacing,
			set_word_spacing);
	if (error != CSS_OK)
		return error;

	/* Fix up column-rule-width */
	error = compute_absolute_border_side_width(style,
			&ex_size.data.length,
			get_column_rule_width,
			set_column_rule_width);
	if (error != CSS_OK)
			return error;

	/* Fix up column-width */
	error = compute_absolute_length(style,
			&ex_size.data.length,
			get_column_width,
			set_column_width);
	if (error != CSS_OK)
			return error;

	/* Fix up column-gap */
	error = compute_absolute_gap(style,
			&ex_size.data.length,
			get_column_gap,
			set_column_gap);
	if (error != CSS_OK)
		return error;

	/* Fix up row-gap */
	error = compute_absolute_gap(style,
			&ex_size.data.length,
			get_row_gap,
			set_row_gap);
	if (error != CSS_OK)
		return error;

	return CSS_OK;
}

/******************************************************************************
 * Absolute value calculators
 ******************************************************************************/

/**
 * Compute colour values, replacing any set to currentColor with
 * the computed value of color.
 *
 * \param style  The style to process
 * \param get    Accessor for colour value
 * \param set    Mutator for colour value
 * \return CSS_OK on success
 */
css_error compute_absolute_color(css_computed_style *style,
		uint8_t (*get)(const css_computed_style *style,
				css_color *color),
		css_error (*set)(css_computed_style *style,
				uint8_t type, css_color color))
{
	css_color color;
	css_error error = CSS_OK;

	if (get(style, &color) == CSS_BACKGROUND_COLOR_CURRENT_COLOR) {
		css_color computed_color;

		css_computed_color(style, &computed_color);

		error = set(style, CSS_BACKGROUND_COLOR_COLOR, computed_color);
	}

	return error;
}

/**
 * Compute border colours, replacing any set to currentColor with
 * the computed value of color.
 *
 * \param style  The style to process
 * \return CSS_OK on success
 */
css_error compute_border_colors(css_computed_style *style)
{
	css_color color, bcol;
	css_error error;

	css_computed_color(style, &color);

	if (get_border_top_color(style, &bcol) == CSS_BORDER_COLOR_CURRENT_COLOR) {
		error = set_border_top_color(style,
				CSS_BORDER_COLOR_COLOR, color);
		if (error != CSS_OK)
			return error;
	}

	if (get_border_right_color(style, &bcol) == CSS_BORDER_COLOR_CURRENT_COLOR) {
		error = set_border_right_color(style,
				CSS_BORDER_COLOR_COLOR, color);
		if (error != CSS_OK)
			return error;
	}

	if (get_border_bottom_color(style, &bcol) == CSS_BORDER_COLOR_CURRENT_COLOR) {
		error = set_border_bottom_color(style,
				CSS_BORDER_COLOR_COLOR, color);
		if (error != CSS_OK)
			return error;
	}

	if (get_border_left_color(style, &bcol) == CSS_BORDER_COLOR_CURRENT_COLOR) {
		error = set_border_left_color(style,
				CSS_BORDER_COLOR_COLOR, color);
		if (error != CSS_OK)
			return error;
	}

	return CSS_OK;
}

/**
 * Compute absolute border widths
 *
 * \param style      Style to process
 * \param ex_size    Ex size in ems
 * \return CSS_OK on success
 */
css_error compute_absolute_border_width(css_computed_style *style,
		const css_hint_length *ex_size)
{
	css_error error;

	error = compute_absolute_border_side_width(style, ex_size,
			get_border_top_width,
			set_border_top_width);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_border_side_width(style, ex_size,
			get_border_right_width,
			set_border_right_width);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_border_side_width(style, ex_size,
			get_border_bottom_width,
			set_border_bottom_width);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_border_side_width(style, ex_size,
			get_border_left_width,
			set_border_left_width);
	if (error != CSS_OK)
		return error;

	return CSS_OK;
}

/**
 * Compute an absolute border side width
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \param get        Function to read length
 * \param set        Function to write length
 * \return CSS_OK on success
 */
css_error compute_absolute_border_side_width(css_computed_style *style,
		const css_hint_length *ex_size,
		uint8_t (*get)(const css_computed_style *style,
				css_fixed *len, css_unit *unit),
		css_error (*set)(css_computed_style *style, uint8_t type,
				css_fixed len, css_unit unit))
{
	css_fixed length;
	css_unit unit;

	switch (get(style, &length, &unit)) {
	case CSS_BORDER_WIDTH_THIN:
		length = INTTOFIX(1);
		unit = CSS_UNIT_PX;
		break;
	case CSS_BORDER_WIDTH_MEDIUM:
		length = INTTOFIX(3);
		unit = CSS_UNIT_PX;
		break;
	case CSS_BORDER_WIDTH_THICK:
		length = INTTOFIX(5);
		unit = CSS_UNIT_PX;
		break;
	case CSS_BORDER_WIDTH_WIDTH:
		if (unit == CSS_UNIT_EX) {
			length = FMUL(length, measured_ex(ex_size)->value);
			unit = ex_size->unit;
		}
		break;
	default:
		return CSS_INVALID;
	}

	return set(style, CSS_BORDER_WIDTH_WIDTH, length, unit);
}

/**
 * Compute absolute gap
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \param get        Function to read length
 * \param set        Function to write length
 * \return CSS_OK on success
 */
css_error compute_absolute_gap(css_computed_style *style,
		const css_hint_length *ex_size,
		uint8_t (*get)(const css_computed_style *style,
				css_fixed *len, css_unit *unit),
		css_error (*set)(css_computed_style *style, uint8_t type,
				css_fixed len, css_unit unit))
{
	css_fixed length = 0;
	css_unit unit = CSS_UNIT_PX;

	switch (get(style, &length, &unit)) {
	case CSS_COLUMN_GAP_NORMAL:
		return CSS_OK;
	case CSS_COLUMN_GAP_THIN:
		length = INTTOFIX(1);
		unit = CSS_UNIT_PX;
		break;
	case CSS_COLUMN_GAP_MEDIUM:
		length = INTTOFIX(2);
		unit = CSS_UNIT_PX;
		break;
	case CSS_COLUMN_GAP_THICK:
		length = INTTOFIX(4);
		unit = CSS_UNIT_PX;
		break;
	case CSS_COLUMN_GAP_SET:
		if (unit != CSS_UNIT_EX)
			return CSS_OK;
		length = FMUL(length, measured_ex(ex_size)->value);
		unit = ex_size->unit;
		break;
	default:
		return CSS_INVALID;
	}

	return set(style, CSS_COLUMN_GAP_SET, length, unit);
}

/**
 * Compute absolute clip
 *
 * \param style      Style to process
 * \param ex_size    Ex size in ems
 * \return CSS_OK on success
 */
css_error compute_absolute_clip(css_computed_style *style,
		const css_hint_length *ex_size)
{
	css_computed_clip_rect rect = { 0, 0, 0, 0, CSS_UNIT_PX, CSS_UNIT_PX,
			CSS_UNIT_PX, CSS_UNIT_PX, false, false, false, false };
	css_error error;

	if (get_clip(style, &rect) == CSS_CLIP_RECT) {
		if (rect.top_auto == false) {
			if (rect.tunit == CSS_UNIT_EX) {
				rect.top = FMUL(rect.top, measured_ex(ex_size)->value);
				rect.tunit = ex_size->unit;
			}
		}

		if (rect.right_auto == false) {
			if (rect.runit == CSS_UNIT_EX) {
				rect.right = FMUL(rect.right, measured_ex(ex_size)->value);
				rect.runit = ex_size->unit;
			}
		}

		if (rect.bottom_auto == false) {
			if (rect.bunit == CSS_UNIT_EX) {
				rect.bottom = FMUL(rect.bottom, measured_ex(ex_size)->value);
				rect.bunit = ex_size->unit;
			}
		}

		if (rect.left_auto == false) {
			if (rect.lunit == CSS_UNIT_EX) {
				rect.left = FMUL(rect.left, measured_ex(ex_size)->value);
				rect.lunit = ex_size->unit;
			}
		}

		error = set_clip(style, CSS_CLIP_RECT, &rect);
		if (error != CSS_OK)
			return error;
	}

	return CSS_OK;
}

/**
 * Compute absolute line-height
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \return CSS_OK on success
 */
css_error compute_absolute_line_height(css_computed_style *style,
		const css_hint_length *ex_size)
{
	css_fixed length = 0;
	css_unit unit = CSS_UNIT_PX;
	uint8_t type;
	css_error error;

	type = get_line_height(style, &length, &unit);

	if (type == CSS_LINE_HEIGHT_DIMENSION) {
		if (unit == CSS_UNIT_EX) {
			length = FMUL(length, measured_ex(ex_size)->value);
			unit = ex_size->unit;
		}

		error = set_line_height(style, type, length, unit);
		if (error != CSS_OK)
			return error;
	}

	return CSS_OK;
}

/**
 * Compute the absolute values of {top,right,bottom,left}
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \return CSS_OK on success
 */
css_error compute_absolute_sides(css_computed_style *style,
		const css_hint_length *ex_size)
{
	css_error error;

	/* Calculate absolute lengths for sides */
	error = compute_absolute_length(style, ex_size,
			get_top, set_top);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_right, set_right);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_bottom, set_bottom);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_left, set_left);
	if (error != CSS_OK)
		return error;

	return CSS_OK;
}

/**
 * Compute absolute margins
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \return CSS_OK on success
 */
css_error compute_absolute_margins(css_computed_style *style,
		const css_hint_length *ex_size)
{
	css_error error;

	error = compute_absolute_length(style, ex_size,
			get_margin_top, set_margin_top);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_margin_right, set_margin_right);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_margin_bottom, set_margin_bottom);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_margin_left, set_margin_left);
	if (error != CSS_OK)
		return error;

	return CSS_OK;
}

/**
 * Compute absolute padding
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \return CSS_OK on success
 */
css_error compute_absolute_padding(css_computed_style *style,
		const css_hint_length *ex_size)
{
	css_error error;

	error = compute_absolute_length(style, ex_size,
			get_padding_top, set_padding_top);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_padding_right, set_padding_right);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_padding_bottom, set_padding_bottom);
	if (error != CSS_OK)
		return error;

	error = compute_absolute_length(style, ex_size,
			get_padding_left, set_padding_left);
	if (error != CSS_OK)
		return error;

	return CSS_OK;
}

/**
 * Compute absolute vertical-align
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \return CSS_OK on success
 */
css_error compute_absolute_vertical_align(css_computed_style *style,
		const css_hint_length *ex_size)
{
	css_fixed length = 0;
	css_unit unit = CSS_UNIT_PX;
	uint8_t type;
	css_error error;

	type = get_vertical_align(style, &length, &unit);

	if (type == CSS_VERTICAL_ALIGN_SET) {
		if (unit == CSS_UNIT_EX) {
			length = FMUL(length, measured_ex(ex_size)->value);
			unit = ex_size->unit;
		}

		error = set_vertical_align(style, type, length, unit);
		if (error != CSS_OK)
			return error;
	}

	return CSS_OK;
}

/**
 * Compute the absolute value of length
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \param get        Function to read length
 * \param set        Function to write length
 * \return CSS_OK on success
 */
css_error compute_absolute_length(css_computed_style *style,
		const css_hint_length *ex_size,
		uint8_t (*get)(const css_computed_style *style,
				css_fixed *len, css_unit *unit),
		css_error (*set)(css_computed_style *style, uint8_t type,
				css_fixed len, css_unit unit))
{
	css_unit unit = CSS_UNIT_PX;
	css_fixed length;
	uint8_t type;

	type = get(style, &length, &unit);

	if (type == CSS_WIDTH_SET && unit == CSS_UNIT_EX) {
		length = FMUL(length, measured_ex(ex_size)->value);
		unit = ex_size->unit;

		return set(style, type, length, unit);
	}

	return CSS_OK;
}

/**
 * Compute the absolute value of length pair
 *
 * \param style      Style to process
 * \param ex_size    Ex size, in ems
 * \param get        Function to read length
 * \param set        Function to write length
 * \return CSS_OK on success
 */
css_error compute_absolute_length_pair(css_computed_style *style,
		const css_hint_length *ex_size,
		uint8_t (*get)(const css_computed_style *style,
				css_fixed *len1, css_unit *unit1,
				css_fixed *len2, css_unit *unit2),
		css_error (*set)(css_computed_style *style, uint8_t type,
				css_fixed len1, css_unit unit1,
				css_fixed len2, css_unit unit2))
{
	css_fixed length1, length2;
	css_unit unit1, unit2;
	uint8_t type;

	type = get(style, &length1, &unit1, &length2, &unit2);

	if (type != CSS_BACKGROUND_POSITION_SET) {
		return CSS_OK;
	}

	if (unit1 == CSS_UNIT_EX) {
		length1 = FMUL(length1, measured_ex(ex_size)->value);
		unit1 = ex_size->unit;
	}

	if (unit2 == CSS_UNIT_EX) {
		length2 = FMUL(length2, measured_ex(ex_size)->value);
		unit2 = ex_size->unit;
	}

	return set(style, type, length1, unit1, length2, unit2);
}

