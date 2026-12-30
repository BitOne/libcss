/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Properties of grids and transforms, whose values are kept as text.
 */

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "select/propset.h"
#include "select/propget.h"
#include "utils/utils.h"

#include "select/properties/properties.h"
#include "select/properties/helpers.h"

/** Give a style the value of a declaration if it wins. */
static css_error cascade(uint32_t opv, css_style *style,
		css_select_state *state,
		css_error (*set)(css_computed_style *, uint8_t, lwc_string *))
{
	uint8_t type = CSS_VALUE_TEXT_INHERIT;
	lwc_string *value = NULL;

	if (hasFlagValue(opv) == false) {
		type = CSS_VALUE_TEXT_SET;
		if (getValue(opv) == VALUE_TEXT_SET) {
			css__stylesheet_string_get(style->sheet,
					*((css_code_t *) style->bytecode),
					&value);
			advance_bytecode(style, sizeof(css_code_t));
		}
	}
	if (css__outranks_existing(getOpcode(opv), isImportant(opv), state,
			getFlagValue(opv)))
		return set(state->computed, type, value);
	return CSS_OK;
}

#define VALUE_TEXT(name)						\
css_error css__cascade_##name(uint32_t opv, css_style *style,		\
		css_select_state *state)				\
{									\
	return cascade(opv, style, state, set_##name);			\
}									\
									\
css_error css__set_##name##_from_hint(const css_hint *hint,		\
		css_computed_style *style)				\
{									\
	return set_##name(style, hint->status, hint->status ==		\
			CSS_VALUE_TEXT_SET ? hint->data.string : NULL);	\
}									\
									\
css_error css__initial_##name(css_select_state *state)			\
{									\
	return set_##name(state->computed, CSS_VALUE_TEXT_SET, NULL);	\
}									\
									\
css_error css__copy_##name(const css_computed_style *from,		\
		css_computed_style *to)					\
{									\
	lwc_string *value = NULL;					\
	uint8_t type = get_##name(from, &value);			\
	if (from == to)							\
		return CSS_OK;						\
	return set_##name(to, type, value);				\
}									\
									\
css_error css__compose_##name(const css_computed_style *parent,		\
		const css_computed_style *child,			\
		css_computed_style *result)				\
{									\
	lwc_string *value;						\
	return css__copy_##name(get_##name(child, &value) ==		\
			CSS_VALUE_TEXT_INHERIT ? parent : child, result);\
}									\
									\
lwc_string *css_computed_##name(const css_computed_style *style)	\
{									\
	lwc_string *value = NULL;					\
	get_##name(style, &value);					\
	return value;							\
}

VALUE_TEXT(grid_template_columns)
VALUE_TEXT(grid_template_rows)
VALUE_TEXT(grid_template_areas)
VALUE_TEXT(grid_auto_columns)
VALUE_TEXT(grid_auto_rows)
VALUE_TEXT(grid_auto_flow)
VALUE_TEXT(grid_column_start)
VALUE_TEXT(grid_column_end)
VALUE_TEXT(grid_row_start)
VALUE_TEXT(grid_row_end)
VALUE_TEXT(transform)
VALUE_TEXT(transform_origin)
VALUE_TEXT(translate)
VALUE_TEXT(rotate)
VALUE_TEXT(scale)
VALUE_TEXT(aspect_ratio)
VALUE_TEXT(object_fit)
VALUE_TEXT(object_position)
VALUE_TEXT(text_overflow)
VALUE_TEXT(overflow_wrap)
VALUE_TEXT(word_break)
VALUE_TEXT(pointer_events)
VALUE_TEXT(mix_blend_mode)
VALUE_TEXT(isolation)
VALUE_TEXT(appearance)
VALUE_TEXT(line_clamp)
VALUE_TEXT(text_orientation)
VALUE_TEXT(scrollbar_width)
VALUE_TEXT(clip_path)
VALUE_TEXT(filter)
VALUE_TEXT(backdrop_filter)
VALUE_TEXT(mask_origin)
VALUE_TEXT(mask_clip)
VALUE_TEXT(mask_mode)
VALUE_TEXT(will_change)
VALUE_TEXT(mask_composite)
VALUE_TEXT(background_blend_mode)
VALUE_TEXT(text_fill_color)
VALUE_TEXT(mask_image)
VALUE_TEXT(mask_position)
VALUE_TEXT(mask_size)
VALUE_TEXT(mask_repeat)
VALUE_TEXT(container_name)
VALUE_TEXT(container_type)
VALUE_TEXT(text_align_last)
VALUE_TEXT(text_justify)
VALUE_TEXT(tab_size)
VALUE_TEXT(line_break)
VALUE_TEXT(hyphens)
VALUE_TEXT(hyphenate_character)
VALUE_TEXT(text_wrap_style)
VALUE_TEXT(text_indent_lines)
VALUE_TEXT(text_decoration_style)
VALUE_TEXT(text_decoration_color)
VALUE_TEXT(text_decoration_thickness)
VALUE_TEXT(text_decoration_skip_ink)
VALUE_TEXT(text_underline_offset)
VALUE_TEXT(text_decoration_inset)
VALUE_TEXT(text_shadow)
VALUE_TEXT(text_underline_position)
VALUE_TEXT(text_emphasis_style)
VALUE_TEXT(text_emphasis_color)
VALUE_TEXT(text_emphasis_position)
VALUE_TEXT(contain)
VALUE_TEXT(contain_intrinsic_width)
VALUE_TEXT(contain_intrinsic_height)
VALUE_TEXT(scroll_behavior)
VALUE_TEXT(scroll_margin_top)
VALUE_TEXT(scroll_margin_right)
VALUE_TEXT(scroll_margin_bottom)
VALUE_TEXT(scroll_margin_left)
VALUE_TEXT(scroll_padding_top)
VALUE_TEXT(scroll_padding_right)
VALUE_TEXT(scroll_padding_bottom)
VALUE_TEXT(scroll_padding_left)
VALUE_TEXT(perspective)
VALUE_TEXT(perspective_origin)
VALUE_TEXT(backface_visibility)
VALUE_TEXT(transform_style)
VALUE_TEXT(transform_box)
VALUE_TEXT(scrollbar_gutter)
VALUE_TEXT(overflow_clip_margin)
VALUE_TEXT(caret_color)
VALUE_TEXT(image_orientation)
VALUE_TEXT(user_select)
VALUE_TEXT(resize)
VALUE_TEXT(outline_offset)
VALUE_TEXT(accent_color)
VALUE_TEXT(field_sizing)
VALUE_TEXT(baseline_source)
VALUE_TEXT(border_image_source)
VALUE_TEXT(border_image_slice)
VALUE_TEXT(border_image_width)
VALUE_TEXT(border_image_outset)
VALUE_TEXT(border_image_repeat)
VALUE_TEXT(content_visibility)
VALUE_TEXT(text_box_trim)
VALUE_TEXT(text_box_edge)
VALUE_TEXT(font_kerning)
VALUE_TEXT(font_feature_settings)
VALUE_TEXT(font_variation_settings)
VALUE_TEXT(font_optical_sizing)
VALUE_TEXT(font_variant_ligatures)
VALUE_TEXT(font_variant_caps)
VALUE_TEXT(font_variant_alternates)
VALUE_TEXT(font_variant_numeric)
VALUE_TEXT(font_variant_east_asian)
VALUE_TEXT(font_variant_position)
VALUE_TEXT(font_variant_emoji)
VALUE_TEXT(font_stretch)
VALUE_TEXT(font_size_adjust)
VALUE_TEXT(font_language_override)
VALUE_TEXT(font_palette)
VALUE_TEXT(font_synthesis_weight)
VALUE_TEXT(font_synthesis_style)
VALUE_TEXT(font_synthesis_small_caps)
VALUE_TEXT(font_synthesis_position)
VALUE_TEXT(content_language)
