/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Properties that align items and tracks.
 */

#include <string.h>
#include <strings.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"

/** Which values a property takes */
enum group {
	GROUP_ALIGN_CONTENT = 1 << 0,
	GROUP_JUSTIFY_CONTENT = 1 << 1,
	GROUP_ALIGN_ITEMS = 1 << 2,
	GROUP_JUSTIFY_ITEMS = 1 << 3,
	GROUP_ALIGN_SELF = 1 << 4,
	GROUP_JUSTIFY_SELF = 1 << 5,
	GROUP_SELF = GROUP_ALIGN_ITEMS | GROUP_JUSTIFY_ITEMS |
			GROUP_ALIGN_SELF | GROUP_JUSTIFY_SELF,
	GROUP_JUSTIFY = GROUP_JUSTIFY_ITEMS | GROUP_JUSTIFY_SELF
};

/** Keywords with their value in each group of properties, -1 for none */
static const struct {
	const char *name;
	int align;
	int justify;
	int self;
	int groups;
	bool safe; /**< "safe" and "unsafe" can stand before it */
} keywords[] = {
	{ "normal", ALIGN_CONTENT_NORMAL, JUSTIFY_CONTENT_NORMAL,
		ALIGN_ITEMS_NORMAL, 0x3f, false },
	{ "stretch", ALIGN_CONTENT_STRETCH, JUSTIFY_CONTENT_STRETCH,
		ALIGN_ITEMS_STRETCH, 0x3f, false },
	{ "center", ALIGN_CONTENT_CENTER, JUSTIFY_CONTENT_CENTER,
		ALIGN_ITEMS_CENTER, 0x3f, true },
	{ "start", ALIGN_CONTENT_START, JUSTIFY_CONTENT_START,
		ALIGN_ITEMS_START, 0x3f, true },
	{ "end", ALIGN_CONTENT_END, JUSTIFY_CONTENT_END,
		ALIGN_ITEMS_END, 0x3f, true },
	{ "flex-start", ALIGN_CONTENT_FLEX_START, JUSTIFY_CONTENT_FLEX_START,
		ALIGN_ITEMS_FLEX_START, 0x3f, true },
	{ "flex-end", ALIGN_CONTENT_FLEX_END, JUSTIFY_CONTENT_FLEX_END,
		ALIGN_ITEMS_FLEX_END, 0x3f, true },
	{ "self-start", 0, 0, ALIGN_ITEMS_SELF_START, GROUP_SELF, true },
	{ "self-end", 0, 0, ALIGN_ITEMS_SELF_END, GROUP_SELF, true },
	{ "left", 0, JUSTIFY_CONTENT_LEFT, ALIGN_ITEMS_LEFT,
		GROUP_JUSTIFY_CONTENT | GROUP_JUSTIFY, true },
	{ "right", 0, JUSTIFY_CONTENT_RIGHT, ALIGN_ITEMS_RIGHT,
		GROUP_JUSTIFY_CONTENT | GROUP_JUSTIFY, true },
	{ "baseline", ALIGN_CONTENT_BASELINE, 0, ALIGN_ITEMS_BASELINE,
		GROUP_ALIGN_CONTENT | GROUP_SELF, false },
	{ "space-between", ALIGN_CONTENT_SPACE_BETWEEN,
		JUSTIFY_CONTENT_SPACE_BETWEEN, 0,
		GROUP_ALIGN_CONTENT | GROUP_JUSTIFY_CONTENT, false },
	{ "space-around", ALIGN_CONTENT_SPACE_AROUND,
		JUSTIFY_CONTENT_SPACE_AROUND, 0,
		GROUP_ALIGN_CONTENT | GROUP_JUSTIFY_CONTENT, false },
	{ "space-evenly", ALIGN_CONTENT_SPACE_EVENLY,
		JUSTIFY_CONTENT_SPACE_EVENLY, 0,
		GROUP_ALIGN_CONTENT | GROUP_JUSTIFY_CONTENT, false },
	{ "auto", 0, 0, ALIGN_SELF_AUTO,
		GROUP_ALIGN_SELF | GROUP_JUSTIFY_SELF, false }
};

/** Whether the next token is a word, which is then read. */
static bool take(const parserutils_vector *vector, int32_t *ctx,
		const char *word)
{
	const css_token *token;
	int32_t at = *ctx;

	consumeWhitespace(vector, &at);
	token = parserutils_vector_iterate(vector, &at);
	if (token == NULL || token->type != CSS_TOKEN_IDENT ||
			lwc_string_length(token->idata) != strlen(word) ||
			strncasecmp(lwc_string_data(token->idata), word,
			strlen(word)) != 0)
		return false;
	*ctx = at;
	return true;
}

/**
 * Read the value of one property.
 *
 * \param vector  Tokens
 * \param ctx     Updated to the end of the value
 * \param group   Property to read a value for
 * \return the value for the bytecode, or -1 if it is not valid
 */
static int read_value(const parserutils_vector *vector, int32_t *ctx,
		enum group group)
{
	int32_t at = *ctx;
	bool first = take(vector, &at, "first");
	bool last = first == false && take(vector, &at, "last");
	bool legacy = group == GROUP_JUSTIFY_ITEMS && first == false &&
			last == false && take(vector, &at, "legacy");
	int safe = first || last || legacy ? 0 :
			take(vector, &at, "safe") ? CSS_ALIGN_SAFE :
			take(vector, &at, "unsafe") ? CSS_ALIGN_UNSAFE : 0;
	size_t i;

	for (i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++)
		if ((keywords[i].groups & group) != 0 &&
				take(vector, &at, keywords[i].name))
			break;
	if (i == sizeof(keywords) / sizeof(keywords[0])) {
		if (legacy == false)
			return -1;
		*ctx = at;
		return ALIGN_ITEMS_NORMAL;
	}
	if ((safe != 0 && keywords[i].safe == false) || ((first || last) &&
			strcmp(keywords[i].name, "baseline") != 0))
		return -1;
	if (group == GROUP_JUSTIFY_ITEMS && legacy == false &&
			take(vector, &at, "legacy"))
		legacy = true;
	if (legacy && strcmp(keywords[i].name, "left") != 0 &&
			strcmp(keywords[i].name, "right") != 0 &&
			strcmp(keywords[i].name, "center") != 0)
		return -1;
	*ctx = at;
	if (group == GROUP_ALIGN_CONTENT)
		return last ? ALIGN_CONTENT_LAST_BASELINE :
				keywords[i].align | safe;
	if (group == GROUP_JUSTIFY_CONTENT)
		return keywords[i].justify | safe;
	return last ? ALIGN_ITEMS_LAST_BASELINE : keywords[i].self | safe;
}

/**
 * Parse an alignment property, or a shorthand of two of them.
 *
 * \param c        Parsing context
 * \param vector   Vector of tokens to process
 * \param ctx      Pointer to vector iteration context
 * \param result   Resulting style
 * \param prop     Properties
 * \param group    What each property is
 * \param count    Number of properties
 * \return CSS_OK on success, CSS_NOMEM on memory exhaustion, CSS_INVALID if
 *         the input is not valid
 */
static css_error parse(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_style *result,
		const enum css_properties_e *prop, const enum group *group,
		int count)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	enum flag_value flag;
	int32_t orig_ctx = *ctx, again = *ctx;
	css_error error = CSS_OK;
	int value[2], i;

	if (token == NULL)
		return CSS_INVALID;
	flag = get_css_flag_value(c, token);
	if (flag != FLAG_VALUE__NONE) {
		parserutils_vector_iterate(vector, ctx);
		for (i = 0; error == CSS_OK && i < count; i++)
			error = css_stylesheet_style_flag_value(result, flag,
					prop[i]);
		return error;
	}
	for (i = 0; i < count; i++) {
		value[i] = read_value(vector, ctx, group[i]);
		if (value[i] < 0 && i == 1) {
			value[1] = group[1] == GROUP_JUSTIFY_CONTENT &&
					(value[0] == ALIGN_CONTENT_BASELINE ||
					value[0] ==
					ALIGN_CONTENT_LAST_BASELINE) ?
					JUSTIFY_CONTENT_START :
					read_value(vector, &again, group[1]);
		}
		if (value[i] < 0) {
			*ctx = orig_ctx;
			return CSS_INVALID;
		}
	}
	for (i = 0; error == CSS_OK && i < count; i++)
		error = css__stylesheet_style_appendOPV(result, prop[i], 0,
				value[i]);
	if (error != CSS_OK)
		*ctx = orig_ctx;
	return error;
}

#define ONE(name, prop, kind)						\
css_error css__parse_##name(css_language *c,				\
		const parserutils_vector *vector, int32_t *ctx,		\
		css_style *result)					\
{									\
	static const enum css_properties_e props[] = { prop };		\
	static const enum group groups[] = { kind };			\
	return parse(c, vector, ctx, result, props, groups, 1);		\
}

#define TWO(name, prop_a, kind_a, prop_b, kind_b)			\
css_error css__parse_##name(css_language *c,				\
		const parserutils_vector *vector, int32_t *ctx,		\
		css_style *result)					\
{									\
	static const enum css_properties_e props[] = { prop_a, prop_b };\
	static const enum group groups[] = { kind_a, kind_b };	\
	return parse(c, vector, ctx, result, props, groups, 2);		\
}

ONE(align_content, CSS_PROP_ALIGN_CONTENT, GROUP_ALIGN_CONTENT)
ONE(align_items, CSS_PROP_ALIGN_ITEMS, GROUP_ALIGN_ITEMS)
ONE(align_self, CSS_PROP_ALIGN_SELF, GROUP_ALIGN_SELF)
ONE(justify_content, CSS_PROP_JUSTIFY_CONTENT, GROUP_JUSTIFY_CONTENT)
ONE(justify_items, CSS_PROP_JUSTIFY_ITEMS, GROUP_JUSTIFY_ITEMS)
ONE(justify_self, CSS_PROP_JUSTIFY_SELF, GROUP_JUSTIFY_SELF)
TWO(place_content, CSS_PROP_ALIGN_CONTENT, GROUP_ALIGN_CONTENT,
		CSS_PROP_JUSTIFY_CONTENT, GROUP_JUSTIFY_CONTENT)
TWO(place_items, CSS_PROP_ALIGN_ITEMS, GROUP_ALIGN_ITEMS,
		CSS_PROP_JUSTIFY_ITEMS, GROUP_JUSTIFY_ITEMS)
TWO(place_self, CSS_PROP_ALIGN_SELF, GROUP_ALIGN_SELF,
		CSS_PROP_JUSTIFY_SELF, GROUP_JUSTIFY_SELF)
