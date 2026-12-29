/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Properties that align items and tracks.
 */

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "select/propset.h"
#include "select/propget.h"
#include "utils/utils.h"

#include "select/properties/properties.h"
#include "select/properties/helpers.h"

#define ALIGNMENT(name, initial)					\
css_error css__cascade_##name(uint32_t opv, css_style *style,		\
		css_select_state *state)				\
{									\
	UNUSED(style);							\
	if (css__outranks_existing(getOpcode(opv), isImportant(opv),	\
			state, getFlagValue(opv)))			\
		return set_##name(state->computed, hasFlagValue(opv) ?	\
				0 : getValue(opv) + 1);			\
	return CSS_OK;							\
}									\
									\
css_error css__set_##name##_from_hint(const css_hint *hint,		\
		css_computed_style *style)				\
{									\
	return set_##name(style, hint->status);				\
}									\
									\
css_error css__initial_##name(css_select_state *state)			\
{									\
	return set_##name(state->computed, initial);			\
}									\
									\
css_error css__copy_##name(const css_computed_style *from,		\
		css_computed_style *to)					\
{									\
	if (from == to)							\
		return CSS_OK;						\
	return set_##name(to, get_##name(from));			\
}									\
									\
css_error css__compose_##name(const css_computed_style *parent,		\
		const css_computed_style *child,			\
		css_computed_style *result)				\
{									\
	return css__copy_##name(get_##name(child) == 0 ? parent : child,\
			result);					\
}

ALIGNMENT(align_content, CSS_ALIGN_CONTENT_NORMAL)
ALIGNMENT(align_items, CSS_ALIGN_ITEMS_NORMAL)
ALIGNMENT(align_self, CSS_ALIGN_SELF_AUTO)
ALIGNMENT(justify_content, CSS_JUSTIFY_CONTENT_NORMAL)
ALIGNMENT(justify_items, CSS_ALIGN_ITEMS_NORMAL)
ALIGNMENT(justify_self, CSS_ALIGN_SELF_AUTO)
