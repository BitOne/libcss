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

/* exported function documented in select/properties/helpers.h */
uint8_t css__to_list_style_type(uint32_t value)
{
	switch (value) {
	case LIST_STYLE_TYPE_DISC:
		return CSS_LIST_STYLE_TYPE_DISC;
	case LIST_STYLE_TYPE_CIRCLE:
		return CSS_LIST_STYLE_TYPE_CIRCLE;
	case LIST_STYLE_TYPE_SQUARE:
		return CSS_LIST_STYLE_TYPE_SQUARE;
	case LIST_STYLE_TYPE_DECIMAL:
		return CSS_LIST_STYLE_TYPE_DECIMAL;
	case LIST_STYLE_TYPE_DECIMAL_LEADING_ZERO:
		return CSS_LIST_STYLE_TYPE_DECIMAL_LEADING_ZERO;
	case LIST_STYLE_TYPE_LOWER_ROMAN:
		return CSS_LIST_STYLE_TYPE_LOWER_ROMAN;
	case LIST_STYLE_TYPE_UPPER_ROMAN:
		return CSS_LIST_STYLE_TYPE_UPPER_ROMAN;
	case LIST_STYLE_TYPE_LOWER_GREEK:
		return CSS_LIST_STYLE_TYPE_LOWER_GREEK;
	case LIST_STYLE_TYPE_LOWER_LATIN:
		return CSS_LIST_STYLE_TYPE_LOWER_LATIN;
	case LIST_STYLE_TYPE_UPPER_LATIN:
		return CSS_LIST_STYLE_TYPE_UPPER_LATIN;
	case LIST_STYLE_TYPE_ARMENIAN:
		return CSS_LIST_STYLE_TYPE_ARMENIAN;
	case LIST_STYLE_TYPE_GEORGIAN:
		return CSS_LIST_STYLE_TYPE_GEORGIAN;
	case LIST_STYLE_TYPE_LOWER_ALPHA:
		return CSS_LIST_STYLE_TYPE_LOWER_ALPHA;
	case LIST_STYLE_TYPE_UPPER_ALPHA:
		return CSS_LIST_STYLE_TYPE_UPPER_ALPHA;
	case LIST_STYLE_TYPE_NONE:
		return CSS_LIST_STYLE_TYPE_NONE;
	case LIST_STYLE_TYPE_BINARY:
		return CSS_LIST_STYLE_TYPE_BINARY;
	case LIST_STYLE_TYPE_OCTAL:
		return CSS_LIST_STYLE_TYPE_OCTAL;
	case LIST_STYLE_TYPE_LOWER_HEXADECIMAL:
		return CSS_LIST_STYLE_TYPE_LOWER_HEXADECIMAL;
	case LIST_STYLE_TYPE_UPPER_HEXADECIMAL:
		return CSS_LIST_STYLE_TYPE_UPPER_HEXADECIMAL;
	case LIST_STYLE_TYPE_ARABIC_INDIC:
		return CSS_LIST_STYLE_TYPE_ARABIC_INDIC;
	case LIST_STYLE_TYPE_LOWER_ARMENIAN:
		return CSS_LIST_STYLE_TYPE_LOWER_ARMENIAN;
	case LIST_STYLE_TYPE_UPPER_ARMENIAN:
		return CSS_LIST_STYLE_TYPE_UPPER_ARMENIAN;
	case LIST_STYLE_TYPE_BENGALI:
		return CSS_LIST_STYLE_TYPE_BENGALI;
	case LIST_STYLE_TYPE_CAMBODIAN:
		return CSS_LIST_STYLE_TYPE_CAMBODIAN;
	case LIST_STYLE_TYPE_KHMER:
		return CSS_LIST_STYLE_TYPE_KHMER;
	case LIST_STYLE_TYPE_CJK_DECIMAL:
		return CSS_LIST_STYLE_TYPE_CJK_DECIMAL;
	case LIST_STYLE_TYPE_DEVANAGARI:
		return CSS_LIST_STYLE_TYPE_DEVANAGARI;
	case LIST_STYLE_TYPE_GUJARATI:
		return CSS_LIST_STYLE_TYPE_GUJARATI;
	case LIST_STYLE_TYPE_GURMUKHI:
		return CSS_LIST_STYLE_TYPE_GURMUKHI;
	case LIST_STYLE_TYPE_HEBREW:
		return CSS_LIST_STYLE_TYPE_HEBREW;
	case LIST_STYLE_TYPE_KANNADA:
		return CSS_LIST_STYLE_TYPE_KANNADA;
	case LIST_STYLE_TYPE_LAO:
		return CSS_LIST_STYLE_TYPE_LAO;
	case LIST_STYLE_TYPE_MALAYALAM:
		return CSS_LIST_STYLE_TYPE_MALAYALAM;
	case LIST_STYLE_TYPE_MONGOLIAN:
		return CSS_LIST_STYLE_TYPE_MONGOLIAN;
	case LIST_STYLE_TYPE_MYANMAR:
		return CSS_LIST_STYLE_TYPE_MYANMAR;
	case LIST_STYLE_TYPE_ORIYA:
		return CSS_LIST_STYLE_TYPE_ORIYA;
	case LIST_STYLE_TYPE_PERSIAN:
		return CSS_LIST_STYLE_TYPE_PERSIAN;
	case LIST_STYLE_TYPE_TAMIL:
		return CSS_LIST_STYLE_TYPE_TAMIL;
	case LIST_STYLE_TYPE_TELUGU:
		return CSS_LIST_STYLE_TYPE_TELUGU;
	case LIST_STYLE_TYPE_THAI:
		return CSS_LIST_STYLE_TYPE_THAI;
	case LIST_STYLE_TYPE_TIBETAN:
		return CSS_LIST_STYLE_TYPE_TIBETAN;
	case LIST_STYLE_TYPE_CJK_EARTHLY_BRANCH:
		return CSS_LIST_STYLE_TYPE_CJK_EARTHLY_BRANCH;
	case LIST_STYLE_TYPE_CJK_HEAVENLY_STEM:
		return CSS_LIST_STYLE_TYPE_CJK_HEAVENLY_STEM;
	case LIST_STYLE_TYPE_HIAGANA:
		return CSS_LIST_STYLE_TYPE_HIAGANA;
	case LIST_STYLE_TYPE_HIAGANA_IROHA:
		return CSS_LIST_STYLE_TYPE_HIAGANA_IROHA;
	case LIST_STYLE_TYPE_KATAKANA:
		return CSS_LIST_STYLE_TYPE_KATAKANA;
	case LIST_STYLE_TYPE_KATAKANA_IROHA:
		return CSS_LIST_STYLE_TYPE_KATAKANA_IROHA;
	case LIST_STYLE_TYPE_JAPANESE_INFORMAL:
		return CSS_LIST_STYLE_TYPE_JAPANESE_INFORMAL;
	case LIST_STYLE_TYPE_JAPANESE_FORMAL:
		return CSS_LIST_STYLE_TYPE_JAPANESE_FORMAL;
	case LIST_STYLE_TYPE_KOREAN_HANGUL_FORMAL:
		return CSS_LIST_STYLE_TYPE_KOREAN_HANGUL_FORMAL;
	case LIST_STYLE_TYPE_KOREAN_HANJA_INFORMAL:
		return CSS_LIST_STYLE_TYPE_KOREAN_HANJA_INFORMAL;
	case LIST_STYLE_TYPE_KOREAN_HANJA_FORMAL:
		return CSS_LIST_STYLE_TYPE_KOREAN_HANJA_FORMAL;
		case LIST_STYLE_TYPE_DISCLOSURE_OPEN:
		return CSS_LIST_STYLE_TYPE_DISCLOSURE_OPEN;
	case LIST_STYLE_TYPE_DISCLOSURE_CLOSED:
		return CSS_LIST_STYLE_TYPE_DISCLOSURE_CLOSED;
	case LIST_STYLE_TYPE_SIMP_CHINESE_INFORMAL:
		return CSS_LIST_STYLE_TYPE_SIMP_CHINESE_INFORMAL;
	case LIST_STYLE_TYPE_SIMP_CHINESE_FORMAL:
		return CSS_LIST_STYLE_TYPE_SIMP_CHINESE_FORMAL;
	case LIST_STYLE_TYPE_TRAD_CHINESE_INFORMAL:
		return CSS_LIST_STYLE_TYPE_TRAD_CHINESE_INFORMAL;
	case LIST_STYLE_TYPE_TRAD_CHINESE_FORMAL:
		return CSS_LIST_STYLE_TYPE_TRAD_CHINESE_FORMAL;
	case LIST_STYLE_TYPE_STRING:
		return CSS_LIST_STYLE_TYPE_STRING;
	case LIST_STYLE_TYPE_NAMED:
		return CSS_LIST_STYLE_TYPE_NAMED;
	}
	return CSS_LIST_STYLE_TYPE_DECIMAL;
}

css_error css__cascade_list_style_type(uint32_t opv, css_style *style,
		css_select_state *state)
{
	uint16_t value = CSS_LIST_STYLE_TYPE_INHERIT;
	lwc_string *text = NULL;

	if (hasFlagValue(opv) == false) {
		value = css__to_list_style_type(getValue(opv));
		if (value == CSS_LIST_STYLE_TYPE_STRING ||
				value == CSS_LIST_STYLE_TYPE_NAMED) {
			css__stylesheet_string_get(style->sheet,
					*((css_code_t *) style->bytecode),
					&text);
			advance_bytecode(style, sizeof(css_code_t));
		}
	}

	if (css__outranks_existing(getOpcode(opv), isImportant(opv), state,
			getFlagValue(opv))) {
		return set_list_style_type(state->computed, value, text);
	}

	return CSS_OK;
}

css_error css__set_list_style_type_from_hint(const css_hint *hint,
		css_computed_style *style)
{
	return set_list_style_type(style, hint->status, NULL);
}

css_error css__initial_list_style_type(css_select_state *state)
{
	return set_list_style_type(state->computed, CSS_LIST_STYLE_TYPE_DISC,
			NULL);
}

css_error css__copy_list_style_type(
		const css_computed_style *from,
		css_computed_style *to)
{
	lwc_string *text;
	uint8_t type;

	if (from == to) {
		return CSS_OK;
	}

	type = get_list_style_type(from, &text);
	return set_list_style_type(to, type, text);
}

css_error css__compose_list_style_type(const css_computed_style *parent,
		const css_computed_style *child,
		css_computed_style *result)
{
	lwc_string *text;
	uint8_t type = get_list_style_type(child, &text);

	return css__copy_list_style_type(
			type == CSS_LIST_STYLE_TYPE_INHERIT ? parent : child,
			result);
}
