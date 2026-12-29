/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#ifndef css_css__parse_important_h_
#define css_css__parse_important_h_

#include "stylesheet.h"
#include "parse/language.h"

css_error css__parse_important(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		uint8_t *result);

void css__add_style_flag(css_style *style, uint8_t flag);

#endif
