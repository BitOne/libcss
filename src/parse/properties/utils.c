/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#include <assert.h>
#include <string.h>
#include <strings.h>

#include "stylesheet.h"
#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/properties/properties.h"
#include "parse/colour.h"
#include "parse/properties/utils.h"
#include "parse/math.h"
#include "select/calc.h"
#include "utils/parserutilserror.h"


/**
 * Parse list-style-type value
 *
 * \param c	 Parsing context
 * \param ident	 Identifier to consider
 * \param value	 Pointer to location to receive value
 * \return CSS_OK on success,
 *	   CSS_INVALID if the input is not valid
 */
css_error css__parse_list_style_type_value(css_language *c, const css_token *ident,
		uint16_t *value)
{
	/* IDENT (disc, circle, square, decimal, decimal-leading-zero,
	 *	  lower-roman, upper-roman, lower-greek, lower-latin,
	 *	  upper-latin, armenian, georgian, lower-alpha, upper-alpha,
	 *	  none)
	 */
	#define MAP_ENTRIES 52
	static const struct {
		const char *name;
		int value;
	} others[] = {
		{ "disclosure-open", LIST_STYLE_TYPE_DISCLOSURE_OPEN },
		{ "disclosure-closed", LIST_STYLE_TYPE_DISCLOSURE_CLOSED },
		{ "simp-chinese-informal",
				LIST_STYLE_TYPE_SIMP_CHINESE_INFORMAL },
		{ "simp-chinese-formal", LIST_STYLE_TYPE_SIMP_CHINESE_FORMAL },
		{ "trad-chinese-informal",
				LIST_STYLE_TYPE_TRAD_CHINESE_INFORMAL },
		{ "trad-chinese-formal", LIST_STYLE_TYPE_TRAD_CHINESE_FORMAL },
		{ "cjk-ideographic", LIST_STYLE_TYPE_TRAD_CHINESE_INFORMAL }
	};
	bool match;
	int midx;
	const struct {
		int stringid;
		int value;
	} mapping[MAP_ENTRIES] = {
		{ DISC, LIST_STYLE_TYPE_DISC },
		{ CIRCLE, LIST_STYLE_TYPE_CIRCLE },
		{ SQUARE, LIST_STYLE_TYPE_SQUARE },
		{ DECIMAL, LIST_STYLE_TYPE_DECIMAL },
		{ DECIMAL_LEADING_ZERO, LIST_STYLE_TYPE_DECIMAL_LEADING_ZERO },
		{ LOWER_ROMAN, LIST_STYLE_TYPE_LOWER_ROMAN },
		{ UPPER_ROMAN, LIST_STYLE_TYPE_UPPER_ROMAN },
		{ LOWER_GREEK, LIST_STYLE_TYPE_LOWER_GREEK },
		{ LOWER_LATIN, LIST_STYLE_TYPE_LOWER_LATIN },
		{ UPPER_LATIN, LIST_STYLE_TYPE_UPPER_LATIN },
		{ ARMENIAN, LIST_STYLE_TYPE_ARMENIAN },
		{ GEORGIAN, LIST_STYLE_TYPE_GEORGIAN },
		{ LOWER_ALPHA, LIST_STYLE_TYPE_LOWER_ALPHA },
		{ UPPER_ALPHA, LIST_STYLE_TYPE_UPPER_ALPHA },
		{ NONE, LIST_STYLE_TYPE_NONE },
		{ BINARY, LIST_STYLE_TYPE_BINARY },
		{ OCTAL, LIST_STYLE_TYPE_OCTAL},
		{ LOWER_HEXADECIMAL, LIST_STYLE_TYPE_LOWER_HEXADECIMAL },
		{ UPPER_HEXADECIMAL, LIST_STYLE_TYPE_UPPER_HEXADECIMAL },
		{ ARABIC_INDIC, LIST_STYLE_TYPE_ARABIC_INDIC },
		{ LOWER_ARMENIAN, LIST_STYLE_TYPE_LOWER_ARMENIAN },
		{ UPPER_ARMENIAN, LIST_STYLE_TYPE_UPPER_ARMENIAN },
		{ BENGALI, LIST_STYLE_TYPE_BENGALI },
		{ CAMBODIAN, LIST_STYLE_TYPE_CAMBODIAN },
		{ KHMER, LIST_STYLE_TYPE_KHMER },
		{ CJK_DECIMAL, LIST_STYLE_TYPE_CJK_DECIMAL },
		{ DEVANAGARI, LIST_STYLE_TYPE_DEVANAGARI },
		{ GUJARATI, LIST_STYLE_TYPE_GUJARATI },
		{ GURMUKHI, LIST_STYLE_TYPE_GURMUKHI },
		{ HEBREW, LIST_STYLE_TYPE_HEBREW },
		{ KANNADA, LIST_STYLE_TYPE_KANNADA },
		{ LAO, LIST_STYLE_TYPE_LAO },
		{ MALAYALAM, LIST_STYLE_TYPE_MALAYALAM },
		{ MONGOLIAN, LIST_STYLE_TYPE_MONGOLIAN },
		{ MYANMAR, LIST_STYLE_TYPE_MYANMAR },
		{ ORIYA, LIST_STYLE_TYPE_ORIYA },
		{ PERSIAN, LIST_STYLE_TYPE_PERSIAN },
		{ TAMIL, LIST_STYLE_TYPE_TAMIL },
		{ TELUGU, LIST_STYLE_TYPE_TELUGU },
		{ THAI, LIST_STYLE_TYPE_THAI },
		{ TIBETAN, LIST_STYLE_TYPE_TIBETAN },
		{ CJK_EARTHLY_BRANCH, LIST_STYLE_TYPE_CJK_EARTHLY_BRANCH },
		{ CJK_HEAVENLY_STEM, LIST_STYLE_TYPE_CJK_HEAVENLY_STEM },
		{ HIAGANA, LIST_STYLE_TYPE_HIAGANA },
		{ HIAGANA_IROHA, LIST_STYLE_TYPE_HIAGANA_IROHA },
		{ KATAKANA, LIST_STYLE_TYPE_KATAKANA },
		{ KATAKANA_IROHA, LIST_STYLE_TYPE_KATAKANA_IROHA },
		{ JAPANESE_INFORMAL, LIST_STYLE_TYPE_JAPANESE_INFORMAL },
		{ JAPANESE_FORMAL, LIST_STYLE_TYPE_JAPANESE_FORMAL },
		{ KOREAN_HANGUL_FORMAL, LIST_STYLE_TYPE_KOREAN_HANGUL_FORMAL },
		{ KOREAN_HANJA_INFORMAL, LIST_STYLE_TYPE_KOREAN_HANJA_INFORMAL },
		{ KOREAN_HANJA_FORMAL, LIST_STYLE_TYPE_KOREAN_HANJA_FORMAL }
	};

	for (midx = 0; midx < MAP_ENTRIES; midx++) {
		if ((lwc_string_caseless_isequal(
				ident->idata,
				c->strings[mapping[midx].stringid],
				&match) == lwc_error_ok && match)) {
			*value = mapping[midx].value;
			return CSS_OK;
		}
	}

	for (midx = 0; midx < (int) (sizeof(others) / sizeof(*others)); midx++) {
		if (lwc_string_length(ident->idata) ==
				strlen(others[midx].name) &&
				strncasecmp(lwc_string_data(ident->idata),
				others[midx].name,
				strlen(others[midx].name)) == 0) {
			*value = others[midx].value;
			return CSS_OK;
		}
	}

	return CSS_INVALID;
}



/**
 * Parse border-{top,right,bottom,left} shorthand
 *
 * \param c	  Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx	  Pointer to vector iteration context
 * \param side	  The side we're parsing for
 * \param result  Pointer to location to receive resulting style
 * \return CSS_OK on success,
 *	   CSS_NOMEM on memory exhaustion,
 *	   CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *		   If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_border_side(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result, enum border_side_e side)
{
	int32_t orig_ctx = *ctx;
	int prev_ctx;
	const css_token *token;
	css_error error = CSS_OK;
	bool color = true;
	bool style = true;
	bool width = true;
	css_style *color_style;
	css_style *style_style;
	css_style *width_style;
	enum flag_value flag_value;

	/* Firstly, handle CSS-wide keywords */
	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL)
		return CSS_INVALID;

	flag_value = get_css_flag_value(c, token);

	if (flag_value != FLAG_VALUE__NONE) {
		error = css_stylesheet_style_flag_value(result, flag_value,
				CSS_PROP_BORDER_TOP_COLOR + side);
		if (error != CSS_OK)
			return error;

		error = css_stylesheet_style_flag_value(result, flag_value,
				CSS_PROP_BORDER_TOP_STYLE + side);
		if (error != CSS_OK)
			return error;

		error = css_stylesheet_style_flag_value(result, flag_value,
				CSS_PROP_BORDER_TOP_WIDTH + side);
		if (error == CSS_OK)
			parserutils_vector_iterate(vector, ctx);

		return error;
	}

	/* allocate styles */
	error = css__stylesheet_style_create(c->sheet, &color_style);
	if (error != CSS_OK)
		return error;

	error = css__stylesheet_style_create(c->sheet, &style_style);
	if (error != CSS_OK) {
		css__stylesheet_style_destroy(color_style);
		return error;
	}

	error = css__stylesheet_style_create(c->sheet, &width_style);
	if (error != CSS_OK) {
		css__stylesheet_style_destroy(color_style);
		css__stylesheet_style_destroy(style_style);
		return error;
	}

	/* Attempt to parse the various longhand properties */
	do {
		prev_ctx = *ctx;
		error = CSS_OK;

		/* CSS-wide keywords can't be mixed with other values */
		token = parserutils_vector_peek(vector, *ctx);
		if (token != NULL && is_css_flag_value(c, token)) {
			error = CSS_INVALID;
			goto css__parse_border_side_cleanup;
		}

		/* Try each property parser in turn, but only if we
		 * haven't already got a value for this property.
		 */
		if ((color) &&
		    (error = css__parse_border_side_color(c, vector, ctx,
			     color_style, CSS_PROP_BORDER_TOP_COLOR + side)) == CSS_OK) {
			color = false;
		} else if ((style) &&
			   (error = css__parse_border_side_style(c, vector, ctx,
				    style_style, CSS_PROP_BORDER_TOP_STYLE + side)) == CSS_OK) {
			style = false;
		} else if ((width) &&
			   (error = css__parse_border_side_width(c, vector, ctx,
				    width_style, CSS_PROP_BORDER_TOP_WIDTH + side)) == CSS_OK) {
			width = false;
		}

		if (error == CSS_OK) {
			consumeWhitespace(vector, ctx);

			token = parserutils_vector_peek(vector, *ctx);
		} else {
			/* Forcibly cause loop to exit */
			token = NULL;
		}
	} while (*ctx != prev_ctx && token != NULL);

	if (style) {
		error = css__stylesheet_style_appendOPV(style_style,
				CSS_PROP_BORDER_TOP_STYLE + side, 0,
				BORDER_STYLE_NONE);
		if (error != CSS_OK)
			goto css__parse_border_side_cleanup;
	}

	if (width) {
		error = css__stylesheet_style_appendOPV(width_style,
				CSS_PROP_BORDER_TOP_WIDTH + side, 0,
				BORDER_WIDTH_MEDIUM);
		if (error != CSS_OK)
			goto css__parse_border_side_cleanup;
	}

	if (color) {
		error = css__stylesheet_style_appendOPV(color_style,
				CSS_PROP_BORDER_TOP_COLOR + side, 0,
				BORDER_COLOR_CURRENT_COLOR);
		if (error != CSS_OK)
			goto css__parse_border_side_cleanup;
	}

	error = css__stylesheet_merge_style(result, color_style);
	if (error != CSS_OK)
		goto css__parse_border_side_cleanup;

	error = css__stylesheet_merge_style(result, style_style);
	if (error != CSS_OK)
		goto css__parse_border_side_cleanup;

	error = css__stylesheet_merge_style(result, width_style);

css__parse_border_side_cleanup:
	css__stylesheet_style_destroy(color_style);
	css__stylesheet_style_destroy(style_style);
	css__stylesheet_style_destroy(width_style);

	if (error != CSS_OK)
		*ctx = orig_ctx;

	return error;
}

/** Find a colour by its name for css__read_colour(). */
static bool find_colour(void *pw, const char *name, size_t length,
		uint32_t *colour)
{
	lwc_string *string;
	css_error error;

	if (lwc_intern_string(name, length, &string) != lwc_error_ok)
		return false;
	error = css__parse_named_colour(pw, string, colour);
	lwc_string_unref(string);
	return error == CSS_OK;
}

/**
 * Parse a colour that is a function.
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Place after the name of the function, updated
 * \param token   The name of the function
 * \param value   Updated to the kind of colour
 * \param result  Updated to the colour
 * \return CSS_OK on success, CSS_INVALID if it is not a colour
 */
static css_error parse_colour_function(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		const css_token *token, uint16_t *value, uint32_t *result)
{
	char text[1024];
	size_t length = 0, size;
	bool value_before = false;
	int depth = 0;

	for (; token != NULL; token = parserutils_vector_iterate(vector,
			ctx)) {
		if (token->type == CSS_TOKEN_S) {
			text[length++] = ' ';
		} else if (token->idata != NULL) {
			size = lwc_string_length(token->idata);
			if (length + size + 5 > sizeof(text))
				return CSS_INVALID;
			if (value_before && token->type != CSS_TOKEN_CHAR)
				text[length++] = ' ';
			value_before = token->type != CSS_TOKEN_CHAR &&
					token->type != CSS_TOKEN_FUNCTION;
			if (token->type == CSS_TOKEN_HASH)
				text[length++] = '#';
			memcpy(text + length, lwc_string_data(token->idata),
					size);
			length += size;
			if (token->type == CSS_TOKEN_PERCENTAGE)
				text[length++] = '%';
			if (token->type == CSS_TOKEN_FUNCTION)
				text[length++] = '(';
		}
		if (length + 5 > sizeof(text))
			return CSS_INVALID;
		if (token->type == CSS_TOKEN_FUNCTION ||
				tokenIsChar(token, '('))
			depth++;
		if (tokenIsChar(token, ')') && --depth == 0)
			break;
	}
	while (depth-- > 0 && length < sizeof(text))
		text[length++] = ')';
	switch (css__read_colour(text, length, find_colour, c, result)) {
	case COLOUR_WRONG:
		return CSS_INVALID;
	case COLOUR_CURRENT:
		*value = COLOR_CURRENT_COLOR;
		return CSS_OK;
	default:
		*value = COLOR_SET;
		return CSS_OK;
	}
}

/**
 * Parse a colour specifier
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context
 * \param value   Pointer to location to receive value
 * \param result  Pointer to location to receive result (AARRGGBB)
 * \return CSS_OK      on success,
 *         CSS_INVALID if the input is invalid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *                 If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_colour_specifier(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		uint16_t *value, uint32_t *result)
{
	int32_t orig_ctx = *ctx;
	const css_token *token;
	bool match;
	css_error error;

	consumeWhitespace(vector, ctx);

	/* IDENT(<colour name>) |
	 * HASH(rgb | rgba | rrggbb | rrggbbaa) |
	 * FUNCTION(rgb) [ [ NUMBER | PERCENTAGE ] ',' ] {3} ')'
	 * FUNCTION(rgba) [ [ NUMBER | PERCENTAGE ] ',' ] {4} ')'
	 * FUNCTION(hsl) ANGLE ',' PERCENTAGE ',' PERCENTAGE  ')'
	 * FUNCTION(hsla) ANGLE ',' PERCENTAGE ',' PERCENTAGE ',' NUMBER ')'
	 *
	 * For quirks, NUMBER | DIMENSION | IDENT, too
	 * I.E. "123456" -> NUMBER, "1234f0" -> DIMENSION, "f00000" -> IDENT
	 */
	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || (token->type != CSS_TOKEN_IDENT &&
			token->type != CSS_TOKEN_HASH &&
			token->type != CSS_TOKEN_FUNCTION)) {
		if (c->sheet->quirks_allowed == false ||
				token == NULL ||
				(token->type != CSS_TOKEN_NUMBER &&
				token->type != CSS_TOKEN_DIMENSION))
			goto invalid;
	}

	if (token->type == CSS_TOKEN_IDENT) {
		if ((lwc_string_caseless_isequal(
				token->idata, c->strings[TRANSPARENT],
				&match) == lwc_error_ok && match)) {
			*value = COLOR_TRANSPARENT;
			*result = 0; /* black transparent */
			return CSS_OK;
		} else if ((lwc_string_caseless_isequal(
				token->idata, c->strings[CURRENTCOLOR],
				&match) == lwc_error_ok && match)) {
			*value = COLOR_CURRENT_COLOR;
			*result = 0;
			return CSS_OK;
		}

		error = css__parse_named_colour(c, token->idata, result);
		if (error != CSS_OK && c->sheet->quirks_allowed) {
			error = css__parse_hash_colour(token->idata, result);
			if (error == CSS_OK)
				c->sheet->quirks_used = true;
		}

		if (error != CSS_OK)
			goto invalid;
	} else if (token->type == CSS_TOKEN_HASH) {
		error = css__parse_hash_colour(token->idata, result);
		if (error != CSS_OK)
			goto invalid;
	} else if (c->sheet->quirks_allowed &&
			token->type == CSS_TOKEN_NUMBER) {
		error = css__parse_hash_colour(token->idata, result);
		if (error == CSS_OK)
			c->sheet->quirks_used = true;
		else
			goto invalid;
	} else if (c->sheet->quirks_allowed &&
			token->type == CSS_TOKEN_DIMENSION) {
		error = css__parse_hash_colour(token->idata, result);
		if (error == CSS_OK)
			c->sheet->quirks_used = true;
		else
			goto invalid;
	} else if (token->type == CSS_TOKEN_FUNCTION) {
		error = parse_colour_function(c, vector, ctx, token, value,
				result);
		if (error != CSS_OK)
			goto invalid;
		return CSS_OK;
	}

	*value = COLOR_SET;

	return CSS_OK;

invalid:
	*ctx = orig_ctx;
	return CSS_INVALID;
}

/**
 * Parse a named colour
 *
 * \param c       Parsing context
 * \param data    Colour name string
 * \param result  Pointer to location to receive result
 * \return CSS_OK      on success,
 *         CSS_INVALID if the colour name is unknown
 */
css_error css__parse_named_colour(css_language *c, lwc_string *data,
		uint32_t *result)
{
	static const uint32_t colourmap[LAST_COLOUR + 1 - FIRST_COLOUR] = {
		0xfff0f8ff, /* ALICEBLUE */
		0xfffaebd7, /* ANTIQUEWHITE */
		0xff00ffff, /* AQUA */
		0xff7fffd4, /* AQUAMARINE */
		0xfff0ffff, /* AZURE */
		0xfff5f5dc, /* BEIGE */
		0xffffe4c4, /* BISQUE */
		0xff000000, /* BLACK */
		0xffffebcd, /* BLANCHEDALMOND */
		0xff0000ff, /* BLUE */
		0xff8a2be2, /* BLUEVIOLET */
		0xffa52a2a, /* BROWN */
		0xffdeb887, /* BURLYWOOD */
		0xff5f9ea0, /* CADETBLUE */
		0xff7fff00, /* CHARTREUSE */
		0xffd2691e, /* CHOCOLATE */
		0xffff7f50, /* CORAL */
		0xff6495ed, /* CORNFLOWERBLUE */
		0xfffff8dc, /* CORNSILK */
		0xffdc143c, /* CRIMSON */
		0xff00ffff, /* CYAN */
		0xff00008b, /* DARKBLUE */
		0xff008b8b, /* DARKCYAN */
		0xffb8860b, /* DARKGOLDENROD */
		0xffa9a9a9, /* DARKGRAY */
		0xff006400, /* DARKGREEN */
		0xffa9a9a9, /* DARKGREY */
		0xffbdb76b, /* DARKKHAKI */
		0xff8b008b, /* DARKMAGENTA */
		0xff556b2f, /* DARKOLIVEGREEN */
		0xffff8c00, /* DARKORANGE */
		0xff9932cc, /* DARKORCHID */
		0xff8b0000, /* DARKRED */
		0xffe9967a, /* DARKSALMON */
		0xff8fbc8f, /* DARKSEAGREEN */
		0xff483d8b, /* DARKSLATEBLUE */
		0xff2f4f4f, /* DARKSLATEGRAY */
		0xff2f4f4f, /* DARKSLATEGREY */
		0xff00ced1, /* DARKTURQUOISE */
		0xff9400d3, /* DARKVIOLET */
		0xffff1493, /* DEEPPINK */
		0xff00bfff, /* DEEPSKYBLUE */
		0xff696969, /* DIMGRAY */
		0xff696969, /* DIMGREY */
		0xff1e90ff, /* DODGERBLUE */
		0xffd19275, /* FELDSPAR */
		0xffb22222, /* FIREBRICK */
		0xfffffaf0, /* FLORALWHITE */
		0xff228b22, /* FORESTGREEN */
		0xffff00ff, /* FUCHSIA */
		0xffdcdcdc, /* GAINSBORO */
		0xfff8f8ff, /* GHOSTWHITE */
		0xffffd700, /* GOLD */
		0xffdaa520, /* GOLDENROD */
		0xff808080, /* GRAY */
		0xff008000, /* GREEN */
		0xffadff2f, /* GREENYELLOW */
		0xff808080, /* GREY */
		0xfff0fff0, /* HONEYDEW */
		0xffff69b4, /* HOTPINK */
		0xffcd5c5c, /* INDIANRED */
		0xff4b0082, /* INDIGO */
		0xfffffff0, /* IVORY */
		0xfff0e68c, /* KHAKI */
		0xffe6e6fa, /* LAVENDER */
		0xfffff0f5, /* LAVENDERBLUSH */
		0xff7cfc00, /* LAWNGREEN */
		0xfffffacd, /* LEMONCHIFFON */
		0xffadd8e6, /* LIGHTBLUE */
		0xfff08080, /* LIGHTCORAL */
		0xffe0ffff, /* LIGHTCYAN */
		0xfffafad2, /* LIGHTGOLDENRODYELLOW */
		0xffd3d3d3, /* LIGHTGRAY */
		0xff90ee90, /* LIGHTGREEN */
		0xffd3d3d3, /* LIGHTGREY */
		0xffffb6c1, /* LIGHTPINK */
		0xffffa07a, /* LIGHTSALMON */
		0xff20b2aa, /* LIGHTSEAGREEN */
		0xff87cefa, /* LIGHTSKYBLUE */
		0xff8470ff, /* LIGHTSLATEBLUE */
		0xff778899, /* LIGHTSLATEGRAY */
		0xff778899, /* LIGHTSLATEGREY */
		0xffb0c4de, /* LIGHTSTEELBLUE */
		0xffffffe0, /* LIGHTYELLOW */
		0xff00ff00, /* LIME */
		0xff32cd32, /* LIMEGREEN */
		0xfffaf0e6, /* LINEN */
		0xffff00ff, /* MAGENTA */
		0xff800000, /* MAROON */
		0xff66cdaa, /* MEDIUMAQUAMARINE */
		0xff0000cd, /* MEDIUMBLUE */
		0xffba55d3, /* MEDIUMORCHID */
		0xff9370db, /* MEDIUMPURPLE */
		0xff3cb371, /* MEDIUMSEAGREEN */
		0xff7b68ee, /* MEDIUMSLATEBLUE */
		0xff00fa9a, /* MEDIUMSPRINGGREEN */
		0xff48d1cc, /* MEDIUMTURQUOISE */
		0xffc71585, /* MEDIUMVIOLETRED */
		0xff191970, /* MIDNIGHTBLUE */
		0xfff5fffa, /* MINTCREAM */
		0xffffe4e1, /* MISTYROSE */
		0xffffe4b5, /* MOCCASIN */
		0xffffdead, /* NAVAJOWHITE */
		0xff000080, /* NAVY */
		0xfffdf5e6, /* OLDLACE */
		0xff808000, /* OLIVE */
		0xff6b8e23, /* OLIVEDRAB */
		0xffffa500, /* ORANGE */
		0xffff4500, /* ORANGERED */
		0xffda70d6, /* ORCHID */
		0xffeee8aa, /* PALEGOLDENROD */
		0xff98fb98, /* PALEGREEN */
		0xffafeeee, /* PALETURQUOISE */
		0xffdb7093, /* PALEVIOLETRED */
		0xffffefd5, /* PAPAYAWHIP */
		0xffffdab9, /* PEACHPUFF */
		0xffcd853f, /* PERU */
		0xffffc0cb, /* PINK */
		0xffdda0dd, /* PLUM */
		0xffb0e0e6, /* POWDERBLUE */
		0xff800080, /* PURPLE */
		0xffff0000, /* RED */
		0xffbc8f8f, /* ROSYBROWN */
		0xff4169e1, /* ROYALBLUE */
		0xff8b4513, /* SADDLEBROWN */
		0xfffa8072, /* SALMON */
		0xfff4a460, /* SANDYBROWN */
		0xff2e8b57, /* SEAGREEN */
		0xfffff5ee, /* SEASHELL */
		0xffa0522d, /* SIENNA */
		0xffc0c0c0, /* SILVER */
		0xff87ceeb, /* SKYBLUE */
		0xff6a5acd, /* SLATEBLUE */
		0xff708090, /* SLATEGRAY */
		0xff708090, /* SLATEGREY */
		0xfffffafa, /* SNOW */
		0xff00ff7f, /* SPRINGGREEN */
		0xff4682b4, /* STEELBLUE */
		0xffd2b48c, /* TAN */
		0xff008080, /* TEAL */
		0xffd8bfd8, /* THISTLE */
		0xffff6347, /* TOMATO */
		0xff40e0d0, /* TURQUOISE */
		0xffee82ee, /* VIOLET */
		0xffd02090, /* VIOLETRED */
		0xfff5deb3, /* WHEAT */
		0xffffffff, /* WHITE */
		0xfff5f5f5, /* WHITESMOKE */
		0xffffff00, /* YELLOW */
		0xff9acd32  /* YELLOWGREEN */
	};
	/** Legacy system colour mapping */
	static const int deprecatedmap[LAST_DEPRECATEDCOLOUR + 1 - FIRST_DEPRECATEDCOLOUR] = {
		BUTTONBORDER, /* ACTIVEBORDER */
		CANVAS, /* ACTIVECAPTION */
		CANVAS, /* APPWORKSPACE */
		CANVAS, /* BACKGROUND */
		BUTTONFACE, /* BUTTONHIGHLIGHT */
		BUTTONFACE, /* BUTTONSHADOW */
		CANVASTEXT, /* CAPTIONTEXT */
		BUTTONBORDER, /* INACTIVEBORDER */
		CANVAS, /* INACTIVECAPTION */
		GRAYTEXT, /* INACTIVECAPTIONTEXT */
		CANVAS, /* INFOBACKGROUND */
		CANVASTEXT, /* INFOTEXT */
		CANVAS, /* MENU */
		CANVASTEXT, /* MENUTEXT */
		CANVAS, /* SCROLLBAR */
		BUTTONBORDER, /* THREEDDARKSHADOW */
		BUTTONFACE, /* THREEDFACE */
		BUTTONBORDER, /* THREEDHIGHLIGHT */
		BUTTONBORDER, /* THREEDLIGHTSHADOW */
		BUTTONBORDER, /* THREEDSHADOW */
		CANVAS, /* WINDOW */
		BUTTONBORDER, /* WINDOWFRAME */
		CANVASTEXT, /* WINDOWTEXT */
	};
	int i;
	bool match;

	/* try to match a named colour */
	for (i = FIRST_COLOUR; i <= LAST_COLOUR; i++) {
		if (lwc_string_caseless_isequal(data, c->strings[i], &match) ==
		    lwc_error_ok &&
		    match) {
			/* Known named colour */
			*result = colourmap[i - FIRST_COLOUR];
			return CSS_OK;
		}
	}

	/* map deprecated system colours to current system colours */
	for (i = FIRST_DEPRECATEDCOLOUR; i <= LAST_DEPRECATEDCOLOUR; i++) {
		if (lwc_string_caseless_isequal(data, c->strings[i], &match) ==
		    lwc_error_ok &&
		    match) {
			/* Known legacy system named colour */
			data = c->strings[deprecatedmap[i - FIRST_DEPRECATEDCOLOUR]];
			break;
		}
	}

	/* attempt to get client to map colour */
	if (c->sheet->color != NULL)
		return c->sheet->color(c->sheet->color_pw, data, result);

	/* Invalid colour name */
	return CSS_INVALID;
}

/**
 * Parse a hash colour (#rgb, #rgba, #rrggbb or #rrggbbaa)
 *
 * \param data    Pointer to colour string
 * \param result  Pointer to location to receive result (AARRGGBB)
 * \return CSS_OK      on success,
 *         CSS_INVALID if the input is invalid
 */
css_error css__parse_hash_colour(lwc_string *data, uint32_t *result)
{
	uint8_t r = 0, g = 0, b = 0, a = 0xff;
	size_t len = lwc_string_length(data);
	const char *input = lwc_string_data(data);

	switch (len) {
	case 4:
		if (!isHex(input[3])) {
			return CSS_INVALID;
		}
		a = charToHex(input[3]);
		a |= (a << 4);
		/* Fall through */
	case 3:
		if (!isHex(input[0]) || !isHex(input[1]) || !isHex(input[2])) {
			return CSS_INVALID;
		}
		r = charToHex(input[0]);
		g = charToHex(input[1]);
		b = charToHex(input[2]);

		r |= (r << 4);
		g |= (g << 4);
		b |= (b << 4);
		break;
	case 8:
		if (!isHex(input[6]) || !isHex(input[7])) {
			return CSS_INVALID;
		}
		a = (charToHex(input[6]) << 4);
		a |= charToHex(input[7]);
		/* Fall through */
	case 6:
		if (!isHex(input[0]) || !isHex(input[1]) ||
		    !isHex(input[2]) || !isHex(input[3]) ||
		    !isHex(input[4]) || !isHex(input[5])) {
			return CSS_INVALID;
		}
		r = (charToHex(input[0]) << 4);
		r |= charToHex(input[1]);
		g = (charToHex(input[2]) << 4);
		g |= charToHex(input[3]);
		b = (charToHex(input[4]) << 4);
		b |= charToHex(input[5]);
		break;
	default:
		return CSS_INVALID;
	}

	*result = ((unsigned)a << 24) | (r << 16) | (g << 8) | b;

	return CSS_OK;
}

/**
 * Parse a unit specifier
 *
 * \param c             Parsing context
 * \param vector        Vector of tokens to process
 * \param ctx           Pointer to current vector iteration context
 * \param default_unit  The default unit to use if none specified
 * \param length        Pointer to location to receive length
 * \param unit          Pointer to location to receive unit
 * \return CSS_OK      on success,
 *         CSS_INVALID if the tokens do not form a valid unit
 *
 * Post condition: \a *ctx is updated with the next token to process
 *                 If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_unit_specifier(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		uint32_t default_unit,
		css_fixed *length, uint32_t *unit)
{
	int32_t orig_ctx = *ctx;
	const css_token *token;
	css_fixed num;
	size_t consumed = 0;
	css_error error;

	consumeWhitespace(vector, ctx);

	if (css__is_calc(c, parserutils_vector_peek(vector, *ctx))) {
		error = css__parse_calc_now(c, vector, ctx, length, unit);
		if (error == CSS_OK && *unit == UNIT_CALC_NUMBER)
			error = CSS_INVALID;
		if (error != CSS_OK)
			*ctx = orig_ctx;
		return error;
	}

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || (token->type != CSS_TOKEN_DIMENSION &&
			token->type != CSS_TOKEN_NUMBER &&
			token->type != CSS_TOKEN_PERCENTAGE)) {
		*ctx = orig_ctx;
		return CSS_INVALID;
	}

	num = css__number_from_lwc_string(token->idata, false, &consumed);

	if (token->type == CSS_TOKEN_DIMENSION) {
		size_t len = lwc_string_length(token->idata);
		const char *data = lwc_string_data(token->idata);
		uint32_t temp_unit = CSS_UNIT_PX;

		error = css__parse_unit_keyword(data + consumed, len - consumed,
				&temp_unit);
		if (error != CSS_OK) {
			*ctx = orig_ctx;
			return error;
		}

		*unit = temp_unit;
	} else if (token->type == CSS_TOKEN_NUMBER) {
		/* Non-zero values are permitted in quirks mode */
		if (num != 0) {
			if (c->sheet->quirks_allowed) {
				c->sheet->quirks_used = true;
			} else {
				*ctx = orig_ctx;
				return CSS_INVALID;
			}
		}

		*unit = default_unit;

		if (c->sheet->quirks_allowed) {
			/* Also, in quirks mode, we need to cater for
			 * dimensions separated from their units by whitespace
			 * (e.g. "0 px")
			 */
			int32_t temp_ctx = *ctx;
			uint32_t temp_unit;

			consumeWhitespace(vector, &temp_ctx);

			/* Try to parse the unit keyword, ignoring errors */
			token = parserutils_vector_iterate(vector, &temp_ctx);
			if (token != NULL && token->type == CSS_TOKEN_IDENT) {
				error = css__parse_unit_keyword(
						lwc_string_data(token->idata),
						lwc_string_length(token->idata),
						&temp_unit);
				if (error == CSS_OK) {
					c->sheet->quirks_used = true;
					*ctx = temp_ctx;
					*unit = temp_unit;
				}
			}
		}
	} else {
		/* Percentage -- number must be entire token data */
		if (consumed != lwc_string_length(token->idata)) {
			*ctx = orig_ctx;
			return CSS_INVALID;
		}
		*unit = UNIT_PCT;
	}

	*length = num;

	return CSS_OK;
}

/**
 * Parse a unit keyword
 *
 * \param ptr   Pointer to keyword string
 * \param len   Length, in bytes, of string
 * \param unit  Pointer to location to receive computed unit
 * \return CSS_OK      on success,
 *         CSS_INVALID on encountering an unknown keyword
 */
css_error css__parse_unit_keyword(const char *ptr, size_t len, uint32_t *unit)
{
	/* The small, large and dynamic sizes of the window are all the same */
	if (len >= 3 && strchr("sSlLdD", ptr[0]) != NULL &&
			(ptr[1] == 'v' || ptr[1] == 'V'))
		return css__parse_unit_keyword(ptr + 1, len - 1, unit);

	if (len == 4) {
		if (strncasecmp(ptr, "grad", 4) == 0)
			*unit = UNIT_GRAD;
		else if (strncasecmp(ptr, "turn", 4) == 0)
			*unit = UNIT_TURN;
		else if (strncasecmp(ptr, "dppx", 4) == 0)
			*unit = UNIT_DPPX;
		else if (strncasecmp(ptr, "dpcm", 4) == 0)
			*unit = UNIT_DPCM;
		else if (strncasecmp(ptr, "vmin", 4) == 0)
			*unit = UNIT_VMIN;
		else if (strncasecmp(ptr, "vmax", 4) == 0)
			*unit = UNIT_VMAX;
		else if (strncasecmp(ptr, "rcap", 4) == 0)
			*unit = UNIT_RCAP;
		else
			return CSS_INVALID;
	} else if (len == 3) {
		if (strncasecmp(ptr, "kHz", 3) == 0)
			*unit = UNIT_KHZ;
		else if (strncasecmp(ptr, "deg", 3) == 0)
			*unit = UNIT_DEG;
		else if (strncasecmp(ptr, "rad", 3) == 0)
			*unit = UNIT_RAD;
		else if (strncasecmp(ptr, "rem", 3) == 0)
			*unit = UNIT_REM;
		else if (strncasecmp(ptr, "dpi", 3) == 0)
			*unit = UNIT_DPI;
		else if (strncasecmp(ptr, "rlh", 3) == 0)
			*unit = UNIT_RLH;
		else if (strncasecmp(ptr, "cap", 3) == 0)
			*unit = UNIT_CAP;
		else if (strncasecmp(ptr, "rex", 3) == 0)
			*unit = UNIT_REX;
		else if (strncasecmp(ptr, "rch", 3) == 0)
			*unit = UNIT_RCH;
		else if (strncasecmp(ptr, "ric", 3) == 0)
			*unit = UNIT_REM;
		else
			return CSS_INVALID;
	} else if (len == 2) {
		if (strncasecmp(ptr, "Hz", 2) == 0)
			*unit = UNIT_HZ;
		else if (strncasecmp(ptr, "ms", 2) == 0)
			*unit = UNIT_MS;
		else if (strncasecmp(ptr, "px", 2) == 0)
			*unit = UNIT_PX;
		else if (strncasecmp(ptr, "ex", 2) == 0)
			*unit = UNIT_EX;
		else if (strncasecmp(ptr, "em", 2) == 0)
			*unit = UNIT_EM;
		else if (strncasecmp(ptr, "in", 2) == 0)
			*unit = UNIT_IN;
		else if (strncasecmp(ptr, "cm", 2) == 0)
			*unit = UNIT_CM;
		else if (strncasecmp(ptr, "mm", 2) == 0)
			*unit = UNIT_MM;
		else if (strncasecmp(ptr, "pt", 2) == 0)
			*unit = UNIT_PT;
		else if (strncasecmp(ptr, "pc", 2) == 0)
			*unit = UNIT_PC;
		else if (strncasecmp(ptr, "ch", 2) == 0)
			*unit = UNIT_CH;
		else if (strncasecmp(ptr, "lh", 2) == 0)
			*unit = UNIT_LH;
		else if (strncasecmp(ptr, "vh", 2) == 0)
			*unit = UNIT_VH;
		else if (strncasecmp(ptr, "vw", 2) == 0)
			*unit = UNIT_VW;
		else if (strncasecmp(ptr, "vi", 2) == 0)
			*unit = UNIT_VI;
		else if (strncasecmp(ptr, "vb", 2) == 0)
			*unit = UNIT_VB;
		else if (strncasecmp(ptr, "ic", 2) == 0)
			*unit = UNIT_IC;
		else
			return CSS_INVALID;
	} else if (len == 1) {
		if (strncasecmp(ptr, "s", 1) == 0)
			*unit = UNIT_S;
		else if (strncasecmp(ptr, "q", 1) == 0)
			*unit = UNIT_Q;
		else if (strncasecmp(ptr, "x", 1) == 0)
			*unit = UNIT_DPPX;
		else
			return CSS_INVALID;
	} else
		return CSS_INVALID;

	return CSS_OK;
}

/**
 * Create a string from a list of IDENT/S tokens if the next token is IDENT
 * or references the next token's string if it is a STRING
 *
 * \param c          Parsing context
 * \param vector     Vector containing tokens
 * \param ctx        Vector iteration context
 * \param reserved   Callback to determine if an identifier is reserved
 * \param result     Pointer to location to receive resulting string
 * \return CSS_OK on success, appropriate error otherwise.
 *
 * Post condition: \a *ctx is updated with the next token to process
 *                 If the input is invalid, then \a *ctx remains unchanged.
 *
 *                 The resulting string's reference is passed to the caller
 */
css_error css__ident_list_or_string_to_string(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		bool (*reserved)(css_language *c, const css_token *ident),
		lwc_string **result)
{
	const css_token *token;

	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL)
		return CSS_INVALID;

	if (token->type == CSS_TOKEN_STRING) {
		token = parserutils_vector_iterate(vector, ctx);
		*result = lwc_string_ref(token->idata);
		return CSS_OK;
	} else	if(token->type == CSS_TOKEN_IDENT) {
		return css__ident_list_to_string(c, vector, ctx, reserved,
				result);
	}

	return CSS_INVALID;
}

/**
 * Create a string from a list of IDENT/S tokens
 *
 * \param c          Parsing context
 * \param vector     Vector containing tokens
 * \param ctx        Vector iteration context
 * \param reserved   Callback to determine if an identifier is reserved
 * \param result     Pointer to location to receive resulting string
 * \return CSS_OK on success, appropriate error otherwise.
 *
 * Post condition: \a *ctx is updated with the next token to process
 *                 If the input is invalid, then \a *ctx remains unchanged.
 *
 *                 The resulting string's reference is passed to the caller
 */
css_error css__ident_list_to_string(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		bool (*reserved)(css_language *c, const css_token *ident),
		lwc_string **result)
{
	int32_t orig_ctx = *ctx;
	const css_token *token;
	css_error error = CSS_OK;
	parserutils_buffer *buffer;
	parserutils_error perror;
	lwc_string *interned;
	lwc_error lerror;

	perror = parserutils_buffer_create(&buffer);
	if (perror != PARSERUTILS_OK)
		return css_error_from_parserutils_error(perror);

	/* We know this token exists, and is an IDENT */
	token = parserutils_vector_iterate(vector, ctx);

	/* Consume all subsequent IDENT or S tokens */
	while (token != NULL && (token->type == CSS_TOKEN_IDENT ||
			token->type == CSS_TOKEN_S)) {
		if (token->type == CSS_TOKEN_IDENT) {
			/* IDENT -- if reserved, reject style */
			if (reserved != NULL && reserved(c, token)) {
				error = CSS_INVALID;
				goto cleanup;
			}

			perror = parserutils_buffer_append(buffer,
					(const uint8_t *) lwc_string_data(token->idata),
					lwc_string_length(token->idata));
		} else {
			/* S */
			perror = parserutils_buffer_append(buffer,
					(const uint8_t *) " ", 1);
		}

		if (perror != PARSERUTILS_OK) {
			error = css_error_from_parserutils_error(perror);
			goto cleanup;
		}

		token = parserutils_vector_iterate(vector, ctx);
	}

	/* Rewind context by one step if we consumed an unacceptable token */
	if (token != NULL)
		*ctx = *ctx - 1;

	/* Strip trailing whitespace */
	while (buffer->length > 0 && buffer->data[buffer->length - 1] == ' ')
		buffer->length--;

	/* Intern the buffer contents */
	lerror = lwc_intern_string((char *) buffer->data, buffer->length, &interned);
	if (lerror != lwc_error_ok) {
		error = css_error_from_lwc_error(lerror);
		goto cleanup;
	}

	*result = interned;

cleanup:
	parserutils_buffer_destroy(buffer);

	if (error != CSS_OK)
		*ctx = orig_ctx;

	return error;
}

/**
 * Parse a comma separated list, converting to bytecode
 *
 * \param c          Parsing context
 * \param vector     Vector of tokens to process
 * \param ctx        Pointer to vector iteration context
 * \param reserved   Callback to determine if an identifier is reserved
 * \param get_value  Callback to retrieve bytecode value for a token
 * \param style      Pointer to output style
 * \return CSS_OK      on success,
 *         CSS_INVALID if the input is invalid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *                 If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__comma_list_to_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		bool (*reserved)(css_language *c, const css_token *ident),
		css_code_t (*get_value)(css_language *c, const css_token *token, bool first),
		css_style *result)
{
	int32_t orig_ctx = *ctx;
	int prev_ctx = orig_ctx;
	const css_token *token;
	bool first = true;
	css_error error = CSS_OK;

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL) {
		*ctx = orig_ctx;
		return CSS_INVALID;
	}

	while (token != NULL) {
		if (token->type == CSS_TOKEN_IDENT) {
			css_code_t value = get_value(c, token, first);

			if (reserved(c, token) == false) {
				lwc_string *str = NULL;
				uint32_t snumber;

				*ctx = prev_ctx;

				error = css__ident_list_to_string(c, vector, ctx,
						reserved, &str);
				if (error != CSS_OK)
					goto cleanup;

				error = css__stylesheet_string_add(c->sheet,
						str, &snumber);
				if (error != CSS_OK)
					goto cleanup;

				error = css__stylesheet_style_append(result,
						value);
				if (error != CSS_OK)
					goto cleanup;

				error = css__stylesheet_style_append(result,
						snumber);
				if (error != CSS_OK)
					goto cleanup;
			} else {
				error = css__stylesheet_style_append(result,
						value);
				if (error != CSS_OK)
					goto cleanup;
			}
		} else if (token->type == CSS_TOKEN_STRING) {
			css_code_t value = get_value(c, token, first);
			uint32_t snumber;

			error = css__stylesheet_string_add(c->sheet,
					lwc_string_ref(token->idata), &snumber);
			if (error != CSS_OK)
				goto cleanup;

			error = css__stylesheet_style_append(result, value);
			if (error != CSS_OK)
				goto cleanup;

			error = css__stylesheet_style_append(result, snumber);
			if (error != CSS_OK)
				goto cleanup;
		} else {
			error = CSS_INVALID;
			goto cleanup;
		}

		consumeWhitespace(vector, ctx);

		token = parserutils_vector_peek(vector, *ctx);
		if (token != NULL && tokenIsChar(token, ',')) {
			parserutils_vector_iterate(vector, ctx);

			consumeWhitespace(vector, ctx);

			token = parserutils_vector_peek(vector, *ctx);
			if (token == NULL || (token->type != CSS_TOKEN_IDENT &&
					token->type != CSS_TOKEN_STRING)) {
				error = CSS_INVALID;
				goto cleanup;
			}
		} else {
			break;
		}

		first = false;

		prev_ctx = *ctx;

		token = parserutils_vector_iterate(vector, ctx);
	}

cleanup:
	if (error != CSS_OK)
		*ctx = orig_ctx;

	return error;
}

/******************************************************************************/

/* CALC
 *
 * calc( <calc-sum> )
 *
 * where
 * <calc-sum> = <calc-product> [ [ '+' | '-' ] <calc-product> ]*
 *
 * where
 * <calc-product> = <calc-value> [ '*' <calc-value> | '/' <number> ]*
 *
 * where
 * <calc-value> = <number> | <dimension> | <percentage> | ( <calc-sum> )
 *
 *
 * Once a calc() expression is parsed, it generates into the bytecode as
 * an opV where the V is VALUE_IS_CALC, then a unit kind which is the
 * expected resolved type for the calc, and a string index.  The string is
 * another kind of bytecode, essentially it's a sequence of stack machine
 * operations which are one of the calc_opcodes enum.  They are:
 *
 * * CALC_PUSH_NUMBER (N)
 *   - takes a css_fixed and pushes it onto the operand stack
 * * CALC_PUSH_VALUE (V)
 *   - takes a css_fixed and a unit, and pushes them
 * * CALC_{ADD,SUBTRACT,MULTIPLY,DIVIDE} (+ - * /)
 *   - pop two values, perform the operation, push the result
 * * CALC_FINISH (=)
 *   - pop the top value from the stack and return it.
 *
 * As an example:
 *
 * calc(10px + (4rem / 2)) =>
 *   V 10 px
 *   V 4 rem
 *   N 2
 *   /
 *   +
 *   =
 */

/** Tell if a property has no negative values. */
static bool css__calc_not_negative(enum css_properties_e property)
{
	switch (property) {
	case CSS_PROP_WIDTH:
	case CSS_PROP_MIN_WIDTH:
	case CSS_PROP_MAX_WIDTH:
	case CSS_PROP_HEIGHT:
	case CSS_PROP_MIN_HEIGHT:
	case CSS_PROP_MAX_HEIGHT:
	case CSS_PROP_PADDING_TOP:
	case CSS_PROP_PADDING_RIGHT:
	case CSS_PROP_PADDING_BOTTOM:
	case CSS_PROP_PADDING_LEFT:
	case CSS_PROP_BORDER_TOP_WIDTH:
	case CSS_PROP_BORDER_RIGHT_WIDTH:
	case CSS_PROP_BORDER_BOTTOM_WIDTH:
	case CSS_PROP_BORDER_LEFT_WIDTH:
	case CSS_PROP_OUTLINE_WIDTH:
	case CSS_PROP_COLUMN_RULE_WIDTH:
	case CSS_PROP_COLUMN_WIDTH:
	case CSS_PROP_COLUMN_GAP:
	case CSS_PROP_ROW_GAP:
	case CSS_PROP_FLEX_BASIS:
	case CSS_PROP_FLEX_GROW:
	case CSS_PROP_FLEX_SHRINK:
	case CSS_PROP_FONT_SIZE:
	case CSS_PROP_LINE_HEIGHT:
		return true;
	default:
		return false;
	}
}

/** Change a finished expression so that its result is not negative. */
static css_error css__calc_clamp(parserutils_buffer *code, enum unit type)
{
	css_error error;

	code->length -= sizeof(css_code_t);
	error = css__calc_append(code, type == UNIT_CALC_NUMBER ?
			CALC_PUSH_NUMBER : CALC_PUSH_VALUE);
	if (error == CSS_OK)
		error = css__calc_append(code, 0);
	if (error == CSS_OK && type != UNIT_CALC_NUMBER)
		error = css__calc_append(code, type);
	if (error == CSS_OK)
		error = css__calc_append(code, CALC_MAX);
	if (error == CSS_OK)
		error = css__calc_append(code, CALC_FINISH);
	return error;
}

/* Documented in utils.h */
css_error css__parse_calc_now(css_language *c,
		const parserutils_vector *vector, int *ctx,
		css_fixed *value, uint32_t *unit)
{
	const css_token *name = parserutils_vector_iterate(vector, ctx);
	parserutils_buffer *code;
	lwc_string *expr;
	enum unit type;
	bool constant, percent;
	css_error error;

	if (css__is_calc(c, name) == false)
		return CSS_INVALID;
	if (parserutils_buffer_create(&code) != PARSERUTILS_OK)
		return CSS_NOMEM;
	error = css__math_arguments(c, name, vector, ctx, code);
	if (error == CSS_OK)
		error = css__calc_append(code, CALC_FINISH);
	if (error == CSS_OK)
		error = css__calc_type((const css_code_t *)(void *) code->data,
				&type, value, &constant, &percent);
	if (error == CSS_OK) {
		*unit = type;
		if (type == UNIT_PX && constant == false) {
			error = css_error_from_lwc_error(lwc_intern_string(
					(const char *) code->data,
					code->length, &expr));
			if (error == CSS_OK) {
				*value = css__calc_number(expr);
				*unit = percent ? UNIT_CALC_PCT :
						UNIT_CALC_LENGTH;
				lwc_string_unref(expr);
				if (*value == 0)
					error = CSS_NOMEM;
			}
		}
	}
	parserutils_buffer_destroy(code);
	return error;
}

/* Documented in utils.h */
css_error css__parse_calc(css_language *c,
		const parserutils_vector *vector, int *ctx,
		css_style *result,
		css_code_t OPV,
		uint32_t unit)
{
	int orig_ctx = *ctx;
	const css_token *token;
	css_error error = CSS_OK;
	css_style *calc_style = NULL;
	parserutils_buffer *calc_buffer = NULL;
	lwc_string *calc_expr = NULL;
	uint32_t expr_index = 0;
	css_code_t finish = CALC_FINISH;
	enum css_properties_e property = getOpcode(OPV);
	enum unit type;
	css_fixed value;
	bool constant, percent;

	token = parserutils_vector_peek(vector, *ctx - 1);
	if (token == NULL) {
		*ctx = orig_ctx;
		return CSS_INVALID;
	}

	if (parserutils_buffer_create(&calc_buffer) != PARSERUTILS_OK) {
		/* Since &calc_buffer is valid, the only error case is NONMEM */
		*ctx = orig_ctx;
		return CSS_NOMEM;
	}

	error = css__stylesheet_style_create(c->sheet, &calc_style);
	if (error != CSS_OK)
		goto cleanup;

	error = css__stylesheet_style_append(calc_style, OPV);
	if (error != CSS_OK)
		goto cleanup;

	error = css__stylesheet_style_append(calc_style, (css_code_t) unit);
	if (error != CSS_OK)
		goto cleanup;

	error = css__math_arguments(c, token, vector, ctx, calc_buffer);
	if (error != CSS_OK)
		goto cleanup;

	/* Append the indicator that the calc is finished */
	error = css_error_from_parserutils_error(
		parserutils_buffer_append(calc_buffer, (const uint8_t *)&finish, sizeof(finish))
	);
	if (error != CSS_OK)
		goto cleanup;

	error = css__calc_type((const css_code_t *)(void *) calc_buffer->data,
			&type, &value, &constant, &percent);
	if (error == CSS_OK && (type == UNIT_CALC_NUMBER ? unit !=
			UNIT_CALC_NUMBER && unit != UNIT_CALC_ANY :
			unit == UNIT_CALC_NUMBER))
		error = CSS_INVALID;
	if (error == CSS_OK && type != UNIT_CALC_NUMBER && ((percent ?
			UNIT_PCT : (uint32_t) type) &
			property_unit_mask[property]) == 0)
		error = CSS_INVALID;
	if (error == CSS_OK && css__calc_not_negative(property))
		error = css__calc_clamp(calc_buffer, type);
	if (error != CSS_OK)
		goto cleanup;

	/* Create the lwc string representing the calculation and store it in */
	error = css_error_from_lwc_error(
		lwc_intern_string((const char *)calc_buffer->data, calc_buffer->length, &calc_expr)
	);
	if (error != CSS_OK)
		goto cleanup;

	/* This always takes ownership of calc_expr, so we should not use after this */
	error = css__stylesheet_string_add(calc_style->sheet, calc_expr, &expr_index);
	if (error != CSS_OK)
		goto cleanup;

	error = css__stylesheet_style_append(calc_style,
			(css_code_t) expr_index);
	if (error != CSS_OK) {
		goto cleanup;
	}

	error = css__stylesheet_merge_style(result, calc_style);
cleanup:
	css__stylesheet_style_destroy(calc_style);
	parserutils_buffer_destroy(calc_buffer);
	/* We do not need to clean up calc_expr, it will never leak */
	if (error != CSS_OK) {
		*ctx = orig_ctx;
	}

	return error;
}
