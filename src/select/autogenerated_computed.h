/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2017 The NetSurf Project
 */

#ifndef CSS_COMPUTED_COMPUTED_H_
#define CSS_COMPUTED_COMPUTED_H_

#include "select/calc.h"

typedef union {
	css_fixed value;
	lwc_string *calc;
} css_fixed_or_calc;


struct css_computed_style_i {
/*
 * Property                       Size (bits)     Size (bytes)
 * ---                            ---             ---
 * accent_color                     1             sizeof(ptr)
 * align_content                    6             
 * align_items                      6             
 * align_self                       6             
 * appearance                       1             sizeof(ptr)
 * aspect_ratio                     1             sizeof(ptr)
 * backdrop_filter                  1             sizeof(ptr)
 * backface_visibility              1             sizeof(ptr)
 * background_attachment            1             sizeof(ptr)
 * background_blend_mode            1             sizeof(ptr)
 * background_clip                  1             sizeof(ptr)
 * background_color                 2               4
 * background_image                 1             sizeof(ptr)
 * background_images                1             sizeof(ptr)
 * background_origin                1             sizeof(ptr)
 * background_position              1 + 10          8
 * background_positions             1             sizeof(ptr)
 * background_repeat                3             
 * background_repeats               1             sizeof(ptr)
 * background_size                  1             sizeof(ptr)
 * baseline_source                  1             sizeof(ptr)
 * border_bottom_color              2               4
 * border_bottom_left_radius        1             sizeof(ptr)
 * border_bottom_right_radius       1             sizeof(ptr)
 * border_bottom_style              4             
 * border_bottom_width              3 + 5           4
 * border_collapse                  2             
 * border_image_outset              1             sizeof(ptr)
 * border_image_repeat              1             sizeof(ptr)
 * border_image_slice               1             sizeof(ptr)
 * border_image_source              1             sizeof(ptr)
 * border_image_width               1             sizeof(ptr)
 * border_left_color                2               4
 * border_left_style                4             
 * border_left_width                3 + 5           4
 * border_right_color               2               4
 * border_right_style               4             
 * border_right_width               3 + 5           4
 * border_spacing                   1 + 10          8
 * border_top_color                 2               4
 * border_top_left_radius           1             sizeof(ptr)
 * border_top_right_radius          1             sizeof(ptr)
 * border_top_style                 4             
 * border_top_width                 3 + 5           4
 * bottom                           2 + 5           4
 * box_shadow                       1             sizeof(ptr)
 * box_sizing                       2             
 * break_after                      4             
 * break_before                     4             
 * break_inside                     4             
 * caption_side                     2             
 * caret_color                      1             sizeof(ptr)
 * clear                            3             
 * clip                             6 + 20         16
 * clip_path                        1             sizeof(ptr)
 * color                            1               4
 * column_count                     2               4
 * column_fill                      2             
 * column_gap                       3 + 5           4
 * column_rule_color                2               4
 * column_rule_style                4             
 * column_rule_width                3 + 5           4
 * column_span                      2             
 * column_width                     2 + 5           4
 * contain                          1             sizeof(ptr)
 * contain_intrinsic_height         1             sizeof(ptr)
 * contain_intrinsic_width          1             sizeof(ptr)
 * container_name                   1             sizeof(ptr)
 * container_type                   1             sizeof(ptr)
 * content_language                 1             sizeof(ptr)
 * content_visibility               1             sizeof(ptr)
 * direction                        2             
 * display                          5             
 * empty_cells                      2             
 * field_sizing                     1             sizeof(ptr)
 * fill_opacity                     1               4
 * filter                           1             sizeof(ptr)
 * flex_basis                       3 + 5           4
 * flex_direction                   3             
 * flex_grow                        1               4
 * flex_shrink                      1               4
 * flex_wrap                        2             
 * float                            2             
 * font_feature_settings            1             sizeof(ptr)
 * font_kerning                     1             sizeof(ptr)
 * font_language_override           1             sizeof(ptr)
 * font_optical_sizing              1             sizeof(ptr)
 * font_palette                     1             sizeof(ptr)
 * font_size                        4 + 5           4
 * font_size_adjust                 1             sizeof(ptr)
 * font_stretch                     1             sizeof(ptr)
 * font_style                       2               4
 * font_synthesis_position          1             sizeof(ptr)
 * font_synthesis_small_caps        1             sizeof(ptr)
 * font_synthesis_style             1             sizeof(ptr)
 * font_synthesis_weight            1             sizeof(ptr)
 * font_variant                     2             
 * font_variant_alternates          1             sizeof(ptr)
 * font_variant_caps                1             sizeof(ptr)
 * font_variant_east_asian          1             sizeof(ptr)
 * font_variant_emoji               1             sizeof(ptr)
 * font_variant_ligatures           1             sizeof(ptr)
 * font_variant_numeric             1             sizeof(ptr)
 * font_variant_position            1             sizeof(ptr)
 * font_variation_settings          1             sizeof(ptr)
 * font_weight                      2               4
 * grid_auto_columns                1             sizeof(ptr)
 * grid_auto_flow                   1             sizeof(ptr)
 * grid_auto_rows                   1             sizeof(ptr)
 * grid_column_end                  1             sizeof(ptr)
 * grid_column_start                1             sizeof(ptr)
 * grid_row_end                     1             sizeof(ptr)
 * grid_row_start                   1             sizeof(ptr)
 * grid_template_areas              1             sizeof(ptr)
 * grid_template_columns            1             sizeof(ptr)
 * grid_template_rows               1             sizeof(ptr)
 * height                           3 + 5           4
 * hyphenate_character              1             sizeof(ptr)
 * hyphens                          1             sizeof(ptr)
 * image_orientation                1             sizeof(ptr)
 * isolation                        1             sizeof(ptr)
 * justify_content                  6             
 * justify_items                    6             
 * justify_self                     6             
 * left                             2 + 5           4
 * letter_spacing                   2 + 5           4
 * line_break                       1             sizeof(ptr)
 * line_clamp                       1             sizeof(ptr)
 * line_height                      2 + 5           4
 * list_style_image                 1             sizeof(ptr)
 * list_style_position              2             
 * list_style_type                  6             sizeof(ptr)
 * margin_bottom                    2 + 5           4
 * margin_left                      2 + 5           4
 * margin_right                     2 + 5           4
 * margin_top                       2 + 5           4
 * mask_clip                        1             sizeof(ptr)
 * mask_composite                   1             sizeof(ptr)
 * mask_image                       1             sizeof(ptr)
 * mask_mode                        1             sizeof(ptr)
 * mask_origin                      1             sizeof(ptr)
 * mask_position                    1             sizeof(ptr)
 * mask_repeat                      1             sizeof(ptr)
 * mask_size                        1             sizeof(ptr)
 * max_height                       3 + 5           4
 * max_width                        3 + 5           4
 * min_height                       3 + 5           4
 * min_width                        3 + 5           4
 * mix_blend_mode                   1             sizeof(ptr)
 * object_fit                       1             sizeof(ptr)
 * object_position                  1             sizeof(ptr)
 * opacity                          1               4
 * order                            1               4
 * orphans                          1               4
 * outline_color                    2               4
 * outline_offset                   1             sizeof(ptr)
 * outline_style                    4             
 * outline_width                    3 + 5           4
 * overflow_clip_margin             1             sizeof(ptr)
 * overflow_wrap                    1             sizeof(ptr)
 * overflow_x                       3             
 * overflow_y                       3             
 * padding_bottom                   1 + 5           4
 * padding_left                     1 + 5           4
 * padding_right                    1 + 5           4
 * padding_top                      1 + 5           4
 * page_break_after                 3             
 * page_break_before                3             
 * page_break_inside                2             
 * perspective                      1             sizeof(ptr)
 * perspective_origin               1             sizeof(ptr)
 * pointer_events                   1             sizeof(ptr)
 * position                         3             
 * resize                           1             sizeof(ptr)
 * right                            2 + 5           4
 * rotate                           1             sizeof(ptr)
 * row_gap                          3 + 5           4
 * scale                            1             sizeof(ptr)
 * scroll_behavior                  1             sizeof(ptr)
 * scroll_margin_bottom             1             sizeof(ptr)
 * scroll_margin_left               1             sizeof(ptr)
 * scroll_margin_right              1             sizeof(ptr)
 * scroll_margin_top                1             sizeof(ptr)
 * scroll_padding_bottom            1             sizeof(ptr)
 * scroll_padding_left              1             sizeof(ptr)
 * scroll_padding_right             1             sizeof(ptr)
 * scroll_padding_top               1             sizeof(ptr)
 * scrollbar_gutter                 1             sizeof(ptr)
 * scrollbar_width                  1             sizeof(ptr)
 * stroke_opacity                   1               4
 * tab_size                         1             sizeof(ptr)
 * table_layout                     2             
 * text_align                       4             
 * text_align_last                  1             sizeof(ptr)
 * text_box_edge                    1             sizeof(ptr)
 * text_box_trim                    1             sizeof(ptr)
 * text_decoration                  5             
 * text_decoration_color            1             sizeof(ptr)
 * text_decoration_inset            1             sizeof(ptr)
 * text_decoration_skip_ink         1             sizeof(ptr)
 * text_decoration_style            1             sizeof(ptr)
 * text_decoration_thickness        1             sizeof(ptr)
 * text_emphasis_color              1             sizeof(ptr)
 * text_emphasis_position           1             sizeof(ptr)
 * text_emphasis_style              1             sizeof(ptr)
 * text_fill_color                  1             sizeof(ptr)
 * text_indent                      1 + 5           4
 * text_indent_lines                1             sizeof(ptr)
 * text_justify                     1             sizeof(ptr)
 * text_orientation                 1             sizeof(ptr)
 * text_overflow                    1             sizeof(ptr)
 * text_shadow                      1             sizeof(ptr)
 * text_transform                   5             
 * text_underline_offset            1             sizeof(ptr)
 * text_underline_position          1             sizeof(ptr)
 * text_wrap_mode                   2             
 * text_wrap_style                  1             sizeof(ptr)
 * top                              2 + 5           4
 * transform                        1             sizeof(ptr)
 * transform_box                    1             sizeof(ptr)
 * transform_origin                 1             sizeof(ptr)
 * transform_style                  1             sizeof(ptr)
 * translate                        1             sizeof(ptr)
 * unicode_bidi                     3             
 * user_select                      1             sizeof(ptr)
 * vertical_align                   4 + 5           4
 * visibility                       2             
 * white_space_collapse             3             
 * widows                           1               4
 * width                            3 + 5           4
 * will_change                      1             sizeof(ptr)
 * word_break                       1             sizeof(ptr)
 * word_spacing                     2 + 5           4
 * writing_mode                     3             
 * z_index                          2               4
 * 
 * Encode content as an array of content items, terminated with a blank entry.
 * 
 * content                          2             sizeof(ptr)
 * 
 * Encode counter_increment as an array of name, value pairs, terminated with a
 * blank entry.
 * 
 * counter_increment                1             sizeof(ptr)
 * 
 * Encode counter_reset as an array of name, value pairs, terminated with a
 * blank entry.
 * 
 * counter_reset                    1             sizeof(ptr)
 * 
 * Encode counter_set as an array of name, value pairs, terminated with a blank
 * entry.
 * 
 * counter_set                      1             sizeof(ptr)
 * 
 * Encode cursor uri(s) as an array of string objects, terminated with a blank
 * entry
 * 
 * cursor                           6             sizeof(ptr)
 * 
 * Encode font family as an array of string objects, terminated with a blank
 * entry.
 * 
 * font_family                      3             sizeof(ptr)
 * 
 * Encode quotes as an array of string objects, terminated with a blank entry.
 * 
 * quotes                           2             sizeof(ptr)
 * 
 * ---                            ---             ---
 *                                639 bits        248 + 140sizeof(ptr) bytes
 *                                ===================
 *                                328 + 140sizeof(ptr) bytes
 * 
 * Bit allocations:
 * 
 * 0  oooooooommmmmmmmiiiiiiiiaaaaaaaa
 * outline_width; min_width; min_height; max_width
 * 
 * 1  mmmmmmmmhhhhhhhhffffffffcccccccc
 * max_height; height; flex_basis; column_rule_width
 * 
 * 2  ccccccccbbbbbbbboooooooorrrrrrrr
 * column_gap; border_top_width; border_right_width; border_left_width
 * 
 * 3  fffffffffwwwwwwwwrrrrrrrrooooooo
 * font_size; width; row_gap; word_spacing
 * 
 * 4  cccccccccccccccccccccccccctttttt
 * clip; text_indent
 * 
 * 5  mmmmmmmaaaaaaarrrrrrrllllllltttt
 * margin_right; margin_left; margin_bottom; line_height; text_align
 * 
 * 6  llllllleeeeeeecccccccbbbbbbboooo
 * letter_spacing; left; column_width; bottom; outline_style
 * 
 * 7  bbbbbbbbtttttttrrrrrrrmmmmmmmwww
 * border_bottom_width; top; right; margin_top; writing_mode
 * 
 * 8  ppppppaaaaaaddddddiiiiiillllllzz
 * padding_top; padding_right; padding_left; padding_bottom; list_style_type;
 * z_index
 * 
 * 9  jjjjjjuuuuuussssssccccccaaaaaavv
 * justify_self; justify_items; justify_content; cursor; align_self; visibility
 * 
 * 10 uuupppaaagggooovvvffflllcccbbbtt
 * unicode_bidi; position; page_break_before; page_break_after; overflow_y;
 * overflow_x; font_family; flex_direction; clear; background_repeat;
 * text_wrap_mode
 * 
 * 11 ttqqppoollffnnssaaeemmddccuurrii
 * table_layout; quotes; page_break_inside; outline_color; list_style_position;
 * font_weight; font_variant; font_style; float; flex_wrap; empty_cells;
 * direction; content; column_span; column_rule_color; column_fill
 * 
 * 12 bbbbbbbbbbbaaaaaaaaaaavvvvvvvvvw
 * border_spacing; background_position; vertical_align; word_break
 * 
 * 13 aaaaaallllllttttteeeeedddddccccw
 * align_items; align_content; text_transform; text_decoration; display;
 * column_rule_style; will_change
 * 
 * 14 bbbbrrrreeeeooooddddllllttttwwwi
 * break_inside; break_before; break_after; border_top_style;
 * border_right_style; border_left_style; border_bottom_style;
 * white_space_collapse; widows
 * 
 * 15 ccaabboorrddeettkkunsfmTxlihvEjX
 * column_count; caption_side; box_sizing; border_top_color;
 * border_right_color; border_left_color; border_collapse; border_bottom_color;
 * background_color; user_select; translate; transform_style; transform_origin;
 * transform_box; transform; text_wrap_style; text_underline_position;
 * text_underline_offset; text_shadow; text_overflow; text_orientation;
 * text_justify; text_indent_lines
 * 
 * 16 texmdcorabglskwupinSChfRvAOzPETV
 * text_fill_color; text_emphasis_style; text_emphasis_position;
 * text_emphasis_color; text_decoration_thickness; text_decoration_style;
 * text_decoration_skip_ink; text_decoration_inset; text_decoration_color;
 * text_box_trim; text_box_edge; text_align_last; tab_size; stroke_opacity;
 * scrollbar_width; scrollbar_gutter; scroll_padding_top; scroll_padding_right;
 * scroll_padding_left; scroll_padding_bottom; scroll_margin_top;
 * scroll_margin_right; scroll_margin_left; scroll_margin_bottom;
 * scroll_behavior; scale; rotate; resize; pointer_events; perspective_origin;
 * perspective; overflow_wrap
 * 
 * 17 ourdpbjmaskiegcltnLIMhywGRDOCUAf
 * overflow_clip_margin; outline_offset; orphans; order; opacity;
 * object_position; object_fit; mix_blend_mode; mask_size; mask_repeat;
 * mask_position; mask_origin; mask_mode; mask_image; mask_composite;
 * mask_clip; list_style_image; line_clamp; line_break; isolation;
 * image_orientation; hyphens; hyphenate_character; grid_template_rows;
 * grid_template_columns; grid_template_areas; grid_row_start; grid_row_end;
 * grid_column_start; grid_column_end; grid_auto_rows; grid_auto_flow
 * 
 * 18 gfontvarisyheczplukFxwILdCOmbNTA
 * grid_auto_columns; font_variation_settings; font_variant_position;
 * font_variant_numeric; font_variant_ligatures; font_variant_emoji;
 * font_variant_east_asian; font_variant_caps; font_variant_alternates;
 * font_synthesis_weight; font_synthesis_style; font_synthesis_small_caps;
 * font_synthesis_position; font_stretch; font_size_adjust; font_palette;
 * font_optical_sizing; font_language_override; font_kerning;
 * font_feature_settings; flex_shrink; flex_grow; filter; fill_opacity;
 * field_sizing; counter_set; counter_reset; counter_increment;
 * content_visibility; content_language; container_type; container_name
 * 
 * 19 conliabrdemgputfskBACKGROhvDSPE.
 * contain_intrinsic_width; contain_intrinsic_height; contain; color;
 * clip_path; caret_color; box_shadow; border_top_right_radius;
 * border_top_left_radius; border_image_width; border_image_source;
 * border_image_slice; border_image_repeat; border_image_outset;
 * border_bottom_right_radius; border_bottom_left_radius; baseline_source;
 * background_size; background_repeats; background_positions;
 * background_origin; background_images; background_image; background_clip;
 * background_blend_mode; background_attachment; backface_visibility;
 * backdrop_filter; aspect_ratio; appearance; accent_color
 */
	uint32_t bits[20];

	lwc_string *accent_color;
	lwc_string *appearance;
	lwc_string *aspect_ratio;
	lwc_string *backdrop_filter;
	lwc_string *backface_visibility;
	lwc_string *background_attachment;
	lwc_string *background_blend_mode;
	lwc_string *background_clip;
	css_color background_color;
	lwc_string *background_image;
	lwc_string *background_images;
	lwc_string *background_origin;
	css_fixed background_position_a;
	css_fixed background_position_b;
	lwc_string *background_positions;
	lwc_string *background_repeats;
	lwc_string *background_size;
	lwc_string *baseline_source;
	css_color border_bottom_color;
	lwc_string *border_bottom_left_radius;
	lwc_string *border_bottom_right_radius;
	css_fixed border_bottom_width;
	lwc_string *border_image_outset;
	lwc_string *border_image_repeat;
	lwc_string *border_image_slice;
	lwc_string *border_image_source;
	lwc_string *border_image_width;
	css_color border_left_color;
	css_fixed border_left_width;
	css_color border_right_color;
	css_fixed border_right_width;
	css_fixed border_spacing_a;
	css_fixed border_spacing_b;
	css_color border_top_color;
	lwc_string *border_top_left_radius;
	lwc_string *border_top_right_radius;
	css_fixed border_top_width;
	css_fixed bottom;
	lwc_string *box_shadow;
	lwc_string *caret_color;
	css_fixed clip_a;
	css_fixed clip_b;
	css_fixed clip_c;
	css_fixed clip_d;
	lwc_string *clip_path;
	css_color color;
	int32_t column_count;
	css_fixed column_gap;
	css_color column_rule_color;
	css_fixed column_rule_width;
	css_fixed column_width;
	lwc_string *contain;
	lwc_string *contain_intrinsic_height;
	lwc_string *contain_intrinsic_width;
	lwc_string *container_name;
	lwc_string *container_type;
	lwc_string *content_language;
	lwc_string *content_visibility;
	lwc_string *field_sizing;
	css_fixed fill_opacity;
	lwc_string *filter;
	css_fixed flex_basis;
	css_fixed flex_grow;
	css_fixed flex_shrink;
	lwc_string *font_feature_settings;
	lwc_string *font_kerning;
	lwc_string *font_language_override;
	lwc_string *font_optical_sizing;
	lwc_string *font_palette;
	css_fixed font_size;
	lwc_string *font_size_adjust;
	lwc_string *font_stretch;
	css_fixed font_style;
	lwc_string *font_synthesis_position;
	lwc_string *font_synthesis_small_caps;
	lwc_string *font_synthesis_style;
	lwc_string *font_synthesis_weight;
	lwc_string *font_variant_alternates;
	lwc_string *font_variant_caps;
	lwc_string *font_variant_east_asian;
	lwc_string *font_variant_emoji;
	lwc_string *font_variant_ligatures;
	lwc_string *font_variant_numeric;
	lwc_string *font_variant_position;
	lwc_string *font_variation_settings;
	css_fixed font_weight;
	lwc_string *grid_auto_columns;
	lwc_string *grid_auto_flow;
	lwc_string *grid_auto_rows;
	lwc_string *grid_column_end;
	lwc_string *grid_column_start;
	lwc_string *grid_row_end;
	lwc_string *grid_row_start;
	lwc_string *grid_template_areas;
	lwc_string *grid_template_columns;
	lwc_string *grid_template_rows;
	css_fixed height;
	lwc_string *hyphenate_character;
	lwc_string *hyphens;
	lwc_string *image_orientation;
	lwc_string *isolation;
	css_fixed left;
	css_fixed letter_spacing;
	lwc_string *line_break;
	lwc_string *line_clamp;
	css_fixed line_height;
	lwc_string *list_style_image;
	lwc_string *list_style_type;
	css_fixed margin_bottom;
	css_fixed margin_left;
	css_fixed margin_right;
	css_fixed margin_top;
	lwc_string *mask_clip;
	lwc_string *mask_composite;
	lwc_string *mask_image;
	lwc_string *mask_mode;
	lwc_string *mask_origin;
	lwc_string *mask_position;
	lwc_string *mask_repeat;
	lwc_string *mask_size;
	css_fixed max_height;
	css_fixed max_width;
	css_fixed min_height;
	css_fixed min_width;
	lwc_string *mix_blend_mode;
	lwc_string *object_fit;
	lwc_string *object_position;
	css_fixed opacity;
	int32_t order;
	int32_t orphans;
	css_color outline_color;
	lwc_string *outline_offset;
	css_fixed outline_width;
	lwc_string *overflow_clip_margin;
	lwc_string *overflow_wrap;
	css_fixed padding_bottom;
	css_fixed padding_left;
	css_fixed padding_right;
	css_fixed padding_top;
	lwc_string *perspective;
	lwc_string *perspective_origin;
	lwc_string *pointer_events;
	lwc_string *resize;
	css_fixed right;
	lwc_string *rotate;
	css_fixed row_gap;
	lwc_string *scale;
	lwc_string *scroll_behavior;
	lwc_string *scroll_margin_bottom;
	lwc_string *scroll_margin_left;
	lwc_string *scroll_margin_right;
	lwc_string *scroll_margin_top;
	lwc_string *scroll_padding_bottom;
	lwc_string *scroll_padding_left;
	lwc_string *scroll_padding_right;
	lwc_string *scroll_padding_top;
	lwc_string *scrollbar_gutter;
	lwc_string *scrollbar_width;
	css_fixed stroke_opacity;
	lwc_string *tab_size;
	lwc_string *text_align_last;
	lwc_string *text_box_edge;
	lwc_string *text_box_trim;
	lwc_string *text_decoration_color;
	lwc_string *text_decoration_inset;
	lwc_string *text_decoration_skip_ink;
	lwc_string *text_decoration_style;
	lwc_string *text_decoration_thickness;
	lwc_string *text_emphasis_color;
	lwc_string *text_emphasis_position;
	lwc_string *text_emphasis_style;
	lwc_string *text_fill_color;
	css_fixed text_indent;
	lwc_string *text_indent_lines;
	lwc_string *text_justify;
	lwc_string *text_orientation;
	lwc_string *text_overflow;
	lwc_string *text_shadow;
	lwc_string *text_underline_offset;
	lwc_string *text_underline_position;
	lwc_string *text_wrap_style;
	css_fixed top;
	lwc_string *transform;
	lwc_string *transform_box;
	lwc_string *transform_origin;
	lwc_string *transform_style;
	lwc_string *translate;
	lwc_string *user_select;
	css_fixed vertical_align;
	int32_t widows;
	css_fixed width;
	lwc_string *will_change;
	lwc_string *word_break;
	css_fixed word_spacing;
	int32_t z_index;
};

struct css_computed_style {
	struct css_computed_style_i i;

	css_computed_content_item *content;
	css_computed_counter *counter_increment;
	css_computed_counter *counter_reset;
	css_computed_counter *counter_set;
	lwc_string **cursor;
	lwc_string **font_family;
	lwc_string **quotes;

	struct css_computed_style *next;
	uint32_t count;
	uint32_t bin;
	css_calculator *calc;
	struct css_variables *variables;
	struct css_variables *own;
};

#endif
