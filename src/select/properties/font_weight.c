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

/** Keep a weight in the range that is allowed. */
static css_fixed clamp_weight(css_fixed weight)
{
	return weight < INTTOFIX(1) ? INTTOFIX(1) : weight > INTTOFIX(1000) ?
			INTTOFIX(1000) : weight;
}

css_error css__cascade_font_weight(uint32_t opv, css_style *style,
		css_select_state *state)
{
	uint16_t value = CSS_FONT_WEIGHT_INHERIT;
	css_fixed weight = 0;

	if (hasFlagValue(opv) == false) {
		value = CSS_FONT_WEIGHT_SET;
		switch (getValue(opv)) {
		case FONT_WEIGHT_NORMAL:
			weight = INTTOFIX(400);
			break;
		case FONT_WEIGHT_BOLD:
			weight = INTTOFIX(700);
			break;
		case FONT_WEIGHT_BOLDER:
			value = CSS_FONT_WEIGHT_BOLDER;
			break;
		case FONT_WEIGHT_LIGHTER:
			value = CSS_FONT_WEIGHT_LIGHTER;
			break;
		case FONT_WEIGHT_SET:
			weight = *((css_fixed *) style->bytecode);
			advance_bytecode(style, sizeof(weight));
			break;
		case FONT_WEIGHT_CALC:
			weight = clamp_weight(css__read_calc_number(style));
			break;
		}
	}

	if (css__outranks_existing(getOpcode(opv), isImportant(opv), state,
			getFlagValue(opv))) {
		return set_font_weight(state->computed, value, weight);
	}

	return CSS_OK;
}

css_error css__set_font_weight_from_hint(const css_hint *hint,
		css_computed_style *style)
{
	return set_font_weight(style, hint->status, hint->data.fixed);
}

css_error css__initial_font_weight(css_select_state *state)
{
	return set_font_weight(state->computed, CSS_FONT_WEIGHT_SET,
			INTTOFIX(400));
}

css_error css__copy_font_weight(
		const css_computed_style *from,
		css_computed_style *to)
{
	css_fixed weight = 0;
	uint8_t type;

	if (from == to) {
		return CSS_OK;
	}

	type = get_font_weight(from, &weight);
	return set_font_weight(to, type, weight);
}

/** Work out the weight that bolder and lighter mean for a parent weight. */
static css_fixed relative_weight(css_fixed parent, bool bolder)
{
	if (bolder)
		return parent < INTTOFIX(350) ? INTTOFIX(400) :
				parent < INTTOFIX(550) ? INTTOFIX(700) :
				parent < INTTOFIX(900) ? INTTOFIX(900) :
				parent;
	return parent < INTTOFIX(100) ? parent : parent < INTTOFIX(550) ?
			INTTOFIX(100) : parent < INTTOFIX(750) ?
			INTTOFIX(400) : INTTOFIX(700);
}

css_error css__compose_font_weight(const css_computed_style *parent,
		const css_computed_style *child,
		css_computed_style *result)
{
	css_fixed weight = INTTOFIX(400);
	uint8_t type = get_font_weight(child, &weight);

	if (type == CSS_FONT_WEIGHT_BOLDER ||
			type == CSS_FONT_WEIGHT_LIGHTER) {
		get_font_weight(parent, &weight);
		return set_font_weight(result, CSS_FONT_WEIGHT_SET,
				relative_weight(weight,
				type == CSS_FONT_WEIGHT_BOLDER));
	}

	return css__copy_font_weight(
			type == CSS_FONT_WEIGHT_INHERIT ? parent : child,
			result);
}

