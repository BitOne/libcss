/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 *
 * Selection of the properties for drawing boxes that are kept as text.
 */

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "select/propset.h"
#include "select/propget.h"
#include "utils/utils.h"

#include "select/properties/properties.h"
#include "select/properties/helpers.h"

/** Define the functions of a property whose value is a text or nothing. */
#define TEXT_PROPERTY(name)						\
css_error css__cascade_##name(uint32_t opv, css_style *style,		\
		css_select_state *state)				\
{									\
	return css__cascade_uri_none(opv, style, state, set_##name);	\
}									\
css_error css__set_##name##_from_hint(const css_hint *hint,		\
		css_computed_style *style)				\
{									\
	return set_##name(style, hint->status, NULL);			\
}									\
css_error css__initial_##name(css_select_state *state)			\
{									\
	return set_##name(state->computed, CSS_BACKGROUND_IMAGE_NONE,	\
			NULL);						\
}									\
css_error css__copy_##name(const css_computed_style *from,		\
		css_computed_style *to)					\
{									\
	lwc_string *text;						\
	uint8_t type = get_##name(from, &text);				\
	return from == to ? CSS_OK : set_##name(to, type, text);	\
}									\
css_error css__compose_##name(const css_computed_style *parent,		\
		const css_computed_style *child,			\
		css_computed_style *result)				\
{									\
	lwc_string *text;						\
	uint8_t type = get_##name(child, &text);			\
	return css__copy_##name(type == CSS_BACKGROUND_IMAGE_INHERIT ?	\
			parent : child, result);			\
}

TEXT_PROPERTY(background_attachment)
TEXT_PROPERTY(background_size)
TEXT_PROPERTY(background_origin)
TEXT_PROPERTY(background_clip)
TEXT_PROPERTY(border_top_left_radius)
TEXT_PROPERTY(border_top_right_radius)
TEXT_PROPERTY(border_bottom_right_radius)
TEXT_PROPERTY(border_bottom_left_radius)
TEXT_PROPERTY(box_shadow)
TEXT_PROPERTY(background_images)
TEXT_PROPERTY(background_positions)
TEXT_PROPERTY(background_repeats)
