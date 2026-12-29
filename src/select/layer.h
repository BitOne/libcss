/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_select_layer_h_
#define css_select_layer_h_

#include <libcss/errors.h>
#include <libcss/select.h>

#include "select/strings.h"
#include "stylesheet.h"

/** What is needed to give the cascade layers their order */
typedef struct css_layer_scan {
	const css_unit_ctx *unit_ctx;	/**< Unit conversion context */
	const css_media *media;		/**< Active media */
	const css_select_strings *str;	/**< Names used in media queries */
	struct css_layer *layers;	/**< Layers found, the first is the
					 * place outside of all layers */
	uint32_t count;			/**< Number of layers */
	uint32_t next;			/**< Next place to give */
	css_error error;		/**< Error so far */
} css_layer_scan;

/**
 * Find the layers of a sheet and of the sheets it imports.
 *
 * \param scan   The state, with all zero in layers and count at the start
 * \param sheet  The sheet
 */
void css__layers_find(css_layer_scan *scan, css_stylesheet *sheet);

/**
 * Give all layers that were found their place.
 *
 * \param scan  The state
 */
void css__layers_order(css_layer_scan *scan);

/**
 * Note the places in the rules of a sheet, after css__layers_order().
 *
 * \param scan   The state
 * \param sheet  The sheet
 */
void css__layers_note(css_layer_scan *scan, css_stylesheet *sheet);

/** Free the state. */
void css__layers_done(css_layer_scan *scan);

#endif
