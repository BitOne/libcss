/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Properties of SVG.
 *
 * They are kept as text, with the custom properties of an element.
 */

#ifndef css_parse_svg_h_
#define css_parse_svg_h_

#include <stdbool.h>
#include <stddef.h>
#include <libwapcaplet/libwapcaplet.h>

struct css_language;

/** Find a property of SVG by its name in any case, -1 if it is not one. */
int css__svg_find(lwc_string *name);

/** Get the name of a property, with a reference, or NULL without memory. */
lwc_string *css__svg_name(int property);

/**
 * Test if a value is right for a property.
 *
 * \param c         Parsing context for the names of colours, or NULL to take
 *                  every word as a colour
 * \param property  Property
 * \param value     Text without spaces around it
 * \param len       Length of the text
 */
bool css__svg_check(struct css_language *c, int property, const char *value,
		size_t len);

/** Test if the children of an element do not inherit a property. */
bool css__svg_is_local(lwc_string *name);

#endif
