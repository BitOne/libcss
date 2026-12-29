/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

#include <assert.h>
#include <string.h>
#include <strings.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"

/** Parts of a value of two or three words. */
enum {
	OUTER_BLOCK = 1 << 0,
	OUTER_INLINE = 1 << 1,
	OUTER_RUN_IN = 1 << 2,
	OUTER = OUTER_BLOCK | OUTER_INLINE | OUTER_RUN_IN,
	INNER_FLOW = 1 << 3,
	INNER_FLOW_ROOT = 1 << 4,
	INNER_TABLE = 1 << 5,
	INNER_FLEX = 1 << 6,
	INNER_GRID = 1 << 7,
	INNER = INNER_FLOW | INNER_FLOW_ROOT | INNER_TABLE | INNER_FLEX |
			INNER_GRID,
	ITEM = 1 << 8,
	ALONE = 1 << 9
};

/** The words of the property. */
static const struct {
	uint16_t string;
	uint16_t part;
	uint16_t value;
} words[] = {
	{ INLINE, OUTER_INLINE, DISPLAY_INLINE },
	{ BLOCK, OUTER_BLOCK, DISPLAY_BLOCK },
	{ LIST_ITEM, ITEM, DISPLAY_LIST_ITEM },
	{ RUN_IN, OUTER_RUN_IN, DISPLAY_RUN_IN },
	{ INLINE_BLOCK, ALONE, DISPLAY_INLINE_BLOCK },
	{ TABLE, INNER_TABLE, DISPLAY_TABLE },
	{ INLINE_TABLE, ALONE, DISPLAY_INLINE_TABLE },
	{ TABLE_ROW_GROUP, ALONE, DISPLAY_TABLE_ROW_GROUP },
	{ TABLE_HEADER_GROUP, ALONE, DISPLAY_TABLE_HEADER_GROUP },
	{ TABLE_FOOTER_GROUP, ALONE, DISPLAY_TABLE_FOOTER_GROUP },
	{ TABLE_ROW, ALONE, DISPLAY_TABLE_ROW },
	{ TABLE_COLUMN_GROUP, ALONE, DISPLAY_TABLE_COLUMN_GROUP },
	{ TABLE_COLUMN, ALONE, DISPLAY_TABLE_COLUMN },
	{ TABLE_CELL, ALONE, DISPLAY_TABLE_CELL },
	{ TABLE_CAPTION, ALONE, DISPLAY_TABLE_CAPTION },
	{ NONE, ALONE, DISPLAY_NONE },
	{ FLEX, INNER_FLEX, DISPLAY_FLEX },
	{ INLINE_FLEX, ALONE, DISPLAY_INLINE_FLEX },
	{ GRID, INNER_GRID, DISPLAY_GRID },
	{ INLINE_GRID, ALONE, DISPLAY_INLINE_GRID },
	{ CONTENTS, ALONE, DISPLAY_CONTENTS },
	{ FLOW_ROOT, INNER_FLOW_ROOT, DISPLAY_FLOW_ROOT },
	{ FLOW, INNER_FLOW, DISPLAY_BLOCK },
	{ RUBY, ALONE, DISPLAY_RUBY },
	{ RUBY_TEXT, ALONE, DISPLAY_RUBY_TEXT },
};

/** Get the value for the old names of flex and inline-flex, which can only be
 * used alone. The result is 0 for other words. */
static uint16_t display__old(lwc_string *word)
{
	static const struct {
		const char *name;
		uint16_t value;
	} names[] = {
		{ "-webkit-box", DISPLAY_OLD_BOX },
		{ "-webkit-flex", DISPLAY_FLEX },
		{ "-webkit-inline-box", DISPLAY_INLINE_OLD_BOX },
		{ "-webkit-inline-flex", DISPLAY_INLINE_FLEX }
	};
	size_t length = lwc_string_length(word);
	unsigned int i;

	for (i = 0; i < sizeof(names) / sizeof(*names); i++)
		if (strlen(names[i].name) == length && strncasecmp(
				lwc_string_data(word), names[i].name,
				length) == 0)
			return names[i].value;
	return 0;
}

/**
 * Get the value for several words.
 *
 * \param parts  The words that were used
 * \return the value of the property
 */
static uint16_t display__combine(uint16_t parts)
{
	bool is_inline = (parts & OUTER_INLINE) != 0;

	if (parts & ITEM)
		return DISPLAY_LIST_ITEM;
	if (parts & INNER_FLOW_ROOT)
		return is_inline ? DISPLAY_INLINE_BLOCK : DISPLAY_FLOW_ROOT;
	if (parts & INNER_TABLE)
		return is_inline ? DISPLAY_INLINE_TABLE : DISPLAY_TABLE;
	if (parts & INNER_FLEX)
		return is_inline ? DISPLAY_INLINE_FLEX : DISPLAY_FLEX;
	if (parts & INNER_GRID)
		return is_inline ? DISPLAY_INLINE_GRID : DISPLAY_GRID;
	if (parts & OUTER_RUN_IN)
		return DISPLAY_RUN_IN;
	return is_inline ? DISPLAY_INLINE : DISPLAY_BLOCK;
}

/**
 * Parse display
 *
 * \param c	  Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx	  Pointer to vector iteration context
 * \param result  Pointer to location to receive resulting style
 * \return CSS_OK on success,
 *	   CSS_NOMEM on memory exhaustion,
 *	   CSS_INVALID if the input is not valid
 *
 * Post condition: \a *ctx is updated with the next token to process
 *		   If the input is invalid, then \a *ctx remains unchanged.
 */
css_error css__parse_display(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	int32_t orig_ctx = *ctx;
	const css_token *token;
	enum flag_value flag;
	uint16_t parts = 0, value = 0, group;
	unsigned int i;
	bool match;
	css_error error;

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL)
		return CSS_INVALID;
	flag = get_css_flag_value(c, token);
	if (flag != FLAG_VALUE__NONE) {
		error = css_stylesheet_style_flag_value(result, flag,
				CSS_PROP_DISPLAY);
		if (error != CSS_OK)
			*ctx = orig_ctx;
		return error;
	}

	if (token->type == CSS_TOKEN_IDENT)
		value = display__old(token->idata);
	if (value != 0) {
		error = css__stylesheet_style_appendOPV(result,
				CSS_PROP_DISPLAY, 0, value);
		if (error != CSS_OK)
			*ctx = orig_ctx;
		return error;
	}

	while (token != NULL && token->type == CSS_TOKEN_IDENT) {
		for (i = 0; i < sizeof(words) / sizeof(*words); i++) {
			if (lwc_string_caseless_isequal(token->idata,
					c->strings[words[i].string],
					&match) == lwc_error_ok && match)
				break;
		}
		if (i == sizeof(words) / sizeof(*words))
			goto invalid;
		group = words[i].part & OUTER ? OUTER :
				words[i].part & INNER ? INNER : words[i].part;
		if ((parts & (group | ALONE)) != 0 ||
				(parts != 0 && group == ALONE))
			goto invalid;
		value = parts == 0 ? words[i].value :
				display__combine(parts | words[i].part);
		parts |= words[i].part;
		if ((parts & ITEM) != 0 && (parts & INNER &
				~(INNER_FLOW | INNER_FLOW_ROOT)) != 0)
			goto invalid;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_peek(vector, *ctx);
		if (token != NULL && token->type == CSS_TOKEN_IDENT)
			parserutils_vector_iterate(vector, ctx);
	}
	if (parts == 0)
		goto invalid;

	error = css__stylesheet_style_appendOPV(result, CSS_PROP_DISPLAY, 0,
			value);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;

invalid:
	*ctx = orig_ctx;
	return CSS_INVALID;
}
