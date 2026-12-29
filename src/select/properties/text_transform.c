/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "select/propset.h"
#include "select/propget.h"
#include "utils/utils.h"

#include "select/properties/properties.h"
#include "select/properties/helpers.h"

css_error css__cascade_text_transform(uint32_t opv, css_style *style,
		css_select_state *state)
{
	uint16_t value = CSS_TEXT_TRANSFORM_INHERIT;

	UNUSED(style);

	if (hasFlagValue(opv) == false) {
		value = getValue(opv);
		if ((value & TEXT_TRANSFORM_CASE) == 0)
			value |= CSS_TEXT_TRANSFORM_NONE;
	}

	if (css__outranks_existing(getOpcode(opv), isImportant(opv), state,
			getFlagValue(opv))) {
		return set_text_transform(state->computed, value);
	}

	return CSS_OK;
}

css_error css__set_text_transform_from_hint(const css_hint *hint,
		css_computed_style *style)
{
	return set_text_transform(style, hint->status);
}

css_error css__initial_text_transform(css_select_state *state)
{
	return set_text_transform(state->computed, CSS_TEXT_TRANSFORM_NONE);
}

css_error css__copy_text_transform(
		const css_computed_style *from,
		css_computed_style *to)
{
	if (from == to) {
		return CSS_OK;
	}

	return set_text_transform(to, get_text_transform(from));
}

css_error css__compose_text_transform(const css_computed_style *parent,
		const css_computed_style *child,
		css_computed_style *result)
{
	uint8_t type = get_text_transform(child);

	return css__copy_text_transform(
			type == CSS_TEXT_TRANSFORM_INHERIT ? parent : child,
			result);
}

