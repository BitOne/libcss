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

css_error css__cascade_white_space_collapse(uint32_t opv, css_style *style,
		css_select_state *state)
{
	uint16_t value = CSS_WHITE_SPACE_COLLAPSE_INHERIT;

	UNUSED(style);

	if (hasFlagValue(opv) == false)
		value = getValue(opv) + CSS_WHITE_SPACE_COLLAPSE_COLLAPSE;

	if (css__outranks_existing(getOpcode(opv), isImportant(opv), state,
			getFlagValue(opv))) {
		return set_white_space_collapse(state->computed, value);
	}

	return CSS_OK;
}

css_error css__set_white_space_collapse_from_hint(const css_hint *hint,
		css_computed_style *style)
{
	return set_white_space_collapse(style, hint->status);
}

css_error css__initial_white_space_collapse(css_select_state *state)
{
	return set_white_space_collapse(state->computed,
			CSS_WHITE_SPACE_COLLAPSE_COLLAPSE);
}

css_error css__copy_white_space_collapse(
		const css_computed_style *from,
		css_computed_style *to)
{
	if (from == to) {
		return CSS_OK;
	}

	return set_white_space_collapse(to, get_white_space_collapse(from));
}

css_error css__compose_white_space_collapse(const css_computed_style *parent,
		const css_computed_style *child,
		css_computed_style *result)
{
	uint8_t type = get_white_space_collapse(child);

	return css__copy_white_space_collapse(
			type == CSS_WHITE_SPACE_COLLAPSE_INHERIT ? parent : child,
			result);
}

css_error css__cascade_text_wrap_mode(uint32_t opv, css_style *style,
		css_select_state *state)
{
	uint16_t value = CSS_TEXT_WRAP_MODE_INHERIT;

	UNUSED(style);

	if (hasFlagValue(opv) == false)
		value = getValue(opv) + CSS_TEXT_WRAP_MODE_WRAP;

	if (css__outranks_existing(getOpcode(opv), isImportant(opv), state,
			getFlagValue(opv))) {
		return set_text_wrap_mode(state->computed, value);
	}

	return CSS_OK;
}

css_error css__set_text_wrap_mode_from_hint(const css_hint *hint,
		css_computed_style *style)
{
	return set_text_wrap_mode(style, hint->status);
}

css_error css__initial_text_wrap_mode(css_select_state *state)
{
	return set_text_wrap_mode(state->computed,
			CSS_TEXT_WRAP_MODE_WRAP);
}

css_error css__copy_text_wrap_mode(
		const css_computed_style *from,
		css_computed_style *to)
{
	if (from == to) {
		return CSS_OK;
	}

	return set_text_wrap_mode(to, get_text_wrap_mode(from));
}

css_error css__compose_text_wrap_mode(const css_computed_style *parent,
		const css_computed_style *child,
		css_computed_style *result)
{
	uint8_t type = get_text_wrap_mode(child);

	return css__copy_text_wrap_mode(
			type == CSS_TEXT_WRAP_MODE_INHERIT ? parent : child,
			result);
}
