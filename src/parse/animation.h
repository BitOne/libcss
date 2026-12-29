/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/** \file
 * Values of the animation-* and transition-* properties.
 *
 * These properties are kept as text in a set that is not inherited, so that
 * styles without them stay as small as before.
 */

#ifndef css_parse_animation_h_
#define css_parse_animation_h_

#include <stdbool.h>
#include <stddef.h>

#include <libwapcaplet/libwapcaplet.h>
#include <libcss/errors.h>

struct css_variables;

/** Receiver of the longhands of a declaration */
typedef css_error (*css__animation_cb)(void *pw, const char *name,
		const char *value);

const char *css__animation_property(const char *name, size_t len);
css_error css__animation_expand(const char *property, const char *text,
		size_t len, css__animation_cb cb, void *pw);
css_error css__animation_defer(const char *property, const char *text,
		size_t len, css__animation_cb cb, void *pw);
lwc_string *css__animation_compute(lwc_string *name, lwc_string *value,
		const struct css_variables *vars,
		const struct css_variables *parent);

#endif
