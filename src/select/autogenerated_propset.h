/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2017 The NetSurf Project
 */

#ifndef CSS_COMPUTED_PROPSET_H_
#define CSS_COMPUTED_PROPSET_H_

#include "select/propget.h"


#define ACCENT_COLOR_INDEX 19
#define ACCENT_COLOR_SHIFT 1
#define ACCENT_COLOR_MASK 0x2

static inline css_error set_accent_color(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[ACCENT_COLOR_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~ACCENT_COLOR_MASK) | (((uint32_t)type & 0x1) <<
			ACCENT_COLOR_SHIFT);

	lwc_string *old_string = style->i.accent_color;

	if (string != NULL) {
		style->i.accent_color = lwc_string_ref(string);
	} else {
		style->i.accent_color = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef ACCENT_COLOR_INDEX
#undef ACCENT_COLOR_SHIFT
#undef ACCENT_COLOR_MASK

#define ALIGN_CONTENT_INDEX 13
#define ALIGN_CONTENT_SHIFT 20
#define ALIGN_CONTENT_MASK 0x3f00000

static inline css_error set_align_content(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[ALIGN_CONTENT_INDEX];

	/* 6bits: tttttt : type */
	*bits = (*bits & ~ALIGN_CONTENT_MASK) | (((uint32_t)type & 0x3f) <<
			ALIGN_CONTENT_SHIFT);

	return CSS_OK;
}
#undef ALIGN_CONTENT_INDEX
#undef ALIGN_CONTENT_SHIFT
#undef ALIGN_CONTENT_MASK

#define ALIGN_ITEMS_INDEX 13
#define ALIGN_ITEMS_SHIFT 26
#define ALIGN_ITEMS_MASK 0xfc000000

static inline css_error set_align_items(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[ALIGN_ITEMS_INDEX];

	/* 6bits: tttttt : type */
	*bits = (*bits & ~ALIGN_ITEMS_MASK) | (((uint32_t)type & 0x3f) <<
			ALIGN_ITEMS_SHIFT);

	return CSS_OK;
}
#undef ALIGN_ITEMS_INDEX
#undef ALIGN_ITEMS_SHIFT
#undef ALIGN_ITEMS_MASK

#define ALIGN_SELF_INDEX 9
#define ALIGN_SELF_SHIFT 2
#define ALIGN_SELF_MASK 0xfc

static inline css_error set_align_self(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[ALIGN_SELF_INDEX];

	/* 6bits: tttttt : type */
	*bits = (*bits & ~ALIGN_SELF_MASK) | (((uint32_t)type & 0x3f) <<
			ALIGN_SELF_SHIFT);

	return CSS_OK;
}
#undef ALIGN_SELF_INDEX
#undef ALIGN_SELF_SHIFT
#undef ALIGN_SELF_MASK

#define APPEARANCE_INDEX 19
#define APPEARANCE_SHIFT 2
#define APPEARANCE_MASK 0x4

static inline css_error set_appearance(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[APPEARANCE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~APPEARANCE_MASK) | (((uint32_t)type & 0x1) <<
			APPEARANCE_SHIFT);

	lwc_string *old_string = style->i.appearance;

	if (string != NULL) {
		style->i.appearance = lwc_string_ref(string);
	} else {
		style->i.appearance = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef APPEARANCE_INDEX
#undef APPEARANCE_SHIFT
#undef APPEARANCE_MASK

#define ASPECT_RATIO_INDEX 19
#define ASPECT_RATIO_SHIFT 3
#define ASPECT_RATIO_MASK 0x8

static inline css_error set_aspect_ratio(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[ASPECT_RATIO_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~ASPECT_RATIO_MASK) | (((uint32_t)type & 0x1) <<
			ASPECT_RATIO_SHIFT);

	lwc_string *old_string = style->i.aspect_ratio;

	if (string != NULL) {
		style->i.aspect_ratio = lwc_string_ref(string);
	} else {
		style->i.aspect_ratio = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef ASPECT_RATIO_INDEX
#undef ASPECT_RATIO_SHIFT
#undef ASPECT_RATIO_MASK

#define BACKDROP_FILTER_INDEX 19
#define BACKDROP_FILTER_SHIFT 4
#define BACKDROP_FILTER_MASK 0x10

static inline css_error set_backdrop_filter(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKDROP_FILTER_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKDROP_FILTER_MASK) | (((uint32_t)type & 0x1) <<
			BACKDROP_FILTER_SHIFT);

	lwc_string *old_string = style->i.backdrop_filter;

	if (string != NULL) {
		style->i.backdrop_filter = lwc_string_ref(string);
	} else {
		style->i.backdrop_filter = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKDROP_FILTER_INDEX
#undef BACKDROP_FILTER_SHIFT
#undef BACKDROP_FILTER_MASK

#define BACKFACE_VISIBILITY_INDEX 19
#define BACKFACE_VISIBILITY_SHIFT 5
#define BACKFACE_VISIBILITY_MASK 0x20

static inline css_error set_backface_visibility(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKFACE_VISIBILITY_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKFACE_VISIBILITY_MASK) | (((uint32_t)type & 0x1)
			<< BACKFACE_VISIBILITY_SHIFT);

	lwc_string *old_string = style->i.backface_visibility;

	if (string != NULL) {
		style->i.backface_visibility = lwc_string_ref(string);
	} else {
		style->i.backface_visibility = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKFACE_VISIBILITY_INDEX
#undef BACKFACE_VISIBILITY_SHIFT
#undef BACKFACE_VISIBILITY_MASK

#define BACKGROUND_ATTACHMENT_INDEX 19
#define BACKGROUND_ATTACHMENT_SHIFT 6
#define BACKGROUND_ATTACHMENT_MASK 0x40

static inline css_error set_background_attachment(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_ATTACHMENT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_ATTACHMENT_MASK) | (((uint32_t)type & 0x1)
			<< BACKGROUND_ATTACHMENT_SHIFT);

	lwc_string *old_string = style->i.background_attachment;

	if (string != NULL) {
		style->i.background_attachment = lwc_string_ref(string);
	} else {
		style->i.background_attachment = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_ATTACHMENT_INDEX
#undef BACKGROUND_ATTACHMENT_SHIFT
#undef BACKGROUND_ATTACHMENT_MASK

#define BACKGROUND_BLEND_MODE_INDEX 19
#define BACKGROUND_BLEND_MODE_SHIFT 7
#define BACKGROUND_BLEND_MODE_MASK 0x80

static inline css_error set_background_blend_mode(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_BLEND_MODE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_BLEND_MODE_MASK) | (((uint32_t)type & 0x1)
			<< BACKGROUND_BLEND_MODE_SHIFT);

	lwc_string *old_string = style->i.background_blend_mode;

	if (string != NULL) {
		style->i.background_blend_mode = lwc_string_ref(string);
	} else {
		style->i.background_blend_mode = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_BLEND_MODE_INDEX
#undef BACKGROUND_BLEND_MODE_SHIFT
#undef BACKGROUND_BLEND_MODE_MASK

#define BACKGROUND_CLIP_INDEX 19
#define BACKGROUND_CLIP_SHIFT 8
#define BACKGROUND_CLIP_MASK 0x100

static inline css_error set_background_clip(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_CLIP_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_CLIP_MASK) | (((uint32_t)type & 0x1) <<
			BACKGROUND_CLIP_SHIFT);

	lwc_string *old_string = style->i.background_clip;

	if (string != NULL) {
		style->i.background_clip = lwc_string_ref(string);
	} else {
		style->i.background_clip = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_CLIP_INDEX
#undef BACKGROUND_CLIP_SHIFT
#undef BACKGROUND_CLIP_MASK

#define BACKGROUND_COLOR_INDEX 15
#define BACKGROUND_COLOR_SHIFT 14
#define BACKGROUND_COLOR_MASK 0xc000

static inline css_error set_background_color(css_computed_style *style, uint8_t
		type, css_color color)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_COLOR_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~BACKGROUND_COLOR_MASK) | (((uint32_t)type & 0x3) <<
			BACKGROUND_COLOR_SHIFT);

	style->i.background_color = color;

	return CSS_OK;
}
#undef BACKGROUND_COLOR_INDEX
#undef BACKGROUND_COLOR_SHIFT
#undef BACKGROUND_COLOR_MASK

#define BACKGROUND_IMAGE_INDEX 19
#define BACKGROUND_IMAGE_SHIFT 9
#define BACKGROUND_IMAGE_MASK 0x200

static inline css_error set_background_image(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_IMAGE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_IMAGE_MASK) | (((uint32_t)type & 0x1) <<
			BACKGROUND_IMAGE_SHIFT);

	lwc_string *old_string = style->i.background_image;

	if (string != NULL) {
		style->i.background_image = lwc_string_ref(string);
	} else {
		style->i.background_image = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_IMAGE_INDEX
#undef BACKGROUND_IMAGE_SHIFT
#undef BACKGROUND_IMAGE_MASK

#define BACKGROUND_IMAGES_INDEX 19
#define BACKGROUND_IMAGES_SHIFT 10
#define BACKGROUND_IMAGES_MASK 0x400

static inline css_error set_background_images(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_IMAGES_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_IMAGES_MASK) | (((uint32_t)type & 0x1) <<
			BACKGROUND_IMAGES_SHIFT);

	lwc_string *old_string = style->i.background_images;

	if (string != NULL) {
		style->i.background_images = lwc_string_ref(string);
	} else {
		style->i.background_images = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_IMAGES_INDEX
#undef BACKGROUND_IMAGES_SHIFT
#undef BACKGROUND_IMAGES_MASK

#define BACKGROUND_ORIGIN_INDEX 19
#define BACKGROUND_ORIGIN_SHIFT 11
#define BACKGROUND_ORIGIN_MASK 0x800

static inline css_error set_background_origin(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_ORIGIN_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_ORIGIN_MASK) | (((uint32_t)type & 0x1) <<
			BACKGROUND_ORIGIN_SHIFT);

	lwc_string *old_string = style->i.background_origin;

	if (string != NULL) {
		style->i.background_origin = lwc_string_ref(string);
	} else {
		style->i.background_origin = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_ORIGIN_INDEX
#undef BACKGROUND_ORIGIN_SHIFT
#undef BACKGROUND_ORIGIN_MASK

#define BACKGROUND_POSITION_INDEX 12
#define BACKGROUND_POSITION_SHIFT 10
#define BACKGROUND_POSITION_MASK 0x1ffc00

static inline css_error set_background_position(css_computed_style *style,
		uint8_t type, css_fixed length_a, css_unit unit_a, css_fixed
		length_b, css_unit unit_b)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_POSITION_INDEX];

	/* 11bits: aaaaabbbbbt : unit_a | unit_b | type */
	*bits = (*bits & ~BACKGROUND_POSITION_MASK) | ((((uint32_t)type & 0x1)
			| (unit_b << 1) | (unit_a << 6)) <<
			BACKGROUND_POSITION_SHIFT);

	style->i.background_position_a = length_a;

	style->i.background_position_b = length_b;

	return CSS_OK;
}
#undef BACKGROUND_POSITION_INDEX
#undef BACKGROUND_POSITION_SHIFT
#undef BACKGROUND_POSITION_MASK

#define BACKGROUND_POSITIONS_INDEX 19
#define BACKGROUND_POSITIONS_SHIFT 12
#define BACKGROUND_POSITIONS_MASK 0x1000

static inline css_error set_background_positions(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_POSITIONS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_POSITIONS_MASK) | (((uint32_t)type & 0x1)
			<< BACKGROUND_POSITIONS_SHIFT);

	lwc_string *old_string = style->i.background_positions;

	if (string != NULL) {
		style->i.background_positions = lwc_string_ref(string);
	} else {
		style->i.background_positions = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_POSITIONS_INDEX
#undef BACKGROUND_POSITIONS_SHIFT
#undef BACKGROUND_POSITIONS_MASK

#define BACKGROUND_REPEAT_INDEX 10
#define BACKGROUND_REPEAT_SHIFT 2
#define BACKGROUND_REPEAT_MASK 0x1c

static inline css_error set_background_repeat(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_REPEAT_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~BACKGROUND_REPEAT_MASK) | (((uint32_t)type & 0x7) <<
			BACKGROUND_REPEAT_SHIFT);

	return CSS_OK;
}
#undef BACKGROUND_REPEAT_INDEX
#undef BACKGROUND_REPEAT_SHIFT
#undef BACKGROUND_REPEAT_MASK

#define BACKGROUND_REPEATS_INDEX 19
#define BACKGROUND_REPEATS_SHIFT 13
#define BACKGROUND_REPEATS_MASK 0x2000

static inline css_error set_background_repeats(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_REPEATS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_REPEATS_MASK) | (((uint32_t)type & 0x1) <<
			BACKGROUND_REPEATS_SHIFT);

	lwc_string *old_string = style->i.background_repeats;

	if (string != NULL) {
		style->i.background_repeats = lwc_string_ref(string);
	} else {
		style->i.background_repeats = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_REPEATS_INDEX
#undef BACKGROUND_REPEATS_SHIFT
#undef BACKGROUND_REPEATS_MASK

#define BACKGROUND_SIZE_INDEX 19
#define BACKGROUND_SIZE_SHIFT 14
#define BACKGROUND_SIZE_MASK 0x4000

static inline css_error set_background_size(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BACKGROUND_SIZE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BACKGROUND_SIZE_MASK) | (((uint32_t)type & 0x1) <<
			BACKGROUND_SIZE_SHIFT);

	lwc_string *old_string = style->i.background_size;

	if (string != NULL) {
		style->i.background_size = lwc_string_ref(string);
	} else {
		style->i.background_size = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BACKGROUND_SIZE_INDEX
#undef BACKGROUND_SIZE_SHIFT
#undef BACKGROUND_SIZE_MASK

#define BASELINE_SOURCE_INDEX 19
#define BASELINE_SOURCE_SHIFT 15
#define BASELINE_SOURCE_MASK 0x8000

static inline css_error set_baseline_source(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BASELINE_SOURCE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BASELINE_SOURCE_MASK) | (((uint32_t)type & 0x1) <<
			BASELINE_SOURCE_SHIFT);

	lwc_string *old_string = style->i.baseline_source;

	if (string != NULL) {
		style->i.baseline_source = lwc_string_ref(string);
	} else {
		style->i.baseline_source = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BASELINE_SOURCE_INDEX
#undef BASELINE_SOURCE_SHIFT
#undef BASELINE_SOURCE_MASK

#define BORDER_BOTTOM_COLOR_INDEX 15
#define BORDER_BOTTOM_COLOR_SHIFT 16
#define BORDER_BOTTOM_COLOR_MASK 0x30000

static inline css_error set_border_bottom_color(css_computed_style *style,
		uint8_t type, css_color color)
{
	uint32_t *bits = &style->i.bits[BORDER_BOTTOM_COLOR_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~BORDER_BOTTOM_COLOR_MASK) | (((uint32_t)type & 0x3)
			<< BORDER_BOTTOM_COLOR_SHIFT);

	style->i.border_bottom_color = color;

	return CSS_OK;
}
#undef BORDER_BOTTOM_COLOR_INDEX
#undef BORDER_BOTTOM_COLOR_SHIFT
#undef BORDER_BOTTOM_COLOR_MASK

#define BORDER_BOTTOM_LEFT_RADIUS_INDEX 19
#define BORDER_BOTTOM_LEFT_RADIUS_SHIFT 16
#define BORDER_BOTTOM_LEFT_RADIUS_MASK 0x10000

static inline css_error set_border_bottom_left_radius(css_computed_style
		*style, uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_BOTTOM_LEFT_RADIUS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_BOTTOM_LEFT_RADIUS_MASK) | (((uint32_t)type &
			0x1) << BORDER_BOTTOM_LEFT_RADIUS_SHIFT);

	lwc_string *old_string = style->i.border_bottom_left_radius;

	if (string != NULL) {
		style->i.border_bottom_left_radius = lwc_string_ref(string);
	} else {
		style->i.border_bottom_left_radius = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_BOTTOM_LEFT_RADIUS_INDEX
#undef BORDER_BOTTOM_LEFT_RADIUS_SHIFT
#undef BORDER_BOTTOM_LEFT_RADIUS_MASK

#define BORDER_BOTTOM_RIGHT_RADIUS_INDEX 19
#define BORDER_BOTTOM_RIGHT_RADIUS_SHIFT 17
#define BORDER_BOTTOM_RIGHT_RADIUS_MASK 0x20000

static inline css_error set_border_bottom_right_radius(css_computed_style
		*style, uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_BOTTOM_RIGHT_RADIUS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_BOTTOM_RIGHT_RADIUS_MASK) | (((uint32_t)type &
			0x1) << BORDER_BOTTOM_RIGHT_RADIUS_SHIFT);

	lwc_string *old_string = style->i.border_bottom_right_radius;

	if (string != NULL) {
		style->i.border_bottom_right_radius = lwc_string_ref(string);
	} else {
		style->i.border_bottom_right_radius = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_BOTTOM_RIGHT_RADIUS_INDEX
#undef BORDER_BOTTOM_RIGHT_RADIUS_SHIFT
#undef BORDER_BOTTOM_RIGHT_RADIUS_MASK

#define BORDER_BOTTOM_STYLE_INDEX 14
#define BORDER_BOTTOM_STYLE_SHIFT 4
#define BORDER_BOTTOM_STYLE_MASK 0xf0

static inline css_error set_border_bottom_style(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[BORDER_BOTTOM_STYLE_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~BORDER_BOTTOM_STYLE_MASK) | (((uint32_t)type & 0xf)
			<< BORDER_BOTTOM_STYLE_SHIFT);

	return CSS_OK;
}
#undef BORDER_BOTTOM_STYLE_INDEX
#undef BORDER_BOTTOM_STYLE_SHIFT
#undef BORDER_BOTTOM_STYLE_MASK

#define BORDER_BOTTOM_WIDTH_INDEX 7
#define BORDER_BOTTOM_WIDTH_SHIFT 24
#define BORDER_BOTTOM_WIDTH_MASK 0xff000000

static inline css_error set_border_bottom_width(css_computed_style *style,
		uint8_t type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[BORDER_BOTTOM_WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~BORDER_BOTTOM_WIDTH_MASK) | ((((uint32_t)type & 0x7)
			| (unit << 3)) << BORDER_BOTTOM_WIDTH_SHIFT);

	style->i.border_bottom_width = length;

	return CSS_OK;
}
#undef BORDER_BOTTOM_WIDTH_INDEX
#undef BORDER_BOTTOM_WIDTH_SHIFT
#undef BORDER_BOTTOM_WIDTH_MASK

#define BORDER_COLLAPSE_INDEX 15
#define BORDER_COLLAPSE_SHIFT 18
#define BORDER_COLLAPSE_MASK 0xc0000

static inline css_error set_border_collapse(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[BORDER_COLLAPSE_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~BORDER_COLLAPSE_MASK) | (((uint32_t)type & 0x3) <<
			BORDER_COLLAPSE_SHIFT);

	return CSS_OK;
}
#undef BORDER_COLLAPSE_INDEX
#undef BORDER_COLLAPSE_SHIFT
#undef BORDER_COLLAPSE_MASK

#define BORDER_IMAGE_OUTSET_INDEX 19
#define BORDER_IMAGE_OUTSET_SHIFT 18
#define BORDER_IMAGE_OUTSET_MASK 0x40000

static inline css_error set_border_image_outset(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_IMAGE_OUTSET_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_IMAGE_OUTSET_MASK) | (((uint32_t)type & 0x1)
			<< BORDER_IMAGE_OUTSET_SHIFT);

	lwc_string *old_string = style->i.border_image_outset;

	if (string != NULL) {
		style->i.border_image_outset = lwc_string_ref(string);
	} else {
		style->i.border_image_outset = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_IMAGE_OUTSET_INDEX
#undef BORDER_IMAGE_OUTSET_SHIFT
#undef BORDER_IMAGE_OUTSET_MASK

#define BORDER_IMAGE_REPEAT_INDEX 19
#define BORDER_IMAGE_REPEAT_SHIFT 19
#define BORDER_IMAGE_REPEAT_MASK 0x80000

static inline css_error set_border_image_repeat(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_IMAGE_REPEAT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_IMAGE_REPEAT_MASK) | (((uint32_t)type & 0x1)
			<< BORDER_IMAGE_REPEAT_SHIFT);

	lwc_string *old_string = style->i.border_image_repeat;

	if (string != NULL) {
		style->i.border_image_repeat = lwc_string_ref(string);
	} else {
		style->i.border_image_repeat = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_IMAGE_REPEAT_INDEX
#undef BORDER_IMAGE_REPEAT_SHIFT
#undef BORDER_IMAGE_REPEAT_MASK

#define BORDER_IMAGE_SLICE_INDEX 19
#define BORDER_IMAGE_SLICE_SHIFT 20
#define BORDER_IMAGE_SLICE_MASK 0x100000

static inline css_error set_border_image_slice(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_IMAGE_SLICE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_IMAGE_SLICE_MASK) | (((uint32_t)type & 0x1) <<
			BORDER_IMAGE_SLICE_SHIFT);

	lwc_string *old_string = style->i.border_image_slice;

	if (string != NULL) {
		style->i.border_image_slice = lwc_string_ref(string);
	} else {
		style->i.border_image_slice = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_IMAGE_SLICE_INDEX
#undef BORDER_IMAGE_SLICE_SHIFT
#undef BORDER_IMAGE_SLICE_MASK

#define BORDER_IMAGE_SOURCE_INDEX 19
#define BORDER_IMAGE_SOURCE_SHIFT 21
#define BORDER_IMAGE_SOURCE_MASK 0x200000

static inline css_error set_border_image_source(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_IMAGE_SOURCE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_IMAGE_SOURCE_MASK) | (((uint32_t)type & 0x1)
			<< BORDER_IMAGE_SOURCE_SHIFT);

	lwc_string *old_string = style->i.border_image_source;

	if (string != NULL) {
		style->i.border_image_source = lwc_string_ref(string);
	} else {
		style->i.border_image_source = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_IMAGE_SOURCE_INDEX
#undef BORDER_IMAGE_SOURCE_SHIFT
#undef BORDER_IMAGE_SOURCE_MASK

#define BORDER_IMAGE_WIDTH_INDEX 19
#define BORDER_IMAGE_WIDTH_SHIFT 22
#define BORDER_IMAGE_WIDTH_MASK 0x400000

static inline css_error set_border_image_width(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_IMAGE_WIDTH_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_IMAGE_WIDTH_MASK) | (((uint32_t)type & 0x1) <<
			BORDER_IMAGE_WIDTH_SHIFT);

	lwc_string *old_string = style->i.border_image_width;

	if (string != NULL) {
		style->i.border_image_width = lwc_string_ref(string);
	} else {
		style->i.border_image_width = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_IMAGE_WIDTH_INDEX
#undef BORDER_IMAGE_WIDTH_SHIFT
#undef BORDER_IMAGE_WIDTH_MASK

#define BORDER_LEFT_COLOR_INDEX 15
#define BORDER_LEFT_COLOR_SHIFT 20
#define BORDER_LEFT_COLOR_MASK 0x300000

static inline css_error set_border_left_color(css_computed_style *style,
		uint8_t type, css_color color)
{
	uint32_t *bits = &style->i.bits[BORDER_LEFT_COLOR_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~BORDER_LEFT_COLOR_MASK) | (((uint32_t)type & 0x3) <<
			BORDER_LEFT_COLOR_SHIFT);

	style->i.border_left_color = color;

	return CSS_OK;
}
#undef BORDER_LEFT_COLOR_INDEX
#undef BORDER_LEFT_COLOR_SHIFT
#undef BORDER_LEFT_COLOR_MASK

#define BORDER_LEFT_STYLE_INDEX 14
#define BORDER_LEFT_STYLE_SHIFT 8
#define BORDER_LEFT_STYLE_MASK 0xf00

static inline css_error set_border_left_style(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[BORDER_LEFT_STYLE_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~BORDER_LEFT_STYLE_MASK) | (((uint32_t)type & 0xf) <<
			BORDER_LEFT_STYLE_SHIFT);

	return CSS_OK;
}
#undef BORDER_LEFT_STYLE_INDEX
#undef BORDER_LEFT_STYLE_SHIFT
#undef BORDER_LEFT_STYLE_MASK

#define BORDER_LEFT_WIDTH_INDEX 2
#define BORDER_LEFT_WIDTH_SHIFT 0
#define BORDER_LEFT_WIDTH_MASK 0xff

static inline css_error set_border_left_width(css_computed_style *style,
		uint8_t type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[BORDER_LEFT_WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~BORDER_LEFT_WIDTH_MASK) | ((((uint32_t)type & 0x7) | (
			unit << 3)) << BORDER_LEFT_WIDTH_SHIFT);

	style->i.border_left_width = length;

	return CSS_OK;
}
#undef BORDER_LEFT_WIDTH_INDEX
#undef BORDER_LEFT_WIDTH_SHIFT
#undef BORDER_LEFT_WIDTH_MASK

#define BORDER_RIGHT_COLOR_INDEX 15
#define BORDER_RIGHT_COLOR_SHIFT 22
#define BORDER_RIGHT_COLOR_MASK 0xc00000

static inline css_error set_border_right_color(css_computed_style *style,
		uint8_t type, css_color color)
{
	uint32_t *bits = &style->i.bits[BORDER_RIGHT_COLOR_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~BORDER_RIGHT_COLOR_MASK) | (((uint32_t)type & 0x3) <<
			BORDER_RIGHT_COLOR_SHIFT);

	style->i.border_right_color = color;

	return CSS_OK;
}
#undef BORDER_RIGHT_COLOR_INDEX
#undef BORDER_RIGHT_COLOR_SHIFT
#undef BORDER_RIGHT_COLOR_MASK

#define BORDER_RIGHT_STYLE_INDEX 14
#define BORDER_RIGHT_STYLE_SHIFT 12
#define BORDER_RIGHT_STYLE_MASK 0xf000

static inline css_error set_border_right_style(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[BORDER_RIGHT_STYLE_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~BORDER_RIGHT_STYLE_MASK) | (((uint32_t)type & 0xf) <<
			BORDER_RIGHT_STYLE_SHIFT);

	return CSS_OK;
}
#undef BORDER_RIGHT_STYLE_INDEX
#undef BORDER_RIGHT_STYLE_SHIFT
#undef BORDER_RIGHT_STYLE_MASK

#define BORDER_RIGHT_WIDTH_INDEX 2
#define BORDER_RIGHT_WIDTH_SHIFT 8
#define BORDER_RIGHT_WIDTH_MASK 0xff00

static inline css_error set_border_right_width(css_computed_style *style,
		uint8_t type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[BORDER_RIGHT_WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~BORDER_RIGHT_WIDTH_MASK) | ((((uint32_t)type & 0x7) |
			(unit << 3)) << BORDER_RIGHT_WIDTH_SHIFT);

	style->i.border_right_width = length;

	return CSS_OK;
}
#undef BORDER_RIGHT_WIDTH_INDEX
#undef BORDER_RIGHT_WIDTH_SHIFT
#undef BORDER_RIGHT_WIDTH_MASK

#define BORDER_SPACING_INDEX 12
#define BORDER_SPACING_SHIFT 21
#define BORDER_SPACING_MASK 0xffe00000

static inline css_error set_border_spacing(css_computed_style *style, uint8_t
		type, css_fixed length_a, css_unit unit_a, css_fixed length_b,
		css_unit unit_b)
{
	uint32_t *bits = &style->i.bits[BORDER_SPACING_INDEX];

	/* 11bits: aaaaabbbbbt : unit_a | unit_b | type */
	*bits = (*bits & ~BORDER_SPACING_MASK) | ((((uint32_t)type & 0x1) | (
			unit_b << 1) | (unit_a << 6)) << BORDER_SPACING_SHIFT);

	style->i.border_spacing_a = length_a;

	style->i.border_spacing_b = length_b;

	return CSS_OK;
}
#undef BORDER_SPACING_INDEX
#undef BORDER_SPACING_SHIFT
#undef BORDER_SPACING_MASK

#define BORDER_TOP_COLOR_INDEX 15
#define BORDER_TOP_COLOR_SHIFT 24
#define BORDER_TOP_COLOR_MASK 0x3000000

static inline css_error set_border_top_color(css_computed_style *style, uint8_t
		type, css_color color)
{
	uint32_t *bits = &style->i.bits[BORDER_TOP_COLOR_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~BORDER_TOP_COLOR_MASK) | (((uint32_t)type & 0x3) <<
			BORDER_TOP_COLOR_SHIFT);

	style->i.border_top_color = color;

	return CSS_OK;
}
#undef BORDER_TOP_COLOR_INDEX
#undef BORDER_TOP_COLOR_SHIFT
#undef BORDER_TOP_COLOR_MASK

#define BORDER_TOP_LEFT_RADIUS_INDEX 19
#define BORDER_TOP_LEFT_RADIUS_SHIFT 23
#define BORDER_TOP_LEFT_RADIUS_MASK 0x800000

static inline css_error set_border_top_left_radius(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_TOP_LEFT_RADIUS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_TOP_LEFT_RADIUS_MASK) | (((uint32_t)type &
			0x1) << BORDER_TOP_LEFT_RADIUS_SHIFT);

	lwc_string *old_string = style->i.border_top_left_radius;

	if (string != NULL) {
		style->i.border_top_left_radius = lwc_string_ref(string);
	} else {
		style->i.border_top_left_radius = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_TOP_LEFT_RADIUS_INDEX
#undef BORDER_TOP_LEFT_RADIUS_SHIFT
#undef BORDER_TOP_LEFT_RADIUS_MASK

#define BORDER_TOP_RIGHT_RADIUS_INDEX 19
#define BORDER_TOP_RIGHT_RADIUS_SHIFT 24
#define BORDER_TOP_RIGHT_RADIUS_MASK 0x1000000

static inline css_error set_border_top_right_radius(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BORDER_TOP_RIGHT_RADIUS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BORDER_TOP_RIGHT_RADIUS_MASK) | (((uint32_t)type &
			0x1) << BORDER_TOP_RIGHT_RADIUS_SHIFT);

	lwc_string *old_string = style->i.border_top_right_radius;

	if (string != NULL) {
		style->i.border_top_right_radius = lwc_string_ref(string);
	} else {
		style->i.border_top_right_radius = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BORDER_TOP_RIGHT_RADIUS_INDEX
#undef BORDER_TOP_RIGHT_RADIUS_SHIFT
#undef BORDER_TOP_RIGHT_RADIUS_MASK

#define BORDER_TOP_STYLE_INDEX 14
#define BORDER_TOP_STYLE_SHIFT 16
#define BORDER_TOP_STYLE_MASK 0xf0000

static inline css_error set_border_top_style(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[BORDER_TOP_STYLE_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~BORDER_TOP_STYLE_MASK) | (((uint32_t)type & 0xf) <<
			BORDER_TOP_STYLE_SHIFT);

	return CSS_OK;
}
#undef BORDER_TOP_STYLE_INDEX
#undef BORDER_TOP_STYLE_SHIFT
#undef BORDER_TOP_STYLE_MASK

#define BORDER_TOP_WIDTH_INDEX 2
#define BORDER_TOP_WIDTH_SHIFT 16
#define BORDER_TOP_WIDTH_MASK 0xff0000

static inline css_error set_border_top_width(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[BORDER_TOP_WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~BORDER_TOP_WIDTH_MASK) | ((((uint32_t)type & 0x7) | (
			unit << 3)) << BORDER_TOP_WIDTH_SHIFT);

	style->i.border_top_width = length;

	return CSS_OK;
}
#undef BORDER_TOP_WIDTH_INDEX
#undef BORDER_TOP_WIDTH_SHIFT
#undef BORDER_TOP_WIDTH_MASK

#define BOTTOM_INDEX 6
#define BOTTOM_SHIFT 4
#define BOTTOM_MASK 0x7f0

static inline css_error set_bottom(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[BOTTOM_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~BOTTOM_MASK) | ((((uint32_t)type & 0x3) | (unit <<
			2)) << BOTTOM_SHIFT);

	style->i.bottom = length;

	return CSS_OK;
}
#undef BOTTOM_INDEX
#undef BOTTOM_SHIFT
#undef BOTTOM_MASK

#define BOX_SHADOW_INDEX 19
#define BOX_SHADOW_SHIFT 25
#define BOX_SHADOW_MASK 0x2000000

static inline css_error set_box_shadow(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[BOX_SHADOW_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~BOX_SHADOW_MASK) | (((uint32_t)type & 0x1) <<
			BOX_SHADOW_SHIFT);

	lwc_string *old_string = style->i.box_shadow;

	if (string != NULL) {
		style->i.box_shadow = lwc_string_ref(string);
	} else {
		style->i.box_shadow = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef BOX_SHADOW_INDEX
#undef BOX_SHADOW_SHIFT
#undef BOX_SHADOW_MASK

#define BOX_SIZING_INDEX 15
#define BOX_SIZING_SHIFT 26
#define BOX_SIZING_MASK 0xc000000

static inline css_error set_box_sizing(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[BOX_SIZING_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~BOX_SIZING_MASK) | (((uint32_t)type & 0x3) <<
			BOX_SIZING_SHIFT);

	return CSS_OK;
}
#undef BOX_SIZING_INDEX
#undef BOX_SIZING_SHIFT
#undef BOX_SIZING_MASK

#define BREAK_AFTER_INDEX 14
#define BREAK_AFTER_SHIFT 20
#define BREAK_AFTER_MASK 0xf00000

static inline css_error set_break_after(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[BREAK_AFTER_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~BREAK_AFTER_MASK) | (((uint32_t)type & 0xf) <<
			BREAK_AFTER_SHIFT);

	return CSS_OK;
}
#undef BREAK_AFTER_INDEX
#undef BREAK_AFTER_SHIFT
#undef BREAK_AFTER_MASK

#define BREAK_BEFORE_INDEX 14
#define BREAK_BEFORE_SHIFT 24
#define BREAK_BEFORE_MASK 0xf000000

static inline css_error set_break_before(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[BREAK_BEFORE_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~BREAK_BEFORE_MASK) | (((uint32_t)type & 0xf) <<
			BREAK_BEFORE_SHIFT);

	return CSS_OK;
}
#undef BREAK_BEFORE_INDEX
#undef BREAK_BEFORE_SHIFT
#undef BREAK_BEFORE_MASK

#define BREAK_INSIDE_INDEX 14
#define BREAK_INSIDE_SHIFT 28
#define BREAK_INSIDE_MASK 0xf0000000

static inline css_error set_break_inside(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[BREAK_INSIDE_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~BREAK_INSIDE_MASK) | (((uint32_t)type & 0xf) <<
			BREAK_INSIDE_SHIFT);

	return CSS_OK;
}
#undef BREAK_INSIDE_INDEX
#undef BREAK_INSIDE_SHIFT
#undef BREAK_INSIDE_MASK

#define CAPTION_SIDE_INDEX 15
#define CAPTION_SIDE_SHIFT 28
#define CAPTION_SIDE_MASK 0x30000000

static inline css_error set_caption_side(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[CAPTION_SIDE_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~CAPTION_SIDE_MASK) | (((uint32_t)type & 0x3) <<
			CAPTION_SIDE_SHIFT);

	return CSS_OK;
}
#undef CAPTION_SIDE_INDEX
#undef CAPTION_SIDE_SHIFT
#undef CAPTION_SIDE_MASK

#define CARET_COLOR_INDEX 19
#define CARET_COLOR_SHIFT 26
#define CARET_COLOR_MASK 0x4000000

static inline css_error set_caret_color(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CARET_COLOR_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CARET_COLOR_MASK) | (((uint32_t)type & 0x1) <<
			CARET_COLOR_SHIFT);

	lwc_string *old_string = style->i.caret_color;

	if (string != NULL) {
		style->i.caret_color = lwc_string_ref(string);
	} else {
		style->i.caret_color = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CARET_COLOR_INDEX
#undef CARET_COLOR_SHIFT
#undef CARET_COLOR_MASK

#define CLEAR_INDEX 10
#define CLEAR_SHIFT 5
#define CLEAR_MASK 0xe0

static inline css_error set_clear(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[CLEAR_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~CLEAR_MASK) | (((uint32_t)type & 0x7) << CLEAR_SHIFT);

	return CSS_OK;
}
#undef CLEAR_INDEX
#undef CLEAR_SHIFT
#undef CLEAR_MASK

#define CLIP_INDEX 4
#define CLIP_SHIFT 6
#define CLIP_MASK 0xffffffc0
static inline css_error set_clip(
		css_computed_style *style, uint8_t type,
		css_computed_clip_rect *rect)
{
	uint32_t *bits;

	bits = &style->i.bits[CLIP_INDEX];

	/*
	26bits: tt tttr rrrr bbbb blll llTR BLyy:
	units: top | right | bottom | left
	opcodes: top | right | bottom | left | type
	*/
	*bits = (*bits & ~CLIP_MASK) |
			((type & 0x3) << CLIP_SHIFT);

	if (type == CSS_CLIP_RECT) {
		*bits |= (((rect->top_auto ? 0x20 : 0) |
				(rect->right_auto ? 0x10 : 0) |
				(rect->bottom_auto ? 0x8 : 0) |
				(rect->left_auto ? 0x4 : 0)) << CLIP_SHIFT);

		*bits |= (((rect->tunit << 5) | rect->runit)
				<< (CLIP_SHIFT + 16));

		*bits |= (((rect->bunit << 5) | rect->lunit)
				<< (CLIP_SHIFT + 6));

		style->i.clip_a = rect->top;
		style->i.clip_b = rect->right;
		style->i.clip_c = rect->bottom;
		style->i.clip_d = rect->left;
	}

	return CSS_OK;
}
#undef CLIP_INDEX
#undef CLIP_SHIFT
#undef CLIP_MASK

#define CLIP_PATH_INDEX 19
#define CLIP_PATH_SHIFT 27
#define CLIP_PATH_MASK 0x8000000

static inline css_error set_clip_path(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CLIP_PATH_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CLIP_PATH_MASK) | (((uint32_t)type & 0x1) <<
			CLIP_PATH_SHIFT);

	lwc_string *old_string = style->i.clip_path;

	if (string != NULL) {
		style->i.clip_path = lwc_string_ref(string);
	} else {
		style->i.clip_path = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CLIP_PATH_INDEX
#undef CLIP_PATH_SHIFT
#undef CLIP_PATH_MASK

#define COLOR_INDEX 19
#define COLOR_SHIFT 28
#define COLOR_MASK 0x10000000

static inline css_error set_color(css_computed_style *style, uint8_t type,
		css_color color)
{
	uint32_t *bits = &style->i.bits[COLOR_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~COLOR_MASK) | (((uint32_t)type & 0x1) << COLOR_SHIFT);

	style->i.color = color;

	return CSS_OK;
}
#undef COLOR_INDEX
#undef COLOR_SHIFT
#undef COLOR_MASK

#define COLUMN_COUNT_INDEX 15
#define COLUMN_COUNT_SHIFT 30
#define COLUMN_COUNT_MASK 0xc0000000

static inline css_error set_column_count(css_computed_style *style, uint8_t
		type, int32_t integer)
{
	uint32_t *bits = &style->i.bits[COLUMN_COUNT_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~COLUMN_COUNT_MASK) | (((uint32_t)type & 0x3) <<
			COLUMN_COUNT_SHIFT);

	style->i.column_count = integer;

	return CSS_OK;
}
#undef COLUMN_COUNT_INDEX
#undef COLUMN_COUNT_SHIFT
#undef COLUMN_COUNT_MASK

#define COLUMN_FILL_INDEX 11
#define COLUMN_FILL_SHIFT 0
#define COLUMN_FILL_MASK 0x3

static inline css_error set_column_fill(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[COLUMN_FILL_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~COLUMN_FILL_MASK) | (((uint32_t)type & 0x3) <<
			COLUMN_FILL_SHIFT);

	return CSS_OK;
}
#undef COLUMN_FILL_INDEX
#undef COLUMN_FILL_SHIFT
#undef COLUMN_FILL_MASK

#define COLUMN_GAP_INDEX 2
#define COLUMN_GAP_SHIFT 24
#define COLUMN_GAP_MASK 0xff000000

static inline css_error set_column_gap(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[COLUMN_GAP_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~COLUMN_GAP_MASK) | ((((uint32_t)type & 0x7) | (unit
			<< 3)) << COLUMN_GAP_SHIFT);

	style->i.column_gap = length;

	return CSS_OK;
}
#undef COLUMN_GAP_INDEX
#undef COLUMN_GAP_SHIFT
#undef COLUMN_GAP_MASK

#define COLUMN_RULE_COLOR_INDEX 11
#define COLUMN_RULE_COLOR_SHIFT 2
#define COLUMN_RULE_COLOR_MASK 0xc

static inline css_error set_column_rule_color(css_computed_style *style,
		uint8_t type, css_color color)
{
	uint32_t *bits = &style->i.bits[COLUMN_RULE_COLOR_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~COLUMN_RULE_COLOR_MASK) | (((uint32_t)type & 0x3) <<
			COLUMN_RULE_COLOR_SHIFT);

	style->i.column_rule_color = color;

	return CSS_OK;
}
#undef COLUMN_RULE_COLOR_INDEX
#undef COLUMN_RULE_COLOR_SHIFT
#undef COLUMN_RULE_COLOR_MASK

#define COLUMN_RULE_STYLE_INDEX 13
#define COLUMN_RULE_STYLE_SHIFT 1
#define COLUMN_RULE_STYLE_MASK 0x1e

static inline css_error set_column_rule_style(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[COLUMN_RULE_STYLE_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~COLUMN_RULE_STYLE_MASK) | (((uint32_t)type & 0xf) <<
			COLUMN_RULE_STYLE_SHIFT);

	return CSS_OK;
}
#undef COLUMN_RULE_STYLE_INDEX
#undef COLUMN_RULE_STYLE_SHIFT
#undef COLUMN_RULE_STYLE_MASK

#define COLUMN_RULE_WIDTH_INDEX 1
#define COLUMN_RULE_WIDTH_SHIFT 0
#define COLUMN_RULE_WIDTH_MASK 0xff

static inline css_error set_column_rule_width(css_computed_style *style,
		uint8_t type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[COLUMN_RULE_WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~COLUMN_RULE_WIDTH_MASK) | ((((uint32_t)type & 0x7) | (
			unit << 3)) << COLUMN_RULE_WIDTH_SHIFT);

	style->i.column_rule_width = length;

	return CSS_OK;
}
#undef COLUMN_RULE_WIDTH_INDEX
#undef COLUMN_RULE_WIDTH_SHIFT
#undef COLUMN_RULE_WIDTH_MASK

#define COLUMN_SPAN_INDEX 11
#define COLUMN_SPAN_SHIFT 4
#define COLUMN_SPAN_MASK 0x30

static inline css_error set_column_span(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[COLUMN_SPAN_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~COLUMN_SPAN_MASK) | (((uint32_t)type & 0x3) <<
			COLUMN_SPAN_SHIFT);

	return CSS_OK;
}
#undef COLUMN_SPAN_INDEX
#undef COLUMN_SPAN_SHIFT
#undef COLUMN_SPAN_MASK

#define COLUMN_WIDTH_INDEX 6
#define COLUMN_WIDTH_SHIFT 11
#define COLUMN_WIDTH_MASK 0x3f800

static inline css_error set_column_width(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[COLUMN_WIDTH_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~COLUMN_WIDTH_MASK) | ((((uint32_t)type & 0x3) | (unit
			<< 2)) << COLUMN_WIDTH_SHIFT);

	style->i.column_width = length;

	return CSS_OK;
}
#undef COLUMN_WIDTH_INDEX
#undef COLUMN_WIDTH_SHIFT
#undef COLUMN_WIDTH_MASK

#define CONTAIN_INDEX 19
#define CONTAIN_SHIFT 29
#define CONTAIN_MASK 0x20000000

static inline css_error set_contain(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CONTAIN_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CONTAIN_MASK) | (((uint32_t)type & 0x1) <<
			CONTAIN_SHIFT);

	lwc_string *old_string = style->i.contain;

	if (string != NULL) {
		style->i.contain = lwc_string_ref(string);
	} else {
		style->i.contain = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CONTAIN_INDEX
#undef CONTAIN_SHIFT
#undef CONTAIN_MASK

#define CONTAIN_INTRINSIC_HEIGHT_INDEX 19
#define CONTAIN_INTRINSIC_HEIGHT_SHIFT 30
#define CONTAIN_INTRINSIC_HEIGHT_MASK 0x40000000

static inline css_error set_contain_intrinsic_height(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CONTAIN_INTRINSIC_HEIGHT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CONTAIN_INTRINSIC_HEIGHT_MASK) | (((uint32_t)type &
			0x1) << CONTAIN_INTRINSIC_HEIGHT_SHIFT);

	lwc_string *old_string = style->i.contain_intrinsic_height;

	if (string != NULL) {
		style->i.contain_intrinsic_height = lwc_string_ref(string);
	} else {
		style->i.contain_intrinsic_height = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CONTAIN_INTRINSIC_HEIGHT_INDEX
#undef CONTAIN_INTRINSIC_HEIGHT_SHIFT
#undef CONTAIN_INTRINSIC_HEIGHT_MASK

#define CONTAIN_INTRINSIC_WIDTH_INDEX 19
#define CONTAIN_INTRINSIC_WIDTH_SHIFT 31
#define CONTAIN_INTRINSIC_WIDTH_MASK 0x80000000

static inline css_error set_contain_intrinsic_width(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CONTAIN_INTRINSIC_WIDTH_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CONTAIN_INTRINSIC_WIDTH_MASK) | (((uint32_t)type &
			0x1) << CONTAIN_INTRINSIC_WIDTH_SHIFT);

	lwc_string *old_string = style->i.contain_intrinsic_width;

	if (string != NULL) {
		style->i.contain_intrinsic_width = lwc_string_ref(string);
	} else {
		style->i.contain_intrinsic_width = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CONTAIN_INTRINSIC_WIDTH_INDEX
#undef CONTAIN_INTRINSIC_WIDTH_SHIFT
#undef CONTAIN_INTRINSIC_WIDTH_MASK

#define CONTAINER_NAME_INDEX 18
#define CONTAINER_NAME_SHIFT 0
#define CONTAINER_NAME_MASK 0x1

static inline css_error set_container_name(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CONTAINER_NAME_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CONTAINER_NAME_MASK) | (((uint32_t)type & 0x1) <<
			CONTAINER_NAME_SHIFT);

	lwc_string *old_string = style->i.container_name;

	if (string != NULL) {
		style->i.container_name = lwc_string_ref(string);
	} else {
		style->i.container_name = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CONTAINER_NAME_INDEX
#undef CONTAINER_NAME_SHIFT
#undef CONTAINER_NAME_MASK

#define CONTAINER_TYPE_INDEX 18
#define CONTAINER_TYPE_SHIFT 1
#define CONTAINER_TYPE_MASK 0x2

static inline css_error set_container_type(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CONTAINER_TYPE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CONTAINER_TYPE_MASK) | (((uint32_t)type & 0x1) <<
			CONTAINER_TYPE_SHIFT);

	lwc_string *old_string = style->i.container_type;

	if (string != NULL) {
		style->i.container_type = lwc_string_ref(string);
	} else {
		style->i.container_type = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CONTAINER_TYPE_INDEX
#undef CONTAINER_TYPE_SHIFT
#undef CONTAINER_TYPE_MASK

#define CONTENT_INDEX 11
#define CONTENT_SHIFT 6
#define CONTENT_MASK 0xc0
static inline css_error set_content(
		css_computed_style *style, uint8_t type,
		css_computed_content_item *content)
{
	uint32_t *bits;
	css_computed_content_item *oldcontent;
	css_computed_content_item *c;

	/* 2bits: type */
	bits = &style->i.bits[CONTENT_INDEX];
	oldcontent = style->content;

	*bits = (*bits & ~CONTENT_MASK) |
			((type & 0x3) << CONTENT_SHIFT);

	for (c = content; c != NULL &&
			c->type != CSS_COMPUTED_CONTENT_NONE; c++) {
		switch (c->type) {
		case CSS_COMPUTED_CONTENT_STRING:
			c->data.string = lwc_string_ref(c->data.string);
			break;
		case CSS_COMPUTED_CONTENT_URI:
			c->data.uri = lwc_string_ref(c->data.uri);
			break;
		case CSS_COMPUTED_CONTENT_ATTR:
			c->data.attr = lwc_string_ref(c->data.attr);
			break;
		case CSS_COMPUTED_CONTENT_COUNTER:
			c->data.counter.name =
				lwc_string_ref(c->data.counter.name);
			if (c->data.counter.text != NULL)
				lwc_string_ref(c->data.counter.text);
			break;
		case CSS_COMPUTED_CONTENT_COUNTERS:
			c->data.counters.name =
				lwc_string_ref(c->data.counters.name);
			c->data.counters.sep =
				lwc_string_ref(c->data.counters.sep);
			if (c->data.counters.text != NULL)
				lwc_string_ref(c->data.counters.text);
			break;
		default:
			break;
		}
	}

	style->content = content;

	/* Free existing array */
	if (oldcontent != NULL) {
		for (c = oldcontent;
				c->type != CSS_COMPUTED_CONTENT_NONE; c++) {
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

		if (oldcontent != content)
			free(oldcontent);
	}

	return CSS_OK;
}
#undef CONTENT_INDEX
#undef CONTENT_SHIFT
#undef CONTENT_MASK

#define CONTENT_LANGUAGE_INDEX 18
#define CONTENT_LANGUAGE_SHIFT 2
#define CONTENT_LANGUAGE_MASK 0x4

static inline css_error set_content_language(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CONTENT_LANGUAGE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CONTENT_LANGUAGE_MASK) | (((uint32_t)type & 0x1) <<
			CONTENT_LANGUAGE_SHIFT);

	lwc_string *old_string = style->i.content_language;

	if (string != NULL) {
		style->i.content_language = lwc_string_ref(string);
	} else {
		style->i.content_language = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CONTENT_LANGUAGE_INDEX
#undef CONTENT_LANGUAGE_SHIFT
#undef CONTENT_LANGUAGE_MASK

#define CONTENT_VISIBILITY_INDEX 18
#define CONTENT_VISIBILITY_SHIFT 3
#define CONTENT_VISIBILITY_MASK 0x8

static inline css_error set_content_visibility(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[CONTENT_VISIBILITY_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~CONTENT_VISIBILITY_MASK) | (((uint32_t)type & 0x1) <<
			CONTENT_VISIBILITY_SHIFT);

	lwc_string *old_string = style->i.content_visibility;

	if (string != NULL) {
		style->i.content_visibility = lwc_string_ref(string);
	} else {
		style->i.content_visibility = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef CONTENT_VISIBILITY_INDEX
#undef CONTENT_VISIBILITY_SHIFT
#undef CONTENT_VISIBILITY_MASK

#define COUNTER_INCREMENT_INDEX 18
#define COUNTER_INCREMENT_SHIFT 4
#define COUNTER_INCREMENT_MASK 0x10

static inline css_error set_counter_increment(css_computed_style *style,
		uint8_t type, css_computed_counter *counter_arr)
{
	uint32_t *bits = &style->i.bits[COUNTER_INCREMENT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~COUNTER_INCREMENT_MASK) | (((uint32_t)type & 0x1) <<
			COUNTER_INCREMENT_SHIFT);

	css_computed_counter *old_counter_arr = style->counter_increment;
	css_computed_counter *c;

	for (c = counter_arr; c != NULL && c->name != NULL; c++)
		c->name = lwc_string_ref(c->name);

	style->counter_increment = counter_arr;

	/* Free existing array */
	if (old_counter_arr != NULL) {
		for (c = old_counter_arr; c->name != NULL; c++)
			lwc_string_unref(c->name);

		if (old_counter_arr != counter_arr)
			free(old_counter_arr);
	}

	return CSS_OK;
}
#undef COUNTER_INCREMENT_INDEX
#undef COUNTER_INCREMENT_SHIFT
#undef COUNTER_INCREMENT_MASK

#define COUNTER_RESET_INDEX 18
#define COUNTER_RESET_SHIFT 5
#define COUNTER_RESET_MASK 0x20

static inline css_error set_counter_reset(css_computed_style *style, uint8_t
		type, css_computed_counter *counter_arr)
{
	uint32_t *bits = &style->i.bits[COUNTER_RESET_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~COUNTER_RESET_MASK) | (((uint32_t)type & 0x1) <<
			COUNTER_RESET_SHIFT);

	css_computed_counter *old_counter_arr = style->counter_reset;
	css_computed_counter *c;

	for (c = counter_arr; c != NULL && c->name != NULL; c++)
		c->name = lwc_string_ref(c->name);

	style->counter_reset = counter_arr;

	/* Free existing array */
	if (old_counter_arr != NULL) {
		for (c = old_counter_arr; c->name != NULL; c++)
			lwc_string_unref(c->name);

		if (old_counter_arr != counter_arr)
			free(old_counter_arr);
	}

	return CSS_OK;
}
#undef COUNTER_RESET_INDEX
#undef COUNTER_RESET_SHIFT
#undef COUNTER_RESET_MASK

#define COUNTER_SET_INDEX 18
#define COUNTER_SET_SHIFT 6
#define COUNTER_SET_MASK 0x40

static inline css_error set_counter_set(css_computed_style *style, uint8_t
		type, css_computed_counter *counter_arr)
{
	uint32_t *bits = &style->i.bits[COUNTER_SET_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~COUNTER_SET_MASK) | (((uint32_t)type & 0x1) <<
			COUNTER_SET_SHIFT);

	css_computed_counter *old_counter_arr = style->counter_set;
	css_computed_counter *c;

	for (c = counter_arr; c != NULL && c->name != NULL; c++)
		c->name = lwc_string_ref(c->name);

	style->counter_set = counter_arr;

	/* Free existing array */
	if (old_counter_arr != NULL) {
		for (c = old_counter_arr; c->name != NULL; c++)
			lwc_string_unref(c->name);

		if (old_counter_arr != counter_arr)
			free(old_counter_arr);
	}

	return CSS_OK;
}
#undef COUNTER_SET_INDEX
#undef COUNTER_SET_SHIFT
#undef COUNTER_SET_MASK

#define CURSOR_INDEX 9
#define CURSOR_SHIFT 8
#define CURSOR_MASK 0x3f00

static inline css_error set_cursor(css_computed_style *style, uint8_t type,
		lwc_string **string_arr)
{
	uint32_t *bits = &style->i.bits[CURSOR_INDEX];

	/* 6bits: tttttt : type */
	*bits = (*bits & ~CURSOR_MASK) | (((uint32_t)type & 0x3f) <<
			CURSOR_SHIFT);

	lwc_string **old_string_arr = style->cursor;
	lwc_string **s;

	for (s = string_arr; s != NULL && *s != NULL; s++)
		*s = lwc_string_ref(*s);

	style->cursor = string_arr;

	/* Free existing array */
	if (old_string_arr != NULL) {
		for (s = old_string_arr; *s != NULL; s++)
			lwc_string_unref(*s);

		if (old_string_arr != string_arr)
			free(old_string_arr);
	}

	return CSS_OK;
}
#undef CURSOR_INDEX
#undef CURSOR_SHIFT
#undef CURSOR_MASK

#define DIRECTION_INDEX 11
#define DIRECTION_SHIFT 8
#define DIRECTION_MASK 0x300

static inline css_error set_direction(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[DIRECTION_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~DIRECTION_MASK) | (((uint32_t)type & 0x3) <<
			DIRECTION_SHIFT);

	return CSS_OK;
}
#undef DIRECTION_INDEX
#undef DIRECTION_SHIFT
#undef DIRECTION_MASK

#define DISPLAY_INDEX 13
#define DISPLAY_SHIFT 5
#define DISPLAY_MASK 0x3e0

static inline css_error set_display(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[DISPLAY_INDEX];

	/* 5bits: ttttt : type */
	*bits = (*bits & ~DISPLAY_MASK) | (((uint32_t)type & 0x1f) <<
			DISPLAY_SHIFT);

	return CSS_OK;
}
#undef DISPLAY_INDEX
#undef DISPLAY_SHIFT
#undef DISPLAY_MASK

#define EMPTY_CELLS_INDEX 11
#define EMPTY_CELLS_SHIFT 10
#define EMPTY_CELLS_MASK 0xc00

static inline css_error set_empty_cells(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[EMPTY_CELLS_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~EMPTY_CELLS_MASK) | (((uint32_t)type & 0x3) <<
			EMPTY_CELLS_SHIFT);

	return CSS_OK;
}
#undef EMPTY_CELLS_INDEX
#undef EMPTY_CELLS_SHIFT
#undef EMPTY_CELLS_MASK

#define FIELD_SIZING_INDEX 18
#define FIELD_SIZING_SHIFT 7
#define FIELD_SIZING_MASK 0x80

static inline css_error set_field_sizing(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FIELD_SIZING_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FIELD_SIZING_MASK) | (((uint32_t)type & 0x1) <<
			FIELD_SIZING_SHIFT);

	lwc_string *old_string = style->i.field_sizing;

	if (string != NULL) {
		style->i.field_sizing = lwc_string_ref(string);
	} else {
		style->i.field_sizing = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FIELD_SIZING_INDEX
#undef FIELD_SIZING_SHIFT
#undef FIELD_SIZING_MASK

#define FILL_OPACITY_INDEX 18
#define FILL_OPACITY_SHIFT 8
#define FILL_OPACITY_MASK 0x100

static inline css_error set_fill_opacity(css_computed_style *style, uint8_t
		type, css_fixed fixed)
{
	uint32_t *bits = &style->i.bits[FILL_OPACITY_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FILL_OPACITY_MASK) | (((uint32_t)type & 0x1) <<
			FILL_OPACITY_SHIFT);

	style->i.fill_opacity = fixed;

	return CSS_OK;
}
#undef FILL_OPACITY_INDEX
#undef FILL_OPACITY_SHIFT
#undef FILL_OPACITY_MASK

#define FILTER_INDEX 18
#define FILTER_SHIFT 9
#define FILTER_MASK 0x200

static inline css_error set_filter(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FILTER_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FILTER_MASK) | (((uint32_t)type & 0x1) <<
			FILTER_SHIFT);

	lwc_string *old_string = style->i.filter;

	if (string != NULL) {
		style->i.filter = lwc_string_ref(string);
	} else {
		style->i.filter = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FILTER_INDEX
#undef FILTER_SHIFT
#undef FILTER_MASK

#define FLEX_BASIS_INDEX 1
#define FLEX_BASIS_SHIFT 8
#define FLEX_BASIS_MASK 0xff00

static inline css_error set_flex_basis(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[FLEX_BASIS_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~FLEX_BASIS_MASK) | ((((uint32_t)type & 0x7) | (unit
			<< 3)) << FLEX_BASIS_SHIFT);

	style->i.flex_basis = length;

	return CSS_OK;
}
#undef FLEX_BASIS_INDEX
#undef FLEX_BASIS_SHIFT
#undef FLEX_BASIS_MASK

#define FLEX_DIRECTION_INDEX 10
#define FLEX_DIRECTION_SHIFT 8
#define FLEX_DIRECTION_MASK 0x700

static inline css_error set_flex_direction(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[FLEX_DIRECTION_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~FLEX_DIRECTION_MASK) | (((uint32_t)type & 0x7) <<
			FLEX_DIRECTION_SHIFT);

	return CSS_OK;
}
#undef FLEX_DIRECTION_INDEX
#undef FLEX_DIRECTION_SHIFT
#undef FLEX_DIRECTION_MASK

#define FLEX_GROW_INDEX 18
#define FLEX_GROW_SHIFT 10
#define FLEX_GROW_MASK 0x400

static inline css_error set_flex_grow(css_computed_style *style, uint8_t type,
		css_fixed fixed)
{
	uint32_t *bits = &style->i.bits[FLEX_GROW_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FLEX_GROW_MASK) | (((uint32_t)type & 0x1) <<
			FLEX_GROW_SHIFT);

	style->i.flex_grow = fixed;

	return CSS_OK;
}
#undef FLEX_GROW_INDEX
#undef FLEX_GROW_SHIFT
#undef FLEX_GROW_MASK

#define FLEX_SHRINK_INDEX 18
#define FLEX_SHRINK_SHIFT 11
#define FLEX_SHRINK_MASK 0x800

static inline css_error set_flex_shrink(css_computed_style *style, uint8_t
		type, css_fixed fixed)
{
	uint32_t *bits = &style->i.bits[FLEX_SHRINK_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FLEX_SHRINK_MASK) | (((uint32_t)type & 0x1) <<
			FLEX_SHRINK_SHIFT);

	style->i.flex_shrink = fixed;

	return CSS_OK;
}
#undef FLEX_SHRINK_INDEX
#undef FLEX_SHRINK_SHIFT
#undef FLEX_SHRINK_MASK

#define FLEX_WRAP_INDEX 11
#define FLEX_WRAP_SHIFT 12
#define FLEX_WRAP_MASK 0x3000

static inline css_error set_flex_wrap(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[FLEX_WRAP_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~FLEX_WRAP_MASK) | (((uint32_t)type & 0x3) <<
			FLEX_WRAP_SHIFT);

	return CSS_OK;
}
#undef FLEX_WRAP_INDEX
#undef FLEX_WRAP_SHIFT
#undef FLEX_WRAP_MASK

#define FLOAT_INDEX 11
#define FLOAT_SHIFT 14
#define FLOAT_MASK 0xc000

static inline css_error set_float(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[FLOAT_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~FLOAT_MASK) | (((uint32_t)type & 0x3) << FLOAT_SHIFT);

	return CSS_OK;
}
#undef FLOAT_INDEX
#undef FLOAT_SHIFT
#undef FLOAT_MASK

#define FONT_FAMILY_INDEX 10
#define FONT_FAMILY_SHIFT 11
#define FONT_FAMILY_MASK 0x3800

static inline css_error set_font_family(css_computed_style *style, uint8_t
		type, lwc_string **string_arr)
{
	uint32_t *bits = &style->i.bits[FONT_FAMILY_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~FONT_FAMILY_MASK) | (((uint32_t)type & 0x7) <<
			FONT_FAMILY_SHIFT);

	lwc_string **old_string_arr = style->font_family;
	lwc_string **s;

	for (s = string_arr; s != NULL && *s != NULL; s++)
		*s = lwc_string_ref(*s);

	style->font_family = string_arr;

	/* Free existing array */
	if (old_string_arr != NULL) {
		for (s = old_string_arr; *s != NULL; s++)
			lwc_string_unref(*s);

		if (old_string_arr != string_arr)
			free(old_string_arr);
	}

	return CSS_OK;
}
#undef FONT_FAMILY_INDEX
#undef FONT_FAMILY_SHIFT
#undef FONT_FAMILY_MASK

#define FONT_FEATURE_SETTINGS_INDEX 18
#define FONT_FEATURE_SETTINGS_SHIFT 12
#define FONT_FEATURE_SETTINGS_MASK 0x1000

static inline css_error set_font_feature_settings(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_FEATURE_SETTINGS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_FEATURE_SETTINGS_MASK) | (((uint32_t)type & 0x1)
			<< FONT_FEATURE_SETTINGS_SHIFT);

	lwc_string *old_string = style->i.font_feature_settings;

	if (string != NULL) {
		style->i.font_feature_settings = lwc_string_ref(string);
	} else {
		style->i.font_feature_settings = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_FEATURE_SETTINGS_INDEX
#undef FONT_FEATURE_SETTINGS_SHIFT
#undef FONT_FEATURE_SETTINGS_MASK

#define FONT_KERNING_INDEX 18
#define FONT_KERNING_SHIFT 13
#define FONT_KERNING_MASK 0x2000

static inline css_error set_font_kerning(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_KERNING_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_KERNING_MASK) | (((uint32_t)type & 0x1) <<
			FONT_KERNING_SHIFT);

	lwc_string *old_string = style->i.font_kerning;

	if (string != NULL) {
		style->i.font_kerning = lwc_string_ref(string);
	} else {
		style->i.font_kerning = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_KERNING_INDEX
#undef FONT_KERNING_SHIFT
#undef FONT_KERNING_MASK

#define FONT_LANGUAGE_OVERRIDE_INDEX 18
#define FONT_LANGUAGE_OVERRIDE_SHIFT 14
#define FONT_LANGUAGE_OVERRIDE_MASK 0x4000

static inline css_error set_font_language_override(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_LANGUAGE_OVERRIDE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_LANGUAGE_OVERRIDE_MASK) | (((uint32_t)type &
			0x1) << FONT_LANGUAGE_OVERRIDE_SHIFT);

	lwc_string *old_string = style->i.font_language_override;

	if (string != NULL) {
		style->i.font_language_override = lwc_string_ref(string);
	} else {
		style->i.font_language_override = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_LANGUAGE_OVERRIDE_INDEX
#undef FONT_LANGUAGE_OVERRIDE_SHIFT
#undef FONT_LANGUAGE_OVERRIDE_MASK

#define FONT_OPTICAL_SIZING_INDEX 18
#define FONT_OPTICAL_SIZING_SHIFT 15
#define FONT_OPTICAL_SIZING_MASK 0x8000

static inline css_error set_font_optical_sizing(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_OPTICAL_SIZING_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_OPTICAL_SIZING_MASK) | (((uint32_t)type & 0x1)
			<< FONT_OPTICAL_SIZING_SHIFT);

	lwc_string *old_string = style->i.font_optical_sizing;

	if (string != NULL) {
		style->i.font_optical_sizing = lwc_string_ref(string);
	} else {
		style->i.font_optical_sizing = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_OPTICAL_SIZING_INDEX
#undef FONT_OPTICAL_SIZING_SHIFT
#undef FONT_OPTICAL_SIZING_MASK

#define FONT_PALETTE_INDEX 18
#define FONT_PALETTE_SHIFT 16
#define FONT_PALETTE_MASK 0x10000

static inline css_error set_font_palette(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_PALETTE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_PALETTE_MASK) | (((uint32_t)type & 0x1) <<
			FONT_PALETTE_SHIFT);

	lwc_string *old_string = style->i.font_palette;

	if (string != NULL) {
		style->i.font_palette = lwc_string_ref(string);
	} else {
		style->i.font_palette = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_PALETTE_INDEX
#undef FONT_PALETTE_SHIFT
#undef FONT_PALETTE_MASK

#define FONT_SIZE_INDEX 3
#define FONT_SIZE_SHIFT 23
#define FONT_SIZE_MASK 0xff800000

static inline css_error set_font_size(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[FONT_SIZE_INDEX];

	/* 9bits: uuuuutttt : unit | type */
	*bits = (*bits & ~FONT_SIZE_MASK) | ((((uint32_t)type & 0xf) | (unit <<
			4)) << FONT_SIZE_SHIFT);

	style->i.font_size = length;

	return CSS_OK;
}
#undef FONT_SIZE_INDEX
#undef FONT_SIZE_SHIFT
#undef FONT_SIZE_MASK

#define FONT_SIZE_ADJUST_INDEX 18
#define FONT_SIZE_ADJUST_SHIFT 17
#define FONT_SIZE_ADJUST_MASK 0x20000

static inline css_error set_font_size_adjust(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_SIZE_ADJUST_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_SIZE_ADJUST_MASK) | (((uint32_t)type & 0x1) <<
			FONT_SIZE_ADJUST_SHIFT);

	lwc_string *old_string = style->i.font_size_adjust;

	if (string != NULL) {
		style->i.font_size_adjust = lwc_string_ref(string);
	} else {
		style->i.font_size_adjust = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_SIZE_ADJUST_INDEX
#undef FONT_SIZE_ADJUST_SHIFT
#undef FONT_SIZE_ADJUST_MASK

#define FONT_STRETCH_INDEX 18
#define FONT_STRETCH_SHIFT 18
#define FONT_STRETCH_MASK 0x40000

static inline css_error set_font_stretch(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_STRETCH_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_STRETCH_MASK) | (((uint32_t)type & 0x1) <<
			FONT_STRETCH_SHIFT);

	lwc_string *old_string = style->i.font_stretch;

	if (string != NULL) {
		style->i.font_stretch = lwc_string_ref(string);
	} else {
		style->i.font_stretch = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_STRETCH_INDEX
#undef FONT_STRETCH_SHIFT
#undef FONT_STRETCH_MASK

#define FONT_STYLE_INDEX 11
#define FONT_STYLE_SHIFT 16
#define FONT_STYLE_MASK 0x30000

static inline css_error set_font_style(css_computed_style *style, uint8_t type,
		css_fixed fixed)
{
	uint32_t *bits = &style->i.bits[FONT_STYLE_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~FONT_STYLE_MASK) | (((uint32_t)type & 0x3) <<
			FONT_STYLE_SHIFT);

	style->i.font_style = fixed;

	return CSS_OK;
}
#undef FONT_STYLE_INDEX
#undef FONT_STYLE_SHIFT
#undef FONT_STYLE_MASK

#define FONT_SYNTHESIS_POSITION_INDEX 18
#define FONT_SYNTHESIS_POSITION_SHIFT 19
#define FONT_SYNTHESIS_POSITION_MASK 0x80000

static inline css_error set_font_synthesis_position(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_SYNTHESIS_POSITION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_SYNTHESIS_POSITION_MASK) | (((uint32_t)type &
			0x1) << FONT_SYNTHESIS_POSITION_SHIFT);

	lwc_string *old_string = style->i.font_synthesis_position;

	if (string != NULL) {
		style->i.font_synthesis_position = lwc_string_ref(string);
	} else {
		style->i.font_synthesis_position = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_SYNTHESIS_POSITION_INDEX
#undef FONT_SYNTHESIS_POSITION_SHIFT
#undef FONT_SYNTHESIS_POSITION_MASK

#define FONT_SYNTHESIS_SMALL_CAPS_INDEX 18
#define FONT_SYNTHESIS_SMALL_CAPS_SHIFT 20
#define FONT_SYNTHESIS_SMALL_CAPS_MASK 0x100000

static inline css_error set_font_synthesis_small_caps(css_computed_style
		*style, uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_SYNTHESIS_SMALL_CAPS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_SYNTHESIS_SMALL_CAPS_MASK) | (((uint32_t)type &
			0x1) << FONT_SYNTHESIS_SMALL_CAPS_SHIFT);

	lwc_string *old_string = style->i.font_synthesis_small_caps;

	if (string != NULL) {
		style->i.font_synthesis_small_caps = lwc_string_ref(string);
	} else {
		style->i.font_synthesis_small_caps = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_SYNTHESIS_SMALL_CAPS_INDEX
#undef FONT_SYNTHESIS_SMALL_CAPS_SHIFT
#undef FONT_SYNTHESIS_SMALL_CAPS_MASK

#define FONT_SYNTHESIS_STYLE_INDEX 18
#define FONT_SYNTHESIS_STYLE_SHIFT 21
#define FONT_SYNTHESIS_STYLE_MASK 0x200000

static inline css_error set_font_synthesis_style(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_SYNTHESIS_STYLE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_SYNTHESIS_STYLE_MASK) | (((uint32_t)type & 0x1)
			<< FONT_SYNTHESIS_STYLE_SHIFT);

	lwc_string *old_string = style->i.font_synthesis_style;

	if (string != NULL) {
		style->i.font_synthesis_style = lwc_string_ref(string);
	} else {
		style->i.font_synthesis_style = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_SYNTHESIS_STYLE_INDEX
#undef FONT_SYNTHESIS_STYLE_SHIFT
#undef FONT_SYNTHESIS_STYLE_MASK

#define FONT_SYNTHESIS_WEIGHT_INDEX 18
#define FONT_SYNTHESIS_WEIGHT_SHIFT 22
#define FONT_SYNTHESIS_WEIGHT_MASK 0x400000

static inline css_error set_font_synthesis_weight(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_SYNTHESIS_WEIGHT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_SYNTHESIS_WEIGHT_MASK) | (((uint32_t)type & 0x1)
			<< FONT_SYNTHESIS_WEIGHT_SHIFT);

	lwc_string *old_string = style->i.font_synthesis_weight;

	if (string != NULL) {
		style->i.font_synthesis_weight = lwc_string_ref(string);
	} else {
		style->i.font_synthesis_weight = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_SYNTHESIS_WEIGHT_INDEX
#undef FONT_SYNTHESIS_WEIGHT_SHIFT
#undef FONT_SYNTHESIS_WEIGHT_MASK

#define FONT_VARIANT_INDEX 11
#define FONT_VARIANT_SHIFT 18
#define FONT_VARIANT_MASK 0xc0000

static inline css_error set_font_variant(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[FONT_VARIANT_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~FONT_VARIANT_MASK) | (((uint32_t)type & 0x3) <<
			FONT_VARIANT_SHIFT);

	return CSS_OK;
}
#undef FONT_VARIANT_INDEX
#undef FONT_VARIANT_SHIFT
#undef FONT_VARIANT_MASK

#define FONT_VARIANT_ALTERNATES_INDEX 18
#define FONT_VARIANT_ALTERNATES_SHIFT 23
#define FONT_VARIANT_ALTERNATES_MASK 0x800000

static inline css_error set_font_variant_alternates(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_VARIANT_ALTERNATES_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_VARIANT_ALTERNATES_MASK) | (((uint32_t)type &
			0x1) << FONT_VARIANT_ALTERNATES_SHIFT);

	lwc_string *old_string = style->i.font_variant_alternates;

	if (string != NULL) {
		style->i.font_variant_alternates = lwc_string_ref(string);
	} else {
		style->i.font_variant_alternates = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_VARIANT_ALTERNATES_INDEX
#undef FONT_VARIANT_ALTERNATES_SHIFT
#undef FONT_VARIANT_ALTERNATES_MASK

#define FONT_VARIANT_CAPS_INDEX 18
#define FONT_VARIANT_CAPS_SHIFT 24
#define FONT_VARIANT_CAPS_MASK 0x1000000

static inline css_error set_font_variant_caps(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_VARIANT_CAPS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_VARIANT_CAPS_MASK) | (((uint32_t)type & 0x1) <<
			FONT_VARIANT_CAPS_SHIFT);

	lwc_string *old_string = style->i.font_variant_caps;

	if (string != NULL) {
		style->i.font_variant_caps = lwc_string_ref(string);
	} else {
		style->i.font_variant_caps = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_VARIANT_CAPS_INDEX
#undef FONT_VARIANT_CAPS_SHIFT
#undef FONT_VARIANT_CAPS_MASK

#define FONT_VARIANT_EAST_ASIAN_INDEX 18
#define FONT_VARIANT_EAST_ASIAN_SHIFT 25
#define FONT_VARIANT_EAST_ASIAN_MASK 0x2000000

static inline css_error set_font_variant_east_asian(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_VARIANT_EAST_ASIAN_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_VARIANT_EAST_ASIAN_MASK) | (((uint32_t)type &
			0x1) << FONT_VARIANT_EAST_ASIAN_SHIFT);

	lwc_string *old_string = style->i.font_variant_east_asian;

	if (string != NULL) {
		style->i.font_variant_east_asian = lwc_string_ref(string);
	} else {
		style->i.font_variant_east_asian = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_VARIANT_EAST_ASIAN_INDEX
#undef FONT_VARIANT_EAST_ASIAN_SHIFT
#undef FONT_VARIANT_EAST_ASIAN_MASK

#define FONT_VARIANT_EMOJI_INDEX 18
#define FONT_VARIANT_EMOJI_SHIFT 26
#define FONT_VARIANT_EMOJI_MASK 0x4000000

static inline css_error set_font_variant_emoji(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_VARIANT_EMOJI_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_VARIANT_EMOJI_MASK) | (((uint32_t)type & 0x1) <<
			FONT_VARIANT_EMOJI_SHIFT);

	lwc_string *old_string = style->i.font_variant_emoji;

	if (string != NULL) {
		style->i.font_variant_emoji = lwc_string_ref(string);
	} else {
		style->i.font_variant_emoji = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_VARIANT_EMOJI_INDEX
#undef FONT_VARIANT_EMOJI_SHIFT
#undef FONT_VARIANT_EMOJI_MASK

#define FONT_VARIANT_LIGATURES_INDEX 18
#define FONT_VARIANT_LIGATURES_SHIFT 27
#define FONT_VARIANT_LIGATURES_MASK 0x8000000

static inline css_error set_font_variant_ligatures(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_VARIANT_LIGATURES_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_VARIANT_LIGATURES_MASK) | (((uint32_t)type &
			0x1) << FONT_VARIANT_LIGATURES_SHIFT);

	lwc_string *old_string = style->i.font_variant_ligatures;

	if (string != NULL) {
		style->i.font_variant_ligatures = lwc_string_ref(string);
	} else {
		style->i.font_variant_ligatures = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_VARIANT_LIGATURES_INDEX
#undef FONT_VARIANT_LIGATURES_SHIFT
#undef FONT_VARIANT_LIGATURES_MASK

#define FONT_VARIANT_NUMERIC_INDEX 18
#define FONT_VARIANT_NUMERIC_SHIFT 28
#define FONT_VARIANT_NUMERIC_MASK 0x10000000

static inline css_error set_font_variant_numeric(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_VARIANT_NUMERIC_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_VARIANT_NUMERIC_MASK) | (((uint32_t)type & 0x1)
			<< FONT_VARIANT_NUMERIC_SHIFT);

	lwc_string *old_string = style->i.font_variant_numeric;

	if (string != NULL) {
		style->i.font_variant_numeric = lwc_string_ref(string);
	} else {
		style->i.font_variant_numeric = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_VARIANT_NUMERIC_INDEX
#undef FONT_VARIANT_NUMERIC_SHIFT
#undef FONT_VARIANT_NUMERIC_MASK

#define FONT_VARIANT_POSITION_INDEX 18
#define FONT_VARIANT_POSITION_SHIFT 29
#define FONT_VARIANT_POSITION_MASK 0x20000000

static inline css_error set_font_variant_position(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_VARIANT_POSITION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_VARIANT_POSITION_MASK) | (((uint32_t)type & 0x1)
			<< FONT_VARIANT_POSITION_SHIFT);

	lwc_string *old_string = style->i.font_variant_position;

	if (string != NULL) {
		style->i.font_variant_position = lwc_string_ref(string);
	} else {
		style->i.font_variant_position = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_VARIANT_POSITION_INDEX
#undef FONT_VARIANT_POSITION_SHIFT
#undef FONT_VARIANT_POSITION_MASK

#define FONT_VARIATION_SETTINGS_INDEX 18
#define FONT_VARIATION_SETTINGS_SHIFT 30
#define FONT_VARIATION_SETTINGS_MASK 0x40000000

static inline css_error set_font_variation_settings(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[FONT_VARIATION_SETTINGS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~FONT_VARIATION_SETTINGS_MASK) | (((uint32_t)type &
			0x1) << FONT_VARIATION_SETTINGS_SHIFT);

	lwc_string *old_string = style->i.font_variation_settings;

	if (string != NULL) {
		style->i.font_variation_settings = lwc_string_ref(string);
	} else {
		style->i.font_variation_settings = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef FONT_VARIATION_SETTINGS_INDEX
#undef FONT_VARIATION_SETTINGS_SHIFT
#undef FONT_VARIATION_SETTINGS_MASK

#define FONT_WEIGHT_INDEX 11
#define FONT_WEIGHT_SHIFT 20
#define FONT_WEIGHT_MASK 0x300000

static inline css_error set_font_weight(css_computed_style *style, uint8_t
		type, css_fixed fixed)
{
	uint32_t *bits = &style->i.bits[FONT_WEIGHT_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~FONT_WEIGHT_MASK) | (((uint32_t)type & 0x3) <<
			FONT_WEIGHT_SHIFT);

	style->i.font_weight = fixed;

	return CSS_OK;
}
#undef FONT_WEIGHT_INDEX
#undef FONT_WEIGHT_SHIFT
#undef FONT_WEIGHT_MASK

#define GRID_AUTO_COLUMNS_INDEX 18
#define GRID_AUTO_COLUMNS_SHIFT 31
#define GRID_AUTO_COLUMNS_MASK 0x80000000

static inline css_error set_grid_auto_columns(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_AUTO_COLUMNS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_AUTO_COLUMNS_MASK) | (((uint32_t)type & 0x1) <<
			GRID_AUTO_COLUMNS_SHIFT);

	lwc_string *old_string = style->i.grid_auto_columns;

	if (string != NULL) {
		style->i.grid_auto_columns = lwc_string_ref(string);
	} else {
		style->i.grid_auto_columns = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_AUTO_COLUMNS_INDEX
#undef GRID_AUTO_COLUMNS_SHIFT
#undef GRID_AUTO_COLUMNS_MASK

#define GRID_AUTO_FLOW_INDEX 17
#define GRID_AUTO_FLOW_SHIFT 0
#define GRID_AUTO_FLOW_MASK 0x1

static inline css_error set_grid_auto_flow(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_AUTO_FLOW_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_AUTO_FLOW_MASK) | (((uint32_t)type & 0x1) <<
			GRID_AUTO_FLOW_SHIFT);

	lwc_string *old_string = style->i.grid_auto_flow;

	if (string != NULL) {
		style->i.grid_auto_flow = lwc_string_ref(string);
	} else {
		style->i.grid_auto_flow = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_AUTO_FLOW_INDEX
#undef GRID_AUTO_FLOW_SHIFT
#undef GRID_AUTO_FLOW_MASK

#define GRID_AUTO_ROWS_INDEX 17
#define GRID_AUTO_ROWS_SHIFT 1
#define GRID_AUTO_ROWS_MASK 0x2

static inline css_error set_grid_auto_rows(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_AUTO_ROWS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_AUTO_ROWS_MASK) | (((uint32_t)type & 0x1) <<
			GRID_AUTO_ROWS_SHIFT);

	lwc_string *old_string = style->i.grid_auto_rows;

	if (string != NULL) {
		style->i.grid_auto_rows = lwc_string_ref(string);
	} else {
		style->i.grid_auto_rows = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_AUTO_ROWS_INDEX
#undef GRID_AUTO_ROWS_SHIFT
#undef GRID_AUTO_ROWS_MASK

#define GRID_COLUMN_END_INDEX 17
#define GRID_COLUMN_END_SHIFT 2
#define GRID_COLUMN_END_MASK 0x4

static inline css_error set_grid_column_end(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_COLUMN_END_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_COLUMN_END_MASK) | (((uint32_t)type & 0x1) <<
			GRID_COLUMN_END_SHIFT);

	lwc_string *old_string = style->i.grid_column_end;

	if (string != NULL) {
		style->i.grid_column_end = lwc_string_ref(string);
	} else {
		style->i.grid_column_end = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_COLUMN_END_INDEX
#undef GRID_COLUMN_END_SHIFT
#undef GRID_COLUMN_END_MASK

#define GRID_COLUMN_START_INDEX 17
#define GRID_COLUMN_START_SHIFT 3
#define GRID_COLUMN_START_MASK 0x8

static inline css_error set_grid_column_start(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_COLUMN_START_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_COLUMN_START_MASK) | (((uint32_t)type & 0x1) <<
			GRID_COLUMN_START_SHIFT);

	lwc_string *old_string = style->i.grid_column_start;

	if (string != NULL) {
		style->i.grid_column_start = lwc_string_ref(string);
	} else {
		style->i.grid_column_start = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_COLUMN_START_INDEX
#undef GRID_COLUMN_START_SHIFT
#undef GRID_COLUMN_START_MASK

#define GRID_ROW_END_INDEX 17
#define GRID_ROW_END_SHIFT 4
#define GRID_ROW_END_MASK 0x10

static inline css_error set_grid_row_end(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_ROW_END_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_ROW_END_MASK) | (((uint32_t)type & 0x1) <<
			GRID_ROW_END_SHIFT);

	lwc_string *old_string = style->i.grid_row_end;

	if (string != NULL) {
		style->i.grid_row_end = lwc_string_ref(string);
	} else {
		style->i.grid_row_end = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_ROW_END_INDEX
#undef GRID_ROW_END_SHIFT
#undef GRID_ROW_END_MASK

#define GRID_ROW_START_INDEX 17
#define GRID_ROW_START_SHIFT 5
#define GRID_ROW_START_MASK 0x20

static inline css_error set_grid_row_start(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_ROW_START_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_ROW_START_MASK) | (((uint32_t)type & 0x1) <<
			GRID_ROW_START_SHIFT);

	lwc_string *old_string = style->i.grid_row_start;

	if (string != NULL) {
		style->i.grid_row_start = lwc_string_ref(string);
	} else {
		style->i.grid_row_start = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_ROW_START_INDEX
#undef GRID_ROW_START_SHIFT
#undef GRID_ROW_START_MASK

#define GRID_TEMPLATE_AREAS_INDEX 17
#define GRID_TEMPLATE_AREAS_SHIFT 6
#define GRID_TEMPLATE_AREAS_MASK 0x40

static inline css_error set_grid_template_areas(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_TEMPLATE_AREAS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_TEMPLATE_AREAS_MASK) | (((uint32_t)type & 0x1)
			<< GRID_TEMPLATE_AREAS_SHIFT);

	lwc_string *old_string = style->i.grid_template_areas;

	if (string != NULL) {
		style->i.grid_template_areas = lwc_string_ref(string);
	} else {
		style->i.grid_template_areas = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_TEMPLATE_AREAS_INDEX
#undef GRID_TEMPLATE_AREAS_SHIFT
#undef GRID_TEMPLATE_AREAS_MASK

#define GRID_TEMPLATE_COLUMNS_INDEX 17
#define GRID_TEMPLATE_COLUMNS_SHIFT 7
#define GRID_TEMPLATE_COLUMNS_MASK 0x80

static inline css_error set_grid_template_columns(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_TEMPLATE_COLUMNS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_TEMPLATE_COLUMNS_MASK) | (((uint32_t)type & 0x1)
			<< GRID_TEMPLATE_COLUMNS_SHIFT);

	lwc_string *old_string = style->i.grid_template_columns;

	if (string != NULL) {
		style->i.grid_template_columns = lwc_string_ref(string);
	} else {
		style->i.grid_template_columns = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_TEMPLATE_COLUMNS_INDEX
#undef GRID_TEMPLATE_COLUMNS_SHIFT
#undef GRID_TEMPLATE_COLUMNS_MASK

#define GRID_TEMPLATE_ROWS_INDEX 17
#define GRID_TEMPLATE_ROWS_SHIFT 8
#define GRID_TEMPLATE_ROWS_MASK 0x100

static inline css_error set_grid_template_rows(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[GRID_TEMPLATE_ROWS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~GRID_TEMPLATE_ROWS_MASK) | (((uint32_t)type & 0x1) <<
			GRID_TEMPLATE_ROWS_SHIFT);

	lwc_string *old_string = style->i.grid_template_rows;

	if (string != NULL) {
		style->i.grid_template_rows = lwc_string_ref(string);
	} else {
		style->i.grid_template_rows = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef GRID_TEMPLATE_ROWS_INDEX
#undef GRID_TEMPLATE_ROWS_SHIFT
#undef GRID_TEMPLATE_ROWS_MASK

#define HEIGHT_INDEX 1
#define HEIGHT_SHIFT 16
#define HEIGHT_MASK 0xff0000

static inline css_error set_height(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[HEIGHT_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~HEIGHT_MASK) | ((((uint32_t)type & 0x7) | (unit <<
			3)) << HEIGHT_SHIFT);

	style->i.height = length;

	return CSS_OK;
}
#undef HEIGHT_INDEX
#undef HEIGHT_SHIFT
#undef HEIGHT_MASK

#define HYPHENATE_CHARACTER_INDEX 17
#define HYPHENATE_CHARACTER_SHIFT 9
#define HYPHENATE_CHARACTER_MASK 0x200

static inline css_error set_hyphenate_character(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[HYPHENATE_CHARACTER_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~HYPHENATE_CHARACTER_MASK) | (((uint32_t)type & 0x1)
			<< HYPHENATE_CHARACTER_SHIFT);

	lwc_string *old_string = style->i.hyphenate_character;

	if (string != NULL) {
		style->i.hyphenate_character = lwc_string_ref(string);
	} else {
		style->i.hyphenate_character = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef HYPHENATE_CHARACTER_INDEX
#undef HYPHENATE_CHARACTER_SHIFT
#undef HYPHENATE_CHARACTER_MASK

#define HYPHENS_INDEX 17
#define HYPHENS_SHIFT 10
#define HYPHENS_MASK 0x400

static inline css_error set_hyphens(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[HYPHENS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~HYPHENS_MASK) | (((uint32_t)type & 0x1) <<
			HYPHENS_SHIFT);

	lwc_string *old_string = style->i.hyphens;

	if (string != NULL) {
		style->i.hyphens = lwc_string_ref(string);
	} else {
		style->i.hyphens = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef HYPHENS_INDEX
#undef HYPHENS_SHIFT
#undef HYPHENS_MASK

#define IMAGE_ORIENTATION_INDEX 17
#define IMAGE_ORIENTATION_SHIFT 11
#define IMAGE_ORIENTATION_MASK 0x800

static inline css_error set_image_orientation(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[IMAGE_ORIENTATION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~IMAGE_ORIENTATION_MASK) | (((uint32_t)type & 0x1) <<
			IMAGE_ORIENTATION_SHIFT);

	lwc_string *old_string = style->i.image_orientation;

	if (string != NULL) {
		style->i.image_orientation = lwc_string_ref(string);
	} else {
		style->i.image_orientation = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef IMAGE_ORIENTATION_INDEX
#undef IMAGE_ORIENTATION_SHIFT
#undef IMAGE_ORIENTATION_MASK

#define ISOLATION_INDEX 17
#define ISOLATION_SHIFT 12
#define ISOLATION_MASK 0x1000

static inline css_error set_isolation(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[ISOLATION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~ISOLATION_MASK) | (((uint32_t)type & 0x1) <<
			ISOLATION_SHIFT);

	lwc_string *old_string = style->i.isolation;

	if (string != NULL) {
		style->i.isolation = lwc_string_ref(string);
	} else {
		style->i.isolation = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef ISOLATION_INDEX
#undef ISOLATION_SHIFT
#undef ISOLATION_MASK

#define JUSTIFY_CONTENT_INDEX 9
#define JUSTIFY_CONTENT_SHIFT 14
#define JUSTIFY_CONTENT_MASK 0xfc000

static inline css_error set_justify_content(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[JUSTIFY_CONTENT_INDEX];

	/* 6bits: tttttt : type */
	*bits = (*bits & ~JUSTIFY_CONTENT_MASK) | (((uint32_t)type & 0x3f) <<
			JUSTIFY_CONTENT_SHIFT);

	return CSS_OK;
}
#undef JUSTIFY_CONTENT_INDEX
#undef JUSTIFY_CONTENT_SHIFT
#undef JUSTIFY_CONTENT_MASK

#define JUSTIFY_ITEMS_INDEX 9
#define JUSTIFY_ITEMS_SHIFT 20
#define JUSTIFY_ITEMS_MASK 0x3f00000

static inline css_error set_justify_items(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[JUSTIFY_ITEMS_INDEX];

	/* 6bits: tttttt : type */
	*bits = (*bits & ~JUSTIFY_ITEMS_MASK) | (((uint32_t)type & 0x3f) <<
			JUSTIFY_ITEMS_SHIFT);

	return CSS_OK;
}
#undef JUSTIFY_ITEMS_INDEX
#undef JUSTIFY_ITEMS_SHIFT
#undef JUSTIFY_ITEMS_MASK

#define JUSTIFY_SELF_INDEX 9
#define JUSTIFY_SELF_SHIFT 26
#define JUSTIFY_SELF_MASK 0xfc000000

static inline css_error set_justify_self(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[JUSTIFY_SELF_INDEX];

	/* 6bits: tttttt : type */
	*bits = (*bits & ~JUSTIFY_SELF_MASK) | (((uint32_t)type & 0x3f) <<
			JUSTIFY_SELF_SHIFT);

	return CSS_OK;
}
#undef JUSTIFY_SELF_INDEX
#undef JUSTIFY_SELF_SHIFT
#undef JUSTIFY_SELF_MASK

#define LEFT_INDEX 6
#define LEFT_SHIFT 18
#define LEFT_MASK 0x1fc0000

static inline css_error set_left(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[LEFT_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~LEFT_MASK) | ((((uint32_t)type & 0x3) | (unit << 2))
			<< LEFT_SHIFT);

	style->i.left = length;

	return CSS_OK;
}
#undef LEFT_INDEX
#undef LEFT_SHIFT
#undef LEFT_MASK

#define LETTER_SPACING_INDEX 6
#define LETTER_SPACING_SHIFT 25
#define LETTER_SPACING_MASK 0xfe000000

static inline css_error set_letter_spacing(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[LETTER_SPACING_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~LETTER_SPACING_MASK) | ((((uint32_t)type & 0x3) | (
			unit << 2)) << LETTER_SPACING_SHIFT);

	style->i.letter_spacing = length;

	return CSS_OK;
}
#undef LETTER_SPACING_INDEX
#undef LETTER_SPACING_SHIFT
#undef LETTER_SPACING_MASK

#define LINE_BREAK_INDEX 17
#define LINE_BREAK_SHIFT 13
#define LINE_BREAK_MASK 0x2000

static inline css_error set_line_break(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[LINE_BREAK_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~LINE_BREAK_MASK) | (((uint32_t)type & 0x1) <<
			LINE_BREAK_SHIFT);

	lwc_string *old_string = style->i.line_break;

	if (string != NULL) {
		style->i.line_break = lwc_string_ref(string);
	} else {
		style->i.line_break = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef LINE_BREAK_INDEX
#undef LINE_BREAK_SHIFT
#undef LINE_BREAK_MASK

#define LINE_CLAMP_INDEX 17
#define LINE_CLAMP_SHIFT 14
#define LINE_CLAMP_MASK 0x4000

static inline css_error set_line_clamp(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[LINE_CLAMP_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~LINE_CLAMP_MASK) | (((uint32_t)type & 0x1) <<
			LINE_CLAMP_SHIFT);

	lwc_string *old_string = style->i.line_clamp;

	if (string != NULL) {
		style->i.line_clamp = lwc_string_ref(string);
	} else {
		style->i.line_clamp = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef LINE_CLAMP_INDEX
#undef LINE_CLAMP_SHIFT
#undef LINE_CLAMP_MASK

#define LINE_HEIGHT_INDEX 5
#define LINE_HEIGHT_SHIFT 4
#define LINE_HEIGHT_MASK 0x7f0

static inline css_error set_line_height(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[LINE_HEIGHT_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~LINE_HEIGHT_MASK) | ((((uint32_t)type & 0x3) | (unit
			<< 2)) << LINE_HEIGHT_SHIFT);

	style->i.line_height = length;

	return CSS_OK;
}
#undef LINE_HEIGHT_INDEX
#undef LINE_HEIGHT_SHIFT
#undef LINE_HEIGHT_MASK

#define LIST_STYLE_IMAGE_INDEX 17
#define LIST_STYLE_IMAGE_SHIFT 15
#define LIST_STYLE_IMAGE_MASK 0x8000

static inline css_error set_list_style_image(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[LIST_STYLE_IMAGE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~LIST_STYLE_IMAGE_MASK) | (((uint32_t)type & 0x1) <<
			LIST_STYLE_IMAGE_SHIFT);

	lwc_string *old_string = style->i.list_style_image;

	if (string != NULL) {
		style->i.list_style_image = lwc_string_ref(string);
	} else {
		style->i.list_style_image = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef LIST_STYLE_IMAGE_INDEX
#undef LIST_STYLE_IMAGE_SHIFT
#undef LIST_STYLE_IMAGE_MASK

#define LIST_STYLE_POSITION_INDEX 11
#define LIST_STYLE_POSITION_SHIFT 22
#define LIST_STYLE_POSITION_MASK 0xc00000

static inline css_error set_list_style_position(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[LIST_STYLE_POSITION_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~LIST_STYLE_POSITION_MASK) | (((uint32_t)type & 0x3)
			<< LIST_STYLE_POSITION_SHIFT);

	return CSS_OK;
}
#undef LIST_STYLE_POSITION_INDEX
#undef LIST_STYLE_POSITION_SHIFT
#undef LIST_STYLE_POSITION_MASK

#define LIST_STYLE_TYPE_INDEX 8
#define LIST_STYLE_TYPE_SHIFT 2
#define LIST_STYLE_TYPE_MASK 0xfc

static inline css_error set_list_style_type(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[LIST_STYLE_TYPE_INDEX];

	/* 6bits: tttttt : type */
	*bits = (*bits & ~LIST_STYLE_TYPE_MASK) | (((uint32_t)type & 0x3f) <<
			LIST_STYLE_TYPE_SHIFT);

	lwc_string *old_string = style->i.list_style_type;

	if (string != NULL) {
		style->i.list_style_type = lwc_string_ref(string);
	} else {
		style->i.list_style_type = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef LIST_STYLE_TYPE_INDEX
#undef LIST_STYLE_TYPE_SHIFT
#undef LIST_STYLE_TYPE_MASK

#define MARGIN_BOTTOM_INDEX 5
#define MARGIN_BOTTOM_SHIFT 11
#define MARGIN_BOTTOM_MASK 0x3f800

static inline css_error set_margin_bottom(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[MARGIN_BOTTOM_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~MARGIN_BOTTOM_MASK) | ((((uint32_t)type & 0x3) | (
			unit << 2)) << MARGIN_BOTTOM_SHIFT);

	style->i.margin_bottom = length;

	return CSS_OK;
}
#undef MARGIN_BOTTOM_INDEX
#undef MARGIN_BOTTOM_SHIFT
#undef MARGIN_BOTTOM_MASK

#define MARGIN_LEFT_INDEX 5
#define MARGIN_LEFT_SHIFT 18
#define MARGIN_LEFT_MASK 0x1fc0000

static inline css_error set_margin_left(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[MARGIN_LEFT_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~MARGIN_LEFT_MASK) | ((((uint32_t)type & 0x3) | (unit
			<< 2)) << MARGIN_LEFT_SHIFT);

	style->i.margin_left = length;

	return CSS_OK;
}
#undef MARGIN_LEFT_INDEX
#undef MARGIN_LEFT_SHIFT
#undef MARGIN_LEFT_MASK

#define MARGIN_RIGHT_INDEX 5
#define MARGIN_RIGHT_SHIFT 25
#define MARGIN_RIGHT_MASK 0xfe000000

static inline css_error set_margin_right(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[MARGIN_RIGHT_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~MARGIN_RIGHT_MASK) | ((((uint32_t)type & 0x3) | (unit
			<< 2)) << MARGIN_RIGHT_SHIFT);

	style->i.margin_right = length;

	return CSS_OK;
}
#undef MARGIN_RIGHT_INDEX
#undef MARGIN_RIGHT_SHIFT
#undef MARGIN_RIGHT_MASK

#define MARGIN_TOP_INDEX 7
#define MARGIN_TOP_SHIFT 3
#define MARGIN_TOP_MASK 0x3f8

static inline css_error set_margin_top(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[MARGIN_TOP_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~MARGIN_TOP_MASK) | ((((uint32_t)type & 0x3) | (unit
			<< 2)) << MARGIN_TOP_SHIFT);

	style->i.margin_top = length;

	return CSS_OK;
}
#undef MARGIN_TOP_INDEX
#undef MARGIN_TOP_SHIFT
#undef MARGIN_TOP_MASK

#define MASK_CLIP_INDEX 17
#define MASK_CLIP_SHIFT 16
#define MASK_CLIP_MASK 0x10000

static inline css_error set_mask_clip(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MASK_CLIP_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MASK_CLIP_MASK) | (((uint32_t)type & 0x1) <<
			MASK_CLIP_SHIFT);

	lwc_string *old_string = style->i.mask_clip;

	if (string != NULL) {
		style->i.mask_clip = lwc_string_ref(string);
	} else {
		style->i.mask_clip = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MASK_CLIP_INDEX
#undef MASK_CLIP_SHIFT
#undef MASK_CLIP_MASK

#define MASK_COMPOSITE_INDEX 17
#define MASK_COMPOSITE_SHIFT 17
#define MASK_COMPOSITE_MASK 0x20000

static inline css_error set_mask_composite(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MASK_COMPOSITE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MASK_COMPOSITE_MASK) | (((uint32_t)type & 0x1) <<
			MASK_COMPOSITE_SHIFT);

	lwc_string *old_string = style->i.mask_composite;

	if (string != NULL) {
		style->i.mask_composite = lwc_string_ref(string);
	} else {
		style->i.mask_composite = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MASK_COMPOSITE_INDEX
#undef MASK_COMPOSITE_SHIFT
#undef MASK_COMPOSITE_MASK

#define MASK_IMAGE_INDEX 17
#define MASK_IMAGE_SHIFT 18
#define MASK_IMAGE_MASK 0x40000

static inline css_error set_mask_image(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MASK_IMAGE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MASK_IMAGE_MASK) | (((uint32_t)type & 0x1) <<
			MASK_IMAGE_SHIFT);

	lwc_string *old_string = style->i.mask_image;

	if (string != NULL) {
		style->i.mask_image = lwc_string_ref(string);
	} else {
		style->i.mask_image = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MASK_IMAGE_INDEX
#undef MASK_IMAGE_SHIFT
#undef MASK_IMAGE_MASK

#define MASK_MODE_INDEX 17
#define MASK_MODE_SHIFT 19
#define MASK_MODE_MASK 0x80000

static inline css_error set_mask_mode(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MASK_MODE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MASK_MODE_MASK) | (((uint32_t)type & 0x1) <<
			MASK_MODE_SHIFT);

	lwc_string *old_string = style->i.mask_mode;

	if (string != NULL) {
		style->i.mask_mode = lwc_string_ref(string);
	} else {
		style->i.mask_mode = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MASK_MODE_INDEX
#undef MASK_MODE_SHIFT
#undef MASK_MODE_MASK

#define MASK_ORIGIN_INDEX 17
#define MASK_ORIGIN_SHIFT 20
#define MASK_ORIGIN_MASK 0x100000

static inline css_error set_mask_origin(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MASK_ORIGIN_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MASK_ORIGIN_MASK) | (((uint32_t)type & 0x1) <<
			MASK_ORIGIN_SHIFT);

	lwc_string *old_string = style->i.mask_origin;

	if (string != NULL) {
		style->i.mask_origin = lwc_string_ref(string);
	} else {
		style->i.mask_origin = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MASK_ORIGIN_INDEX
#undef MASK_ORIGIN_SHIFT
#undef MASK_ORIGIN_MASK

#define MASK_POSITION_INDEX 17
#define MASK_POSITION_SHIFT 21
#define MASK_POSITION_MASK 0x200000

static inline css_error set_mask_position(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MASK_POSITION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MASK_POSITION_MASK) | (((uint32_t)type & 0x1) <<
			MASK_POSITION_SHIFT);

	lwc_string *old_string = style->i.mask_position;

	if (string != NULL) {
		style->i.mask_position = lwc_string_ref(string);
	} else {
		style->i.mask_position = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MASK_POSITION_INDEX
#undef MASK_POSITION_SHIFT
#undef MASK_POSITION_MASK

#define MASK_REPEAT_INDEX 17
#define MASK_REPEAT_SHIFT 22
#define MASK_REPEAT_MASK 0x400000

static inline css_error set_mask_repeat(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MASK_REPEAT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MASK_REPEAT_MASK) | (((uint32_t)type & 0x1) <<
			MASK_REPEAT_SHIFT);

	lwc_string *old_string = style->i.mask_repeat;

	if (string != NULL) {
		style->i.mask_repeat = lwc_string_ref(string);
	} else {
		style->i.mask_repeat = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MASK_REPEAT_INDEX
#undef MASK_REPEAT_SHIFT
#undef MASK_REPEAT_MASK

#define MASK_SIZE_INDEX 17
#define MASK_SIZE_SHIFT 23
#define MASK_SIZE_MASK 0x800000

static inline css_error set_mask_size(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MASK_SIZE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MASK_SIZE_MASK) | (((uint32_t)type & 0x1) <<
			MASK_SIZE_SHIFT);

	lwc_string *old_string = style->i.mask_size;

	if (string != NULL) {
		style->i.mask_size = lwc_string_ref(string);
	} else {
		style->i.mask_size = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MASK_SIZE_INDEX
#undef MASK_SIZE_SHIFT
#undef MASK_SIZE_MASK

#define MAX_HEIGHT_INDEX 1
#define MAX_HEIGHT_SHIFT 24
#define MAX_HEIGHT_MASK 0xff000000

static inline css_error set_max_height(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[MAX_HEIGHT_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~MAX_HEIGHT_MASK) | ((((uint32_t)type & 0x7) | (unit
			<< 3)) << MAX_HEIGHT_SHIFT);

	style->i.max_height = length;

	return CSS_OK;
}
#undef MAX_HEIGHT_INDEX
#undef MAX_HEIGHT_SHIFT
#undef MAX_HEIGHT_MASK

#define MAX_WIDTH_INDEX 0
#define MAX_WIDTH_SHIFT 0
#define MAX_WIDTH_MASK 0xff

static inline css_error set_max_width(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[MAX_WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~MAX_WIDTH_MASK) | ((((uint32_t)type & 0x7) | (unit <<
			3)) << MAX_WIDTH_SHIFT);

	style->i.max_width = length;

	return CSS_OK;
}
#undef MAX_WIDTH_INDEX
#undef MAX_WIDTH_SHIFT
#undef MAX_WIDTH_MASK

#define MIN_HEIGHT_INDEX 0
#define MIN_HEIGHT_SHIFT 8
#define MIN_HEIGHT_MASK 0xff00

static inline css_error set_min_height(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[MIN_HEIGHT_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~MIN_HEIGHT_MASK) | ((((uint32_t)type & 0x7) | (unit
			<< 3)) << MIN_HEIGHT_SHIFT);

	style->i.min_height = length;

	return CSS_OK;
}
#undef MIN_HEIGHT_INDEX
#undef MIN_HEIGHT_SHIFT
#undef MIN_HEIGHT_MASK

#define MIN_WIDTH_INDEX 0
#define MIN_WIDTH_SHIFT 16
#define MIN_WIDTH_MASK 0xff0000

static inline css_error set_min_width(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[MIN_WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~MIN_WIDTH_MASK) | ((((uint32_t)type & 0x7) | (unit <<
			3)) << MIN_WIDTH_SHIFT);

	style->i.min_width = length;

	return CSS_OK;
}
#undef MIN_WIDTH_INDEX
#undef MIN_WIDTH_SHIFT
#undef MIN_WIDTH_MASK

#define MIX_BLEND_MODE_INDEX 17
#define MIX_BLEND_MODE_SHIFT 24
#define MIX_BLEND_MODE_MASK 0x1000000

static inline css_error set_mix_blend_mode(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[MIX_BLEND_MODE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~MIX_BLEND_MODE_MASK) | (((uint32_t)type & 0x1) <<
			MIX_BLEND_MODE_SHIFT);

	lwc_string *old_string = style->i.mix_blend_mode;

	if (string != NULL) {
		style->i.mix_blend_mode = lwc_string_ref(string);
	} else {
		style->i.mix_blend_mode = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef MIX_BLEND_MODE_INDEX
#undef MIX_BLEND_MODE_SHIFT
#undef MIX_BLEND_MODE_MASK

#define OBJECT_FIT_INDEX 17
#define OBJECT_FIT_SHIFT 25
#define OBJECT_FIT_MASK 0x2000000

static inline css_error set_object_fit(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[OBJECT_FIT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~OBJECT_FIT_MASK) | (((uint32_t)type & 0x1) <<
			OBJECT_FIT_SHIFT);

	lwc_string *old_string = style->i.object_fit;

	if (string != NULL) {
		style->i.object_fit = lwc_string_ref(string);
	} else {
		style->i.object_fit = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef OBJECT_FIT_INDEX
#undef OBJECT_FIT_SHIFT
#undef OBJECT_FIT_MASK

#define OBJECT_POSITION_INDEX 17
#define OBJECT_POSITION_SHIFT 26
#define OBJECT_POSITION_MASK 0x4000000

static inline css_error set_object_position(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[OBJECT_POSITION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~OBJECT_POSITION_MASK) | (((uint32_t)type & 0x1) <<
			OBJECT_POSITION_SHIFT);

	lwc_string *old_string = style->i.object_position;

	if (string != NULL) {
		style->i.object_position = lwc_string_ref(string);
	} else {
		style->i.object_position = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef OBJECT_POSITION_INDEX
#undef OBJECT_POSITION_SHIFT
#undef OBJECT_POSITION_MASK

#define OPACITY_INDEX 17
#define OPACITY_SHIFT 27
#define OPACITY_MASK 0x8000000

static inline css_error set_opacity(css_computed_style *style, uint8_t type,
		css_fixed fixed)
{
	uint32_t *bits = &style->i.bits[OPACITY_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~OPACITY_MASK) | (((uint32_t)type & 0x1) <<
			OPACITY_SHIFT);

	style->i.opacity = fixed;

	return CSS_OK;
}
#undef OPACITY_INDEX
#undef OPACITY_SHIFT
#undef OPACITY_MASK

#define ORDER_INDEX 17
#define ORDER_SHIFT 28
#define ORDER_MASK 0x10000000

static inline css_error set_order(css_computed_style *style, uint8_t type,
		int32_t integer)
{
	uint32_t *bits = &style->i.bits[ORDER_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~ORDER_MASK) | (((uint32_t)type & 0x1) << ORDER_SHIFT);

	style->i.order = integer;

	return CSS_OK;
}
#undef ORDER_INDEX
#undef ORDER_SHIFT
#undef ORDER_MASK

#define ORPHANS_INDEX 17
#define ORPHANS_SHIFT 29
#define ORPHANS_MASK 0x20000000

static inline css_error set_orphans(css_computed_style *style, uint8_t type,
		int32_t integer)
{
	uint32_t *bits = &style->i.bits[ORPHANS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~ORPHANS_MASK) | (((uint32_t)type & 0x1) <<
			ORPHANS_SHIFT);

	style->i.orphans = integer;

	return CSS_OK;
}
#undef ORPHANS_INDEX
#undef ORPHANS_SHIFT
#undef ORPHANS_MASK

#define OUTLINE_COLOR_INDEX 11
#define OUTLINE_COLOR_SHIFT 24
#define OUTLINE_COLOR_MASK 0x3000000

static inline css_error set_outline_color(css_computed_style *style, uint8_t
		type, css_color color)
{
	uint32_t *bits = &style->i.bits[OUTLINE_COLOR_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~OUTLINE_COLOR_MASK) | (((uint32_t)type & 0x3) <<
			OUTLINE_COLOR_SHIFT);

	style->i.outline_color = color;

	return CSS_OK;
}
#undef OUTLINE_COLOR_INDEX
#undef OUTLINE_COLOR_SHIFT
#undef OUTLINE_COLOR_MASK

#define OUTLINE_OFFSET_INDEX 17
#define OUTLINE_OFFSET_SHIFT 30
#define OUTLINE_OFFSET_MASK 0x40000000

static inline css_error set_outline_offset(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[OUTLINE_OFFSET_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~OUTLINE_OFFSET_MASK) | (((uint32_t)type & 0x1) <<
			OUTLINE_OFFSET_SHIFT);

	lwc_string *old_string = style->i.outline_offset;

	if (string != NULL) {
		style->i.outline_offset = lwc_string_ref(string);
	} else {
		style->i.outline_offset = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef OUTLINE_OFFSET_INDEX
#undef OUTLINE_OFFSET_SHIFT
#undef OUTLINE_OFFSET_MASK

#define OUTLINE_STYLE_INDEX 6
#define OUTLINE_STYLE_SHIFT 0
#define OUTLINE_STYLE_MASK 0xf

static inline css_error set_outline_style(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[OUTLINE_STYLE_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~OUTLINE_STYLE_MASK) | (((uint32_t)type & 0xf) <<
			OUTLINE_STYLE_SHIFT);

	return CSS_OK;
}
#undef OUTLINE_STYLE_INDEX
#undef OUTLINE_STYLE_SHIFT
#undef OUTLINE_STYLE_MASK

#define OUTLINE_WIDTH_INDEX 0
#define OUTLINE_WIDTH_SHIFT 24
#define OUTLINE_WIDTH_MASK 0xff000000

static inline css_error set_outline_width(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[OUTLINE_WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~OUTLINE_WIDTH_MASK) | ((((uint32_t)type & 0x7) | (
			unit << 3)) << OUTLINE_WIDTH_SHIFT);

	style->i.outline_width = length;

	return CSS_OK;
}
#undef OUTLINE_WIDTH_INDEX
#undef OUTLINE_WIDTH_SHIFT
#undef OUTLINE_WIDTH_MASK

#define OVERFLOW_CLIP_MARGIN_INDEX 17
#define OVERFLOW_CLIP_MARGIN_SHIFT 31
#define OVERFLOW_CLIP_MARGIN_MASK 0x80000000

static inline css_error set_overflow_clip_margin(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[OVERFLOW_CLIP_MARGIN_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~OVERFLOW_CLIP_MARGIN_MASK) | (((uint32_t)type & 0x1)
			<< OVERFLOW_CLIP_MARGIN_SHIFT);

	lwc_string *old_string = style->i.overflow_clip_margin;

	if (string != NULL) {
		style->i.overflow_clip_margin = lwc_string_ref(string);
	} else {
		style->i.overflow_clip_margin = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef OVERFLOW_CLIP_MARGIN_INDEX
#undef OVERFLOW_CLIP_MARGIN_SHIFT
#undef OVERFLOW_CLIP_MARGIN_MASK

#define OVERFLOW_WRAP_INDEX 16
#define OVERFLOW_WRAP_SHIFT 0
#define OVERFLOW_WRAP_MASK 0x1

static inline css_error set_overflow_wrap(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[OVERFLOW_WRAP_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~OVERFLOW_WRAP_MASK) | (((uint32_t)type & 0x1) <<
			OVERFLOW_WRAP_SHIFT);

	lwc_string *old_string = style->i.overflow_wrap;

	if (string != NULL) {
		style->i.overflow_wrap = lwc_string_ref(string);
	} else {
		style->i.overflow_wrap = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef OVERFLOW_WRAP_INDEX
#undef OVERFLOW_WRAP_SHIFT
#undef OVERFLOW_WRAP_MASK

#define OVERFLOW_X_INDEX 10
#define OVERFLOW_X_SHIFT 14
#define OVERFLOW_X_MASK 0x1c000

static inline css_error set_overflow_x(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[OVERFLOW_X_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~OVERFLOW_X_MASK) | (((uint32_t)type & 0x7) <<
			OVERFLOW_X_SHIFT);

	return CSS_OK;
}
#undef OVERFLOW_X_INDEX
#undef OVERFLOW_X_SHIFT
#undef OVERFLOW_X_MASK

#define OVERFLOW_Y_INDEX 10
#define OVERFLOW_Y_SHIFT 17
#define OVERFLOW_Y_MASK 0xe0000

static inline css_error set_overflow_y(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[OVERFLOW_Y_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~OVERFLOW_Y_MASK) | (((uint32_t)type & 0x7) <<
			OVERFLOW_Y_SHIFT);

	return CSS_OK;
}
#undef OVERFLOW_Y_INDEX
#undef OVERFLOW_Y_SHIFT
#undef OVERFLOW_Y_MASK

#define PADDING_BOTTOM_INDEX 8
#define PADDING_BOTTOM_SHIFT 8
#define PADDING_BOTTOM_MASK 0x3f00

static inline css_error set_padding_bottom(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[PADDING_BOTTOM_INDEX];

	/* 6bits: uuuuut : unit | type */
	*bits = (*bits & ~PADDING_BOTTOM_MASK) | ((((uint32_t)type & 0x1) | (
			unit << 1)) << PADDING_BOTTOM_SHIFT);

	style->i.padding_bottom = length;

	return CSS_OK;
}
#undef PADDING_BOTTOM_INDEX
#undef PADDING_BOTTOM_SHIFT
#undef PADDING_BOTTOM_MASK

#define PADDING_LEFT_INDEX 8
#define PADDING_LEFT_SHIFT 14
#define PADDING_LEFT_MASK 0xfc000

static inline css_error set_padding_left(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[PADDING_LEFT_INDEX];

	/* 6bits: uuuuut : unit | type */
	*bits = (*bits & ~PADDING_LEFT_MASK) | ((((uint32_t)type & 0x1) | (unit
			<< 1)) << PADDING_LEFT_SHIFT);

	style->i.padding_left = length;

	return CSS_OK;
}
#undef PADDING_LEFT_INDEX
#undef PADDING_LEFT_SHIFT
#undef PADDING_LEFT_MASK

#define PADDING_RIGHT_INDEX 8
#define PADDING_RIGHT_SHIFT 20
#define PADDING_RIGHT_MASK 0x3f00000

static inline css_error set_padding_right(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[PADDING_RIGHT_INDEX];

	/* 6bits: uuuuut : unit | type */
	*bits = (*bits & ~PADDING_RIGHT_MASK) | ((((uint32_t)type & 0x1) | (
			unit << 1)) << PADDING_RIGHT_SHIFT);

	style->i.padding_right = length;

	return CSS_OK;
}
#undef PADDING_RIGHT_INDEX
#undef PADDING_RIGHT_SHIFT
#undef PADDING_RIGHT_MASK

#define PADDING_TOP_INDEX 8
#define PADDING_TOP_SHIFT 26
#define PADDING_TOP_MASK 0xfc000000

static inline css_error set_padding_top(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[PADDING_TOP_INDEX];

	/* 6bits: uuuuut : unit | type */
	*bits = (*bits & ~PADDING_TOP_MASK) | ((((uint32_t)type & 0x1) | (unit
			<< 1)) << PADDING_TOP_SHIFT);

	style->i.padding_top = length;

	return CSS_OK;
}
#undef PADDING_TOP_INDEX
#undef PADDING_TOP_SHIFT
#undef PADDING_TOP_MASK

#define PAGE_BREAK_AFTER_INDEX 10
#define PAGE_BREAK_AFTER_SHIFT 20
#define PAGE_BREAK_AFTER_MASK 0x700000

static inline css_error set_page_break_after(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[PAGE_BREAK_AFTER_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~PAGE_BREAK_AFTER_MASK) | (((uint32_t)type & 0x7) <<
			PAGE_BREAK_AFTER_SHIFT);

	return CSS_OK;
}
#undef PAGE_BREAK_AFTER_INDEX
#undef PAGE_BREAK_AFTER_SHIFT
#undef PAGE_BREAK_AFTER_MASK

#define PAGE_BREAK_BEFORE_INDEX 10
#define PAGE_BREAK_BEFORE_SHIFT 23
#define PAGE_BREAK_BEFORE_MASK 0x3800000

static inline css_error set_page_break_before(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[PAGE_BREAK_BEFORE_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~PAGE_BREAK_BEFORE_MASK) | (((uint32_t)type & 0x7) <<
			PAGE_BREAK_BEFORE_SHIFT);

	return CSS_OK;
}
#undef PAGE_BREAK_BEFORE_INDEX
#undef PAGE_BREAK_BEFORE_SHIFT
#undef PAGE_BREAK_BEFORE_MASK

#define PAGE_BREAK_INSIDE_INDEX 11
#define PAGE_BREAK_INSIDE_SHIFT 26
#define PAGE_BREAK_INSIDE_MASK 0xc000000

static inline css_error set_page_break_inside(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[PAGE_BREAK_INSIDE_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~PAGE_BREAK_INSIDE_MASK) | (((uint32_t)type & 0x3) <<
			PAGE_BREAK_INSIDE_SHIFT);

	return CSS_OK;
}
#undef PAGE_BREAK_INSIDE_INDEX
#undef PAGE_BREAK_INSIDE_SHIFT
#undef PAGE_BREAK_INSIDE_MASK

#define PERSPECTIVE_INDEX 16
#define PERSPECTIVE_SHIFT 1
#define PERSPECTIVE_MASK 0x2

static inline css_error set_perspective(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[PERSPECTIVE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~PERSPECTIVE_MASK) | (((uint32_t)type & 0x1) <<
			PERSPECTIVE_SHIFT);

	lwc_string *old_string = style->i.perspective;

	if (string != NULL) {
		style->i.perspective = lwc_string_ref(string);
	} else {
		style->i.perspective = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef PERSPECTIVE_INDEX
#undef PERSPECTIVE_SHIFT
#undef PERSPECTIVE_MASK

#define PERSPECTIVE_ORIGIN_INDEX 16
#define PERSPECTIVE_ORIGIN_SHIFT 2
#define PERSPECTIVE_ORIGIN_MASK 0x4

static inline css_error set_perspective_origin(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[PERSPECTIVE_ORIGIN_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~PERSPECTIVE_ORIGIN_MASK) | (((uint32_t)type & 0x1) <<
			PERSPECTIVE_ORIGIN_SHIFT);

	lwc_string *old_string = style->i.perspective_origin;

	if (string != NULL) {
		style->i.perspective_origin = lwc_string_ref(string);
	} else {
		style->i.perspective_origin = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef PERSPECTIVE_ORIGIN_INDEX
#undef PERSPECTIVE_ORIGIN_SHIFT
#undef PERSPECTIVE_ORIGIN_MASK

#define POINTER_EVENTS_INDEX 16
#define POINTER_EVENTS_SHIFT 3
#define POINTER_EVENTS_MASK 0x8

static inline css_error set_pointer_events(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[POINTER_EVENTS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~POINTER_EVENTS_MASK) | (((uint32_t)type & 0x1) <<
			POINTER_EVENTS_SHIFT);

	lwc_string *old_string = style->i.pointer_events;

	if (string != NULL) {
		style->i.pointer_events = lwc_string_ref(string);
	} else {
		style->i.pointer_events = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef POINTER_EVENTS_INDEX
#undef POINTER_EVENTS_SHIFT
#undef POINTER_EVENTS_MASK

#define POSITION_INDEX 10
#define POSITION_SHIFT 26
#define POSITION_MASK 0x1c000000

static inline css_error set_position(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[POSITION_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~POSITION_MASK) | (((uint32_t)type & 0x7) <<
			POSITION_SHIFT);

	return CSS_OK;
}
#undef POSITION_INDEX
#undef POSITION_SHIFT
#undef POSITION_MASK

#define QUOTES_INDEX 11
#define QUOTES_SHIFT 28
#define QUOTES_MASK 0x30000000

static inline css_error set_quotes(css_computed_style *style, uint8_t type,
		lwc_string **string_arr)
{
	uint32_t *bits = &style->i.bits[QUOTES_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~QUOTES_MASK) | (((uint32_t)type & 0x3) <<
			QUOTES_SHIFT);

	lwc_string **old_string_arr = style->quotes;
	lwc_string **s;

	for (s = string_arr; s != NULL && *s != NULL; s++)
		*s = lwc_string_ref(*s);

	style->quotes = string_arr;

	/* Free existing array */
	if (old_string_arr != NULL) {
		for (s = old_string_arr; *s != NULL; s++)
			lwc_string_unref(*s);

		if (old_string_arr != string_arr)
			free(old_string_arr);
	}

	return CSS_OK;
}
#undef QUOTES_INDEX
#undef QUOTES_SHIFT
#undef QUOTES_MASK

#define RESIZE_INDEX 16
#define RESIZE_SHIFT 4
#define RESIZE_MASK 0x10

static inline css_error set_resize(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[RESIZE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~RESIZE_MASK) | (((uint32_t)type & 0x1) <<
			RESIZE_SHIFT);

	lwc_string *old_string = style->i.resize;

	if (string != NULL) {
		style->i.resize = lwc_string_ref(string);
	} else {
		style->i.resize = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef RESIZE_INDEX
#undef RESIZE_SHIFT
#undef RESIZE_MASK

#define RIGHT_INDEX 7
#define RIGHT_SHIFT 10
#define RIGHT_MASK 0x1fc00

static inline css_error set_right(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[RIGHT_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~RIGHT_MASK) | ((((uint32_t)type & 0x3) | (unit << 2))
			<< RIGHT_SHIFT);

	style->i.right = length;

	return CSS_OK;
}
#undef RIGHT_INDEX
#undef RIGHT_SHIFT
#undef RIGHT_MASK

#define ROTATE_INDEX 16
#define ROTATE_SHIFT 5
#define ROTATE_MASK 0x20

static inline css_error set_rotate(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[ROTATE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~ROTATE_MASK) | (((uint32_t)type & 0x1) <<
			ROTATE_SHIFT);

	lwc_string *old_string = style->i.rotate;

	if (string != NULL) {
		style->i.rotate = lwc_string_ref(string);
	} else {
		style->i.rotate = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef ROTATE_INDEX
#undef ROTATE_SHIFT
#undef ROTATE_MASK

#define ROW_GAP_INDEX 3
#define ROW_GAP_SHIFT 7
#define ROW_GAP_MASK 0x7f80

static inline css_error set_row_gap(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[ROW_GAP_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~ROW_GAP_MASK) | ((((uint32_t)type & 0x7) | (unit <<
			3)) << ROW_GAP_SHIFT);

	style->i.row_gap = length;

	return CSS_OK;
}
#undef ROW_GAP_INDEX
#undef ROW_GAP_SHIFT
#undef ROW_GAP_MASK

#define SCALE_INDEX 16
#define SCALE_SHIFT 6
#define SCALE_MASK 0x40

static inline css_error set_scale(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCALE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCALE_MASK) | (((uint32_t)type & 0x1) << SCALE_SHIFT);

	lwc_string *old_string = style->i.scale;

	if (string != NULL) {
		style->i.scale = lwc_string_ref(string);
	} else {
		style->i.scale = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCALE_INDEX
#undef SCALE_SHIFT
#undef SCALE_MASK

#define SCROLL_BEHAVIOR_INDEX 16
#define SCROLL_BEHAVIOR_SHIFT 7
#define SCROLL_BEHAVIOR_MASK 0x80

static inline css_error set_scroll_behavior(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_BEHAVIOR_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_BEHAVIOR_MASK) | (((uint32_t)type & 0x1) <<
			SCROLL_BEHAVIOR_SHIFT);

	lwc_string *old_string = style->i.scroll_behavior;

	if (string != NULL) {
		style->i.scroll_behavior = lwc_string_ref(string);
	} else {
		style->i.scroll_behavior = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_BEHAVIOR_INDEX
#undef SCROLL_BEHAVIOR_SHIFT
#undef SCROLL_BEHAVIOR_MASK

#define SCROLL_MARGIN_BOTTOM_INDEX 16
#define SCROLL_MARGIN_BOTTOM_SHIFT 8
#define SCROLL_MARGIN_BOTTOM_MASK 0x100

static inline css_error set_scroll_margin_bottom(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_MARGIN_BOTTOM_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_MARGIN_BOTTOM_MASK) | (((uint32_t)type & 0x1)
			<< SCROLL_MARGIN_BOTTOM_SHIFT);

	lwc_string *old_string = style->i.scroll_margin_bottom;

	if (string != NULL) {
		style->i.scroll_margin_bottom = lwc_string_ref(string);
	} else {
		style->i.scroll_margin_bottom = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_MARGIN_BOTTOM_INDEX
#undef SCROLL_MARGIN_BOTTOM_SHIFT
#undef SCROLL_MARGIN_BOTTOM_MASK

#define SCROLL_MARGIN_LEFT_INDEX 16
#define SCROLL_MARGIN_LEFT_SHIFT 9
#define SCROLL_MARGIN_LEFT_MASK 0x200

static inline css_error set_scroll_margin_left(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_MARGIN_LEFT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_MARGIN_LEFT_MASK) | (((uint32_t)type & 0x1) <<
			SCROLL_MARGIN_LEFT_SHIFT);

	lwc_string *old_string = style->i.scroll_margin_left;

	if (string != NULL) {
		style->i.scroll_margin_left = lwc_string_ref(string);
	} else {
		style->i.scroll_margin_left = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_MARGIN_LEFT_INDEX
#undef SCROLL_MARGIN_LEFT_SHIFT
#undef SCROLL_MARGIN_LEFT_MASK

#define SCROLL_MARGIN_RIGHT_INDEX 16
#define SCROLL_MARGIN_RIGHT_SHIFT 10
#define SCROLL_MARGIN_RIGHT_MASK 0x400

static inline css_error set_scroll_margin_right(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_MARGIN_RIGHT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_MARGIN_RIGHT_MASK) | (((uint32_t)type & 0x1)
			<< SCROLL_MARGIN_RIGHT_SHIFT);

	lwc_string *old_string = style->i.scroll_margin_right;

	if (string != NULL) {
		style->i.scroll_margin_right = lwc_string_ref(string);
	} else {
		style->i.scroll_margin_right = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_MARGIN_RIGHT_INDEX
#undef SCROLL_MARGIN_RIGHT_SHIFT
#undef SCROLL_MARGIN_RIGHT_MASK

#define SCROLL_MARGIN_TOP_INDEX 16
#define SCROLL_MARGIN_TOP_SHIFT 11
#define SCROLL_MARGIN_TOP_MASK 0x800

static inline css_error set_scroll_margin_top(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_MARGIN_TOP_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_MARGIN_TOP_MASK) | (((uint32_t)type & 0x1) <<
			SCROLL_MARGIN_TOP_SHIFT);

	lwc_string *old_string = style->i.scroll_margin_top;

	if (string != NULL) {
		style->i.scroll_margin_top = lwc_string_ref(string);
	} else {
		style->i.scroll_margin_top = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_MARGIN_TOP_INDEX
#undef SCROLL_MARGIN_TOP_SHIFT
#undef SCROLL_MARGIN_TOP_MASK

#define SCROLL_PADDING_BOTTOM_INDEX 16
#define SCROLL_PADDING_BOTTOM_SHIFT 12
#define SCROLL_PADDING_BOTTOM_MASK 0x1000

static inline css_error set_scroll_padding_bottom(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_PADDING_BOTTOM_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_PADDING_BOTTOM_MASK) | (((uint32_t)type & 0x1)
			<< SCROLL_PADDING_BOTTOM_SHIFT);

	lwc_string *old_string = style->i.scroll_padding_bottom;

	if (string != NULL) {
		style->i.scroll_padding_bottom = lwc_string_ref(string);
	} else {
		style->i.scroll_padding_bottom = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_PADDING_BOTTOM_INDEX
#undef SCROLL_PADDING_BOTTOM_SHIFT
#undef SCROLL_PADDING_BOTTOM_MASK

#define SCROLL_PADDING_LEFT_INDEX 16
#define SCROLL_PADDING_LEFT_SHIFT 13
#define SCROLL_PADDING_LEFT_MASK 0x2000

static inline css_error set_scroll_padding_left(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_PADDING_LEFT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_PADDING_LEFT_MASK) | (((uint32_t)type & 0x1)
			<< SCROLL_PADDING_LEFT_SHIFT);

	lwc_string *old_string = style->i.scroll_padding_left;

	if (string != NULL) {
		style->i.scroll_padding_left = lwc_string_ref(string);
	} else {
		style->i.scroll_padding_left = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_PADDING_LEFT_INDEX
#undef SCROLL_PADDING_LEFT_SHIFT
#undef SCROLL_PADDING_LEFT_MASK

#define SCROLL_PADDING_RIGHT_INDEX 16
#define SCROLL_PADDING_RIGHT_SHIFT 14
#define SCROLL_PADDING_RIGHT_MASK 0x4000

static inline css_error set_scroll_padding_right(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_PADDING_RIGHT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_PADDING_RIGHT_MASK) | (((uint32_t)type & 0x1)
			<< SCROLL_PADDING_RIGHT_SHIFT);

	lwc_string *old_string = style->i.scroll_padding_right;

	if (string != NULL) {
		style->i.scroll_padding_right = lwc_string_ref(string);
	} else {
		style->i.scroll_padding_right = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_PADDING_RIGHT_INDEX
#undef SCROLL_PADDING_RIGHT_SHIFT
#undef SCROLL_PADDING_RIGHT_MASK

#define SCROLL_PADDING_TOP_INDEX 16
#define SCROLL_PADDING_TOP_SHIFT 15
#define SCROLL_PADDING_TOP_MASK 0x8000

static inline css_error set_scroll_padding_top(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLL_PADDING_TOP_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLL_PADDING_TOP_MASK) | (((uint32_t)type & 0x1) <<
			SCROLL_PADDING_TOP_SHIFT);

	lwc_string *old_string = style->i.scroll_padding_top;

	if (string != NULL) {
		style->i.scroll_padding_top = lwc_string_ref(string);
	} else {
		style->i.scroll_padding_top = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLL_PADDING_TOP_INDEX
#undef SCROLL_PADDING_TOP_SHIFT
#undef SCROLL_PADDING_TOP_MASK

#define SCROLLBAR_GUTTER_INDEX 16
#define SCROLLBAR_GUTTER_SHIFT 16
#define SCROLLBAR_GUTTER_MASK 0x10000

static inline css_error set_scrollbar_gutter(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLLBAR_GUTTER_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLLBAR_GUTTER_MASK) | (((uint32_t)type & 0x1) <<
			SCROLLBAR_GUTTER_SHIFT);

	lwc_string *old_string = style->i.scrollbar_gutter;

	if (string != NULL) {
		style->i.scrollbar_gutter = lwc_string_ref(string);
	} else {
		style->i.scrollbar_gutter = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLLBAR_GUTTER_INDEX
#undef SCROLLBAR_GUTTER_SHIFT
#undef SCROLLBAR_GUTTER_MASK

#define SCROLLBAR_WIDTH_INDEX 16
#define SCROLLBAR_WIDTH_SHIFT 17
#define SCROLLBAR_WIDTH_MASK 0x20000

static inline css_error set_scrollbar_width(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[SCROLLBAR_WIDTH_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~SCROLLBAR_WIDTH_MASK) | (((uint32_t)type & 0x1) <<
			SCROLLBAR_WIDTH_SHIFT);

	lwc_string *old_string = style->i.scrollbar_width;

	if (string != NULL) {
		style->i.scrollbar_width = lwc_string_ref(string);
	} else {
		style->i.scrollbar_width = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef SCROLLBAR_WIDTH_INDEX
#undef SCROLLBAR_WIDTH_SHIFT
#undef SCROLLBAR_WIDTH_MASK

#define STROKE_OPACITY_INDEX 16
#define STROKE_OPACITY_SHIFT 18
#define STROKE_OPACITY_MASK 0x40000

static inline css_error set_stroke_opacity(css_computed_style *style, uint8_t
		type, css_fixed fixed)
{
	uint32_t *bits = &style->i.bits[STROKE_OPACITY_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~STROKE_OPACITY_MASK) | (((uint32_t)type & 0x1) <<
			STROKE_OPACITY_SHIFT);

	style->i.stroke_opacity = fixed;

	return CSS_OK;
}
#undef STROKE_OPACITY_INDEX
#undef STROKE_OPACITY_SHIFT
#undef STROKE_OPACITY_MASK

#define TAB_SIZE_INDEX 16
#define TAB_SIZE_SHIFT 19
#define TAB_SIZE_MASK 0x80000

static inline css_error set_tab_size(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TAB_SIZE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TAB_SIZE_MASK) | (((uint32_t)type & 0x1) <<
			TAB_SIZE_SHIFT);

	lwc_string *old_string = style->i.tab_size;

	if (string != NULL) {
		style->i.tab_size = lwc_string_ref(string);
	} else {
		style->i.tab_size = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TAB_SIZE_INDEX
#undef TAB_SIZE_SHIFT
#undef TAB_SIZE_MASK

#define TABLE_LAYOUT_INDEX 11
#define TABLE_LAYOUT_SHIFT 30
#define TABLE_LAYOUT_MASK 0xc0000000

static inline css_error set_table_layout(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[TABLE_LAYOUT_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~TABLE_LAYOUT_MASK) | (((uint32_t)type & 0x3) <<
			TABLE_LAYOUT_SHIFT);

	return CSS_OK;
}
#undef TABLE_LAYOUT_INDEX
#undef TABLE_LAYOUT_SHIFT
#undef TABLE_LAYOUT_MASK

#define TEXT_ALIGN_INDEX 5
#define TEXT_ALIGN_SHIFT 0
#define TEXT_ALIGN_MASK 0xf

static inline css_error set_text_align(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[TEXT_ALIGN_INDEX];

	/* 4bits: tttt : type */
	*bits = (*bits & ~TEXT_ALIGN_MASK) | (((uint32_t)type & 0xf) <<
			TEXT_ALIGN_SHIFT);

	return CSS_OK;
}
#undef TEXT_ALIGN_INDEX
#undef TEXT_ALIGN_SHIFT
#undef TEXT_ALIGN_MASK

#define TEXT_ALIGN_LAST_INDEX 16
#define TEXT_ALIGN_LAST_SHIFT 20
#define TEXT_ALIGN_LAST_MASK 0x100000

static inline css_error set_text_align_last(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_ALIGN_LAST_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_ALIGN_LAST_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_ALIGN_LAST_SHIFT);

	lwc_string *old_string = style->i.text_align_last;

	if (string != NULL) {
		style->i.text_align_last = lwc_string_ref(string);
	} else {
		style->i.text_align_last = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_ALIGN_LAST_INDEX
#undef TEXT_ALIGN_LAST_SHIFT
#undef TEXT_ALIGN_LAST_MASK

#define TEXT_BOX_EDGE_INDEX 16
#define TEXT_BOX_EDGE_SHIFT 21
#define TEXT_BOX_EDGE_MASK 0x200000

static inline css_error set_text_box_edge(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_BOX_EDGE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_BOX_EDGE_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_BOX_EDGE_SHIFT);

	lwc_string *old_string = style->i.text_box_edge;

	if (string != NULL) {
		style->i.text_box_edge = lwc_string_ref(string);
	} else {
		style->i.text_box_edge = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_BOX_EDGE_INDEX
#undef TEXT_BOX_EDGE_SHIFT
#undef TEXT_BOX_EDGE_MASK

#define TEXT_BOX_TRIM_INDEX 16
#define TEXT_BOX_TRIM_SHIFT 22
#define TEXT_BOX_TRIM_MASK 0x400000

static inline css_error set_text_box_trim(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_BOX_TRIM_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_BOX_TRIM_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_BOX_TRIM_SHIFT);

	lwc_string *old_string = style->i.text_box_trim;

	if (string != NULL) {
		style->i.text_box_trim = lwc_string_ref(string);
	} else {
		style->i.text_box_trim = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_BOX_TRIM_INDEX
#undef TEXT_BOX_TRIM_SHIFT
#undef TEXT_BOX_TRIM_MASK

#define TEXT_DECORATION_INDEX 13
#define TEXT_DECORATION_SHIFT 10
#define TEXT_DECORATION_MASK 0x7c00

static inline css_error set_text_decoration(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[TEXT_DECORATION_INDEX];

	/* 5bits: ttttt : type */
	*bits = (*bits & ~TEXT_DECORATION_MASK) | (((uint32_t)type & 0x1f) <<
			TEXT_DECORATION_SHIFT);

	return CSS_OK;
}
#undef TEXT_DECORATION_INDEX
#undef TEXT_DECORATION_SHIFT
#undef TEXT_DECORATION_MASK

#define TEXT_DECORATION_COLOR_INDEX 16
#define TEXT_DECORATION_COLOR_SHIFT 23
#define TEXT_DECORATION_COLOR_MASK 0x800000

static inline css_error set_text_decoration_color(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_DECORATION_COLOR_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_DECORATION_COLOR_MASK) | (((uint32_t)type & 0x1)
			<< TEXT_DECORATION_COLOR_SHIFT);

	lwc_string *old_string = style->i.text_decoration_color;

	if (string != NULL) {
		style->i.text_decoration_color = lwc_string_ref(string);
	} else {
		style->i.text_decoration_color = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_DECORATION_COLOR_INDEX
#undef TEXT_DECORATION_COLOR_SHIFT
#undef TEXT_DECORATION_COLOR_MASK

#define TEXT_DECORATION_INSET_INDEX 16
#define TEXT_DECORATION_INSET_SHIFT 24
#define TEXT_DECORATION_INSET_MASK 0x1000000

static inline css_error set_text_decoration_inset(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_DECORATION_INSET_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_DECORATION_INSET_MASK) | (((uint32_t)type & 0x1)
			<< TEXT_DECORATION_INSET_SHIFT);

	lwc_string *old_string = style->i.text_decoration_inset;

	if (string != NULL) {
		style->i.text_decoration_inset = lwc_string_ref(string);
	} else {
		style->i.text_decoration_inset = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_DECORATION_INSET_INDEX
#undef TEXT_DECORATION_INSET_SHIFT
#undef TEXT_DECORATION_INSET_MASK

#define TEXT_DECORATION_SKIP_INK_INDEX 16
#define TEXT_DECORATION_SKIP_INK_SHIFT 25
#define TEXT_DECORATION_SKIP_INK_MASK 0x2000000

static inline css_error set_text_decoration_skip_ink(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_DECORATION_SKIP_INK_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_DECORATION_SKIP_INK_MASK) | (((uint32_t)type &
			0x1) << TEXT_DECORATION_SKIP_INK_SHIFT);

	lwc_string *old_string = style->i.text_decoration_skip_ink;

	if (string != NULL) {
		style->i.text_decoration_skip_ink = lwc_string_ref(string);
	} else {
		style->i.text_decoration_skip_ink = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_DECORATION_SKIP_INK_INDEX
#undef TEXT_DECORATION_SKIP_INK_SHIFT
#undef TEXT_DECORATION_SKIP_INK_MASK

#define TEXT_DECORATION_STYLE_INDEX 16
#define TEXT_DECORATION_STYLE_SHIFT 26
#define TEXT_DECORATION_STYLE_MASK 0x4000000

static inline css_error set_text_decoration_style(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_DECORATION_STYLE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_DECORATION_STYLE_MASK) | (((uint32_t)type & 0x1)
			<< TEXT_DECORATION_STYLE_SHIFT);

	lwc_string *old_string = style->i.text_decoration_style;

	if (string != NULL) {
		style->i.text_decoration_style = lwc_string_ref(string);
	} else {
		style->i.text_decoration_style = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_DECORATION_STYLE_INDEX
#undef TEXT_DECORATION_STYLE_SHIFT
#undef TEXT_DECORATION_STYLE_MASK

#define TEXT_DECORATION_THICKNESS_INDEX 16
#define TEXT_DECORATION_THICKNESS_SHIFT 27
#define TEXT_DECORATION_THICKNESS_MASK 0x8000000

static inline css_error set_text_decoration_thickness(css_computed_style
		*style, uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_DECORATION_THICKNESS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_DECORATION_THICKNESS_MASK) | (((uint32_t)type &
			0x1) << TEXT_DECORATION_THICKNESS_SHIFT);

	lwc_string *old_string = style->i.text_decoration_thickness;

	if (string != NULL) {
		style->i.text_decoration_thickness = lwc_string_ref(string);
	} else {
		style->i.text_decoration_thickness = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_DECORATION_THICKNESS_INDEX
#undef TEXT_DECORATION_THICKNESS_SHIFT
#undef TEXT_DECORATION_THICKNESS_MASK

#define TEXT_EMPHASIS_COLOR_INDEX 16
#define TEXT_EMPHASIS_COLOR_SHIFT 28
#define TEXT_EMPHASIS_COLOR_MASK 0x10000000

static inline css_error set_text_emphasis_color(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_EMPHASIS_COLOR_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_EMPHASIS_COLOR_MASK) | (((uint32_t)type & 0x1)
			<< TEXT_EMPHASIS_COLOR_SHIFT);

	lwc_string *old_string = style->i.text_emphasis_color;

	if (string != NULL) {
		style->i.text_emphasis_color = lwc_string_ref(string);
	} else {
		style->i.text_emphasis_color = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_EMPHASIS_COLOR_INDEX
#undef TEXT_EMPHASIS_COLOR_SHIFT
#undef TEXT_EMPHASIS_COLOR_MASK

#define TEXT_EMPHASIS_POSITION_INDEX 16
#define TEXT_EMPHASIS_POSITION_SHIFT 29
#define TEXT_EMPHASIS_POSITION_MASK 0x20000000

static inline css_error set_text_emphasis_position(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_EMPHASIS_POSITION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_EMPHASIS_POSITION_MASK) | (((uint32_t)type &
			0x1) << TEXT_EMPHASIS_POSITION_SHIFT);

	lwc_string *old_string = style->i.text_emphasis_position;

	if (string != NULL) {
		style->i.text_emphasis_position = lwc_string_ref(string);
	} else {
		style->i.text_emphasis_position = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_EMPHASIS_POSITION_INDEX
#undef TEXT_EMPHASIS_POSITION_SHIFT
#undef TEXT_EMPHASIS_POSITION_MASK

#define TEXT_EMPHASIS_STYLE_INDEX 16
#define TEXT_EMPHASIS_STYLE_SHIFT 30
#define TEXT_EMPHASIS_STYLE_MASK 0x40000000

static inline css_error set_text_emphasis_style(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_EMPHASIS_STYLE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_EMPHASIS_STYLE_MASK) | (((uint32_t)type & 0x1)
			<< TEXT_EMPHASIS_STYLE_SHIFT);

	lwc_string *old_string = style->i.text_emphasis_style;

	if (string != NULL) {
		style->i.text_emphasis_style = lwc_string_ref(string);
	} else {
		style->i.text_emphasis_style = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_EMPHASIS_STYLE_INDEX
#undef TEXT_EMPHASIS_STYLE_SHIFT
#undef TEXT_EMPHASIS_STYLE_MASK

#define TEXT_FILL_COLOR_INDEX 16
#define TEXT_FILL_COLOR_SHIFT 31
#define TEXT_FILL_COLOR_MASK 0x80000000

static inline css_error set_text_fill_color(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_FILL_COLOR_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_FILL_COLOR_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_FILL_COLOR_SHIFT);

	lwc_string *old_string = style->i.text_fill_color;

	if (string != NULL) {
		style->i.text_fill_color = lwc_string_ref(string);
	} else {
		style->i.text_fill_color = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_FILL_COLOR_INDEX
#undef TEXT_FILL_COLOR_SHIFT
#undef TEXT_FILL_COLOR_MASK

#define TEXT_INDENT_INDEX 4
#define TEXT_INDENT_SHIFT 0
#define TEXT_INDENT_MASK 0x3f

static inline css_error set_text_indent(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[TEXT_INDENT_INDEX];

	/* 6bits: uuuuut : unit | type */
	*bits = (*bits & ~TEXT_INDENT_MASK) | ((((uint32_t)type & 0x1) | (unit
			<< 1)) << TEXT_INDENT_SHIFT);

	style->i.text_indent = length;

	return CSS_OK;
}
#undef TEXT_INDENT_INDEX
#undef TEXT_INDENT_SHIFT
#undef TEXT_INDENT_MASK

#define TEXT_INDENT_LINES_INDEX 15
#define TEXT_INDENT_LINES_SHIFT 0
#define TEXT_INDENT_LINES_MASK 0x1

static inline css_error set_text_indent_lines(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_INDENT_LINES_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_INDENT_LINES_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_INDENT_LINES_SHIFT);

	lwc_string *old_string = style->i.text_indent_lines;

	if (string != NULL) {
		style->i.text_indent_lines = lwc_string_ref(string);
	} else {
		style->i.text_indent_lines = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_INDENT_LINES_INDEX
#undef TEXT_INDENT_LINES_SHIFT
#undef TEXT_INDENT_LINES_MASK

#define TEXT_JUSTIFY_INDEX 15
#define TEXT_JUSTIFY_SHIFT 1
#define TEXT_JUSTIFY_MASK 0x2

static inline css_error set_text_justify(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_JUSTIFY_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_JUSTIFY_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_JUSTIFY_SHIFT);

	lwc_string *old_string = style->i.text_justify;

	if (string != NULL) {
		style->i.text_justify = lwc_string_ref(string);
	} else {
		style->i.text_justify = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_JUSTIFY_INDEX
#undef TEXT_JUSTIFY_SHIFT
#undef TEXT_JUSTIFY_MASK

#define TEXT_ORIENTATION_INDEX 15
#define TEXT_ORIENTATION_SHIFT 2
#define TEXT_ORIENTATION_MASK 0x4

static inline css_error set_text_orientation(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_ORIENTATION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_ORIENTATION_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_ORIENTATION_SHIFT);

	lwc_string *old_string = style->i.text_orientation;

	if (string != NULL) {
		style->i.text_orientation = lwc_string_ref(string);
	} else {
		style->i.text_orientation = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_ORIENTATION_INDEX
#undef TEXT_ORIENTATION_SHIFT
#undef TEXT_ORIENTATION_MASK

#define TEXT_OVERFLOW_INDEX 15
#define TEXT_OVERFLOW_SHIFT 3
#define TEXT_OVERFLOW_MASK 0x8

static inline css_error set_text_overflow(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_OVERFLOW_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_OVERFLOW_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_OVERFLOW_SHIFT);

	lwc_string *old_string = style->i.text_overflow;

	if (string != NULL) {
		style->i.text_overflow = lwc_string_ref(string);
	} else {
		style->i.text_overflow = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_OVERFLOW_INDEX
#undef TEXT_OVERFLOW_SHIFT
#undef TEXT_OVERFLOW_MASK

#define TEXT_SHADOW_INDEX 15
#define TEXT_SHADOW_SHIFT 4
#define TEXT_SHADOW_MASK 0x10

static inline css_error set_text_shadow(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_SHADOW_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_SHADOW_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_SHADOW_SHIFT);

	lwc_string *old_string = style->i.text_shadow;

	if (string != NULL) {
		style->i.text_shadow = lwc_string_ref(string);
	} else {
		style->i.text_shadow = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_SHADOW_INDEX
#undef TEXT_SHADOW_SHIFT
#undef TEXT_SHADOW_MASK

#define TEXT_TRANSFORM_INDEX 13
#define TEXT_TRANSFORM_SHIFT 15
#define TEXT_TRANSFORM_MASK 0xf8000

static inline css_error set_text_transform(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[TEXT_TRANSFORM_INDEX];

	/* 5bits: ttttt : type */
	*bits = (*bits & ~TEXT_TRANSFORM_MASK) | (((uint32_t)type & 0x1f) <<
			TEXT_TRANSFORM_SHIFT);

	return CSS_OK;
}
#undef TEXT_TRANSFORM_INDEX
#undef TEXT_TRANSFORM_SHIFT
#undef TEXT_TRANSFORM_MASK

#define TEXT_UNDERLINE_OFFSET_INDEX 15
#define TEXT_UNDERLINE_OFFSET_SHIFT 5
#define TEXT_UNDERLINE_OFFSET_MASK 0x20

static inline css_error set_text_underline_offset(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_UNDERLINE_OFFSET_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_UNDERLINE_OFFSET_MASK) | (((uint32_t)type & 0x1)
			<< TEXT_UNDERLINE_OFFSET_SHIFT);

	lwc_string *old_string = style->i.text_underline_offset;

	if (string != NULL) {
		style->i.text_underline_offset = lwc_string_ref(string);
	} else {
		style->i.text_underline_offset = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_UNDERLINE_OFFSET_INDEX
#undef TEXT_UNDERLINE_OFFSET_SHIFT
#undef TEXT_UNDERLINE_OFFSET_MASK

#define TEXT_UNDERLINE_POSITION_INDEX 15
#define TEXT_UNDERLINE_POSITION_SHIFT 6
#define TEXT_UNDERLINE_POSITION_MASK 0x40

static inline css_error set_text_underline_position(css_computed_style *style,
		uint8_t type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_UNDERLINE_POSITION_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_UNDERLINE_POSITION_MASK) | (((uint32_t)type &
			0x1) << TEXT_UNDERLINE_POSITION_SHIFT);

	lwc_string *old_string = style->i.text_underline_position;

	if (string != NULL) {
		style->i.text_underline_position = lwc_string_ref(string);
	} else {
		style->i.text_underline_position = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_UNDERLINE_POSITION_INDEX
#undef TEXT_UNDERLINE_POSITION_SHIFT
#undef TEXT_UNDERLINE_POSITION_MASK

#define TEXT_WRAP_MODE_INDEX 10
#define TEXT_WRAP_MODE_SHIFT 0
#define TEXT_WRAP_MODE_MASK 0x3

static inline css_error set_text_wrap_mode(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[TEXT_WRAP_MODE_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~TEXT_WRAP_MODE_MASK) | (((uint32_t)type & 0x3) <<
			TEXT_WRAP_MODE_SHIFT);

	return CSS_OK;
}
#undef TEXT_WRAP_MODE_INDEX
#undef TEXT_WRAP_MODE_SHIFT
#undef TEXT_WRAP_MODE_MASK

#define TEXT_WRAP_STYLE_INDEX 15
#define TEXT_WRAP_STYLE_SHIFT 7
#define TEXT_WRAP_STYLE_MASK 0x80

static inline css_error set_text_wrap_style(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TEXT_WRAP_STYLE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TEXT_WRAP_STYLE_MASK) | (((uint32_t)type & 0x1) <<
			TEXT_WRAP_STYLE_SHIFT);

	lwc_string *old_string = style->i.text_wrap_style;

	if (string != NULL) {
		style->i.text_wrap_style = lwc_string_ref(string);
	} else {
		style->i.text_wrap_style = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TEXT_WRAP_STYLE_INDEX
#undef TEXT_WRAP_STYLE_SHIFT
#undef TEXT_WRAP_STYLE_MASK

#define TOP_INDEX 7
#define TOP_SHIFT 17
#define TOP_MASK 0xfe0000

static inline css_error set_top(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[TOP_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~TOP_MASK) | ((((uint32_t)type & 0x3) | (unit << 2))
			<< TOP_SHIFT);

	style->i.top = length;

	return CSS_OK;
}
#undef TOP_INDEX
#undef TOP_SHIFT
#undef TOP_MASK

#define TRANSFORM_INDEX 15
#define TRANSFORM_SHIFT 8
#define TRANSFORM_MASK 0x100

static inline css_error set_transform(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TRANSFORM_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TRANSFORM_MASK) | (((uint32_t)type & 0x1) <<
			TRANSFORM_SHIFT);

	lwc_string *old_string = style->i.transform;

	if (string != NULL) {
		style->i.transform = lwc_string_ref(string);
	} else {
		style->i.transform = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TRANSFORM_INDEX
#undef TRANSFORM_SHIFT
#undef TRANSFORM_MASK

#define TRANSFORM_BOX_INDEX 15
#define TRANSFORM_BOX_SHIFT 9
#define TRANSFORM_BOX_MASK 0x200

static inline css_error set_transform_box(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TRANSFORM_BOX_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TRANSFORM_BOX_MASK) | (((uint32_t)type & 0x1) <<
			TRANSFORM_BOX_SHIFT);

	lwc_string *old_string = style->i.transform_box;

	if (string != NULL) {
		style->i.transform_box = lwc_string_ref(string);
	} else {
		style->i.transform_box = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TRANSFORM_BOX_INDEX
#undef TRANSFORM_BOX_SHIFT
#undef TRANSFORM_BOX_MASK

#define TRANSFORM_ORIGIN_INDEX 15
#define TRANSFORM_ORIGIN_SHIFT 10
#define TRANSFORM_ORIGIN_MASK 0x400

static inline css_error set_transform_origin(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TRANSFORM_ORIGIN_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TRANSFORM_ORIGIN_MASK) | (((uint32_t)type & 0x1) <<
			TRANSFORM_ORIGIN_SHIFT);

	lwc_string *old_string = style->i.transform_origin;

	if (string != NULL) {
		style->i.transform_origin = lwc_string_ref(string);
	} else {
		style->i.transform_origin = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TRANSFORM_ORIGIN_INDEX
#undef TRANSFORM_ORIGIN_SHIFT
#undef TRANSFORM_ORIGIN_MASK

#define TRANSFORM_STYLE_INDEX 15
#define TRANSFORM_STYLE_SHIFT 11
#define TRANSFORM_STYLE_MASK 0x800

static inline css_error set_transform_style(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TRANSFORM_STYLE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TRANSFORM_STYLE_MASK) | (((uint32_t)type & 0x1) <<
			TRANSFORM_STYLE_SHIFT);

	lwc_string *old_string = style->i.transform_style;

	if (string != NULL) {
		style->i.transform_style = lwc_string_ref(string);
	} else {
		style->i.transform_style = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TRANSFORM_STYLE_INDEX
#undef TRANSFORM_STYLE_SHIFT
#undef TRANSFORM_STYLE_MASK

#define TRANSLATE_INDEX 15
#define TRANSLATE_SHIFT 12
#define TRANSLATE_MASK 0x1000

static inline css_error set_translate(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[TRANSLATE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~TRANSLATE_MASK) | (((uint32_t)type & 0x1) <<
			TRANSLATE_SHIFT);

	lwc_string *old_string = style->i.translate;

	if (string != NULL) {
		style->i.translate = lwc_string_ref(string);
	} else {
		style->i.translate = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef TRANSLATE_INDEX
#undef TRANSLATE_SHIFT
#undef TRANSLATE_MASK

#define UNICODE_BIDI_INDEX 10
#define UNICODE_BIDI_SHIFT 29
#define UNICODE_BIDI_MASK 0xe0000000

static inline css_error set_unicode_bidi(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[UNICODE_BIDI_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~UNICODE_BIDI_MASK) | (((uint32_t)type & 0x7) <<
			UNICODE_BIDI_SHIFT);

	return CSS_OK;
}
#undef UNICODE_BIDI_INDEX
#undef UNICODE_BIDI_SHIFT
#undef UNICODE_BIDI_MASK

#define USER_SELECT_INDEX 15
#define USER_SELECT_SHIFT 13
#define USER_SELECT_MASK 0x2000

static inline css_error set_user_select(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[USER_SELECT_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~USER_SELECT_MASK) | (((uint32_t)type & 0x1) <<
			USER_SELECT_SHIFT);

	lwc_string *old_string = style->i.user_select;

	if (string != NULL) {
		style->i.user_select = lwc_string_ref(string);
	} else {
		style->i.user_select = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef USER_SELECT_INDEX
#undef USER_SELECT_SHIFT
#undef USER_SELECT_MASK

#define VERTICAL_ALIGN_INDEX 12
#define VERTICAL_ALIGN_SHIFT 1
#define VERTICAL_ALIGN_MASK 0x3fe

static inline css_error set_vertical_align(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[VERTICAL_ALIGN_INDEX];

	/* 9bits: uuuuutttt : unit | type */
	*bits = (*bits & ~VERTICAL_ALIGN_MASK) | ((((uint32_t)type & 0xf) | (
			unit << 4)) << VERTICAL_ALIGN_SHIFT);

	style->i.vertical_align = length;

	return CSS_OK;
}
#undef VERTICAL_ALIGN_INDEX
#undef VERTICAL_ALIGN_SHIFT
#undef VERTICAL_ALIGN_MASK

#define VISIBILITY_INDEX 9
#define VISIBILITY_SHIFT 0
#define VISIBILITY_MASK 0x3

static inline css_error set_visibility(css_computed_style *style, uint8_t type)
{
	uint32_t *bits = &style->i.bits[VISIBILITY_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~VISIBILITY_MASK) | (((uint32_t)type & 0x3) <<
			VISIBILITY_SHIFT);

	return CSS_OK;
}
#undef VISIBILITY_INDEX
#undef VISIBILITY_SHIFT
#undef VISIBILITY_MASK

#define WHITE_SPACE_COLLAPSE_INDEX 14
#define WHITE_SPACE_COLLAPSE_SHIFT 1
#define WHITE_SPACE_COLLAPSE_MASK 0xe

static inline css_error set_white_space_collapse(css_computed_style *style,
		uint8_t type)
{
	uint32_t *bits = &style->i.bits[WHITE_SPACE_COLLAPSE_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~WHITE_SPACE_COLLAPSE_MASK) | (((uint32_t)type & 0x7)
			<< WHITE_SPACE_COLLAPSE_SHIFT);

	return CSS_OK;
}
#undef WHITE_SPACE_COLLAPSE_INDEX
#undef WHITE_SPACE_COLLAPSE_SHIFT
#undef WHITE_SPACE_COLLAPSE_MASK

#define WIDOWS_INDEX 14
#define WIDOWS_SHIFT 0
#define WIDOWS_MASK 0x1

static inline css_error set_widows(css_computed_style *style, uint8_t type,
		int32_t integer)
{
	uint32_t *bits = &style->i.bits[WIDOWS_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~WIDOWS_MASK) | (((uint32_t)type & 0x1) <<
			WIDOWS_SHIFT);

	style->i.widows = integer;

	return CSS_OK;
}
#undef WIDOWS_INDEX
#undef WIDOWS_SHIFT
#undef WIDOWS_MASK

#define WIDTH_INDEX 3
#define WIDTH_SHIFT 15
#define WIDTH_MASK 0x7f8000

static inline css_error set_width(css_computed_style *style, uint8_t type,
		css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[WIDTH_INDEX];

	/* 8bits: uuuuuttt : unit | type */
	*bits = (*bits & ~WIDTH_MASK) | ((((uint32_t)type & 0x7) | (unit << 3))
			<< WIDTH_SHIFT);

	style->i.width = length;

	return CSS_OK;
}
#undef WIDTH_INDEX
#undef WIDTH_SHIFT
#undef WIDTH_MASK

#define WILL_CHANGE_INDEX 13
#define WILL_CHANGE_SHIFT 0
#define WILL_CHANGE_MASK 0x1

static inline css_error set_will_change(css_computed_style *style, uint8_t
		type, lwc_string *string)
{
	uint32_t *bits = &style->i.bits[WILL_CHANGE_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~WILL_CHANGE_MASK) | (((uint32_t)type & 0x1) <<
			WILL_CHANGE_SHIFT);

	lwc_string *old_string = style->i.will_change;

	if (string != NULL) {
		style->i.will_change = lwc_string_ref(string);
	} else {
		style->i.will_change = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef WILL_CHANGE_INDEX
#undef WILL_CHANGE_SHIFT
#undef WILL_CHANGE_MASK

#define WORD_BREAK_INDEX 12
#define WORD_BREAK_SHIFT 0
#define WORD_BREAK_MASK 0x1

static inline css_error set_word_break(css_computed_style *style, uint8_t type,
		lwc_string *string)
{
	uint32_t *bits = &style->i.bits[WORD_BREAK_INDEX];

	/* 1bit: t : type */
	*bits = (*bits & ~WORD_BREAK_MASK) | (((uint32_t)type & 0x1) <<
			WORD_BREAK_SHIFT);

	lwc_string *old_string = style->i.word_break;

	if (string != NULL) {
		style->i.word_break = lwc_string_ref(string);
	} else {
		style->i.word_break = NULL;
	}

	lwc_string_unref(old_string);

	return CSS_OK;
}
#undef WORD_BREAK_INDEX
#undef WORD_BREAK_SHIFT
#undef WORD_BREAK_MASK

#define WORD_SPACING_INDEX 3
#define WORD_SPACING_SHIFT 0
#define WORD_SPACING_MASK 0x7f

static inline css_error set_word_spacing(css_computed_style *style, uint8_t
		type, css_fixed length, css_unit unit)
{
	uint32_t *bits = &style->i.bits[WORD_SPACING_INDEX];

	/* 7bits: uuuuutt : unit | type */
	*bits = (*bits & ~WORD_SPACING_MASK) | ((((uint32_t)type & 0x3) | (unit
			<< 2)) << WORD_SPACING_SHIFT);

	style->i.word_spacing = length;

	return CSS_OK;
}
#undef WORD_SPACING_INDEX
#undef WORD_SPACING_SHIFT
#undef WORD_SPACING_MASK

#define WRITING_MODE_INDEX 7
#define WRITING_MODE_SHIFT 0
#define WRITING_MODE_MASK 0x7

static inline css_error set_writing_mode(css_computed_style *style, uint8_t
		type)
{
	uint32_t *bits = &style->i.bits[WRITING_MODE_INDEX];

	/* 3bits: ttt : type */
	*bits = (*bits & ~WRITING_MODE_MASK) | (((uint32_t)type & 0x7) <<
			WRITING_MODE_SHIFT);

	return CSS_OK;
}
#undef WRITING_MODE_INDEX
#undef WRITING_MODE_SHIFT
#undef WRITING_MODE_MASK

#define Z_INDEX_INDEX 8
#define Z_INDEX_SHIFT 0
#define Z_INDEX_MASK 0x3

static inline css_error set_z_index(css_computed_style *style, uint8_t type,
		int32_t integer)
{
	uint32_t *bits = &style->i.bits[Z_INDEX_INDEX];

	/* 2bits: tt : type */
	*bits = (*bits & ~Z_INDEX_MASK) | (((uint32_t)type & 0x3) <<
			Z_INDEX_SHIFT);

	style->i.z_index = integer;

	return CSS_OK;
}
#undef Z_INDEX_INDEX
#undef Z_INDEX_SHIFT
#undef Z_INDEX_MASK

#endif
