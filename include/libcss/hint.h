/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#ifndef libcss_hint_h_
#define libcss_hint_h_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>

#include <libwapcaplet/libwapcaplet.h>

#include <libcss/computed.h>
#include <libcss/errors.h>
#include <libcss/functypes.h>
#include <libcss/types.h>

/**
 * Length object for use in presentational hints
 */
typedef struct css_hint_length {
	css_fixed value;
	css_unit unit;
} css_hint_length;

/**
 * Presentational hints
 */
typedef struct css_hint {
	/* Ownership of all data is passed to libcss */
	union {
		css_computed_clip_rect *clip;
		css_color color;
		css_computed_content_item *content;
		css_computed_counter *counter;
		css_fixed fixed;
		int32_t integer;
		css_hint_length length;
		struct {
			css_hint_length h;
			css_hint_length v;
		} position;
		lwc_string *string;
		lwc_string **strings;
		struct {
			lwc_string *name;
			lwc_string *value;
		} text;
	} data;

	uint32_t prop;		/**< Property index */
	uint8_t status;		/**< Property value */
} css_hint;

/** Value of prop for a hint about a property of SVG, which is kept as text */
#define CSS_HINT_TEXT 0xffff

/**
 * Make a hint for a property of SVG.
 *
 * \param hint      Hint to set
 * \param name      Name of the property
 * \param name_len  Length of the name
 * \param value     Value of the property
 * \param len       Length of the value
 * \return false if there is no such property or if the value is wrong
 */
bool css_hint_set_svg(css_hint *hint, const char *name, size_t name_len,
		const char *value, size_t len);

#ifdef __cplusplus
}
#endif

#endif
