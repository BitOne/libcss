/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2011 Things Made Out Of Other Things Ltd.
 * Written by James Montgomerie <jamie@th.ingsmadeoutofotherthin.gs>
 */

#ifndef libcss_font_face_h_
#define libcss_font_face_h_

#ifdef __cplusplus
extern "C"
{
#endif

#include <libwapcaplet/libwapcaplet.h>

#include <libcss/errors.h>
#include <libcss/functypes.h>
#include <libcss/properties.h>
#include <libcss/types.h>

typedef enum css_font_face_format {
	CSS_FONT_FACE_FORMAT_UNSPECIFIED 	= 0x00,

	CSS_FONT_FACE_FORMAT_WOFF		= 0x01,
		/* WOFF (Web Open Font Format); .woff */
	CSS_FONT_FACE_FORMAT_OPENTYPE		= 0x02,
		/* TrueType or OpenType; .ttf, .otf */
	CSS_FONT_FACE_FORMAT_EMBEDDED_OPENTYPE 	= 0x04,
		/* Embedded OpenType; .eot */
	CSS_FONT_FACE_FORMAT_SVG		= 0x08,
		/* SVG Font; .svg, .svgz */

	CSS_FONT_FACE_FORMAT_UNKNOWN 		= 0x10,
		/* Format specified, but not recognised */

	/* We don't define CSS_FONT_FACE_SRC_FORMAT_TRUETYPE as might be
	 * expected, because the CSS3 specification
	 *  (http://www.w3.org/TR/css3-fonts/, §4.3) says:
	 *	"Given the overlap in common usage between TrueType and
	 *	 OpenType, the format hints "truetype" and "opentype" must be
	 *	 considered as synonymous"
	 * so we compute a hint of 'truetype' to css_font_face_format_opentype.
	 */
} css_font_face_format;

typedef enum css_font_face_location_type {
	CSS_FONT_FACE_LOCATION_TYPE_UNSPECIFIED	= 0,
	CSS_FONT_FACE_LOCATION_TYPE_LOCAL	= 1,
	CSS_FONT_FACE_LOCATION_TYPE_URI		= 2,
} css_font_face_location_type;


css_error css_font_face_get_font_family(
		const css_font_face *font_face,
		lwc_string **font_family);

css_error css_font_face_count_srcs(const css_font_face *font_face,
		uint32_t *count);
css_error css_font_face_get_src(const css_font_face *font_face, uint32_t index,
		const css_font_face_src **src);

css_error css_font_face_src_get_location(const css_font_face_src *src,
		lwc_string **location);

css_font_face_location_type css_font_face_src_location_type(
		const css_font_face_src *src);
css_font_face_format css_font_face_src_format(const css_font_face_src *src);

uint8_t css_font_face_font_style(const css_font_face *font_face);

/** What a font face says about its font. */
typedef struct css_font_face_details {
	css_fixed weights[2];	/**< Smallest and largest weight */
	css_fixed widths[2];	/**< Smallest and largest width in percent */
	css_fixed angles[2];	/**< Smallest and largest angle if oblique */
	css_fixed size_adjust;	/**< Size of the letters in percent */
	css_fixed ascent;	/**< Ascent in percent, or less than 0 */
	css_fixed descent;	/**< Descent in percent, or less than 0 */
	css_fixed line_gap;	/**< Line gap in percent, or less than 0 */
	bool weights_set;	/**< The weights are not the initial ones */
	bool widths_set;	/**< The widths are not the initial ones */
	bool slant_set;		/**< The slant is not the initial one */
	lwc_string *features;	/**< Feature settings, or NULL */
	lwc_string *axes;	/**< Variation settings, or NULL */
	lwc_string *language;	/**< Language override, or NULL */
} css_font_face_details;

/** Get what a font face says about its font. */
const css_font_face_details *css_font_face_get_details(
		const css_font_face *font_face);

/**
 * Get the characters that a font is for.
 *
 * \param font_face  The font-face
 * \param count      Updated to the number of ranges
 * \return the first and last character of each range, or NULL for all
 */
const uint32_t *css_font_face_ranges(const css_font_face *font_face,
		uint32_t *count);

#ifdef __cplusplus
}
#endif

#endif
