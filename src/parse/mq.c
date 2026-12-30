/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 * Copyright 2016 John-Mark Bell <jmb@netsurf-browser.org>
 */

/* https://drafts.csswg.org/mediaqueries/ */

#include <string.h>
#include <strings.h>

#include <libcss/fpmath.h>

#include "stylesheet.h"
#include "bytecode/bytecode.h"
#include "parse/mq.h"
#include "parse/nesting.h"
#include "parse/properties/utils.h"
#include "utils/utils.h"

static void css__mq_value_destroy(css_mq_value *value)
{
	assert(value != NULL);

	if (value->type == CSS_MQ_VALUE_TYPE_IDENT) {
		lwc_string_unref(value->data.ident);
	}
}

static void css__mq_feature_destroy(css_mq_feature *feature)
{
	if (feature != NULL) {
		lwc_string_unref(feature->name);
		css__mq_value_destroy(&feature->value);
		css__mq_value_destroy(&feature->value2);
		free(feature);
	}
}

static void css__mq_style_destroy(css_mq_style *style)
{
	lwc_string_unref(style->name);
	lwc_string_unref(style->value);
	free(style);
}

static void css__mq_cond_or_feature_destroy(
		css_mq_cond_or_feature *cond_or_feature);

static void css__mq_cond_destroy(css_mq_cond *cond)
{
	if (cond != NULL) {
		for (uint32_t i = 0; i < cond->nparts; i++) {
			css__mq_cond_or_feature_destroy(cond->parts[i]);
		}
		free(cond->parts);
		free(cond);
	}
}

static void css__mq_cond_or_feature_destroy(
		css_mq_cond_or_feature *cond_or_feature)
{
	if (cond_or_feature != NULL) {
		switch (cond_or_feature->type) {
		case CSS_MQ_FEATURE:
			css__mq_feature_destroy(cond_or_feature->data.feat);
			break;
		case CSS_MQ_STYLE:
			css__mq_style_destroy(cond_or_feature->data.style);
			break;
		case CSS_MQ_COND:
			css__mq_cond_destroy(cond_or_feature->data.cond);
			break;
		}
		free(cond_or_feature);
	}
}

void css__mq_query_destroy(css_mq_query *media)
{
	while (media != NULL) {
		css_mq_query *next = media->next;

		css__mq_cond_destroy(media->cond);
		free(media);

		media = next;
	}
}

static css_error mq_parse_condition(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		bool permit_or, css_mq_cond **cond);

static css_error mq_create_feature(
		lwc_string *name,
		css_mq_feature **feature)
{
	css_mq_feature *f;

	f = malloc(sizeof(*f));
	if (f == NULL) {
		return CSS_NOMEM;
	}

	memset(f, 0, sizeof(*f));

	if (lwc_string_tolower(name, &f->name) != lwc_error_ok) {
		free(f);
		return CSS_NOMEM;
	}

	*feature = f;

	return CSS_OK;
}

/** Free what a value holds. */
static void mq_value_clear(css_mq_value *value)
{
	if (value->type == CSS_MQ_VALUE_TYPE_IDENT &&
			value->data.ident != NULL)
		lwc_string_unref(value->data.ident);
	memset(value, 0, sizeof(*value));
}

/** Read a unit of a container. Returns false if it is another one. */
static bool mq_container_unit(const char *s, size_t len, uint32_t *unit,
		char *axis)
{
	static const struct {
		const char *name;
		uint32_t unit;
		char axis;
	} units[] = {
		{ "cqw", UNIT_VW, 'w' }, { "cqh", UNIT_VH, 'h' },
		{ "cqi", UNIT_VI, 'i' }, { "cqb", UNIT_VB, 'b' },
		{ "cqmin", UNIT_VMIN, 's' }, { "cqmax", UNIT_VMAX, 'l' }
	};
	size_t i;

	for (i = 0; i < sizeof(units) / sizeof(units[0]); i++) {
		if (strlen(units[i].name) == len &&
				strncasecmp(units[i].name, s, len) == 0) {
			*unit = units[i].unit;
			*axis = units[i].axis;
			return true;
		}
	}
	return false;
}

/** Parse a number or a size, which may be the result of a function. */
static css_error mq_parse_amount(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_mq_value *value)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	css_language language;
	uint32_t unit = UNIT_PX;
	css_fixed amount;
	size_t consumed;
	css_error error;

	value->container = 0;
	if (token == NULL)
		return CSS_INVALID;
	memset(&language, 0, sizeof(language));
	language.strings = strings;
	if (css__is_calc(&language, token)) {
		error = css__parse_calc_now(&language, vector, ctx, &amount,
				&unit);
		if (error != CSS_OK)
			return error;
		if (unit == UNIT_CALC_NUMBER) {
			value->type = CSS_MQ_VALUE_TYPE_NUM;
			value->data.num_or_ratio = amount;
			return CSS_OK;
		}
	} else if (token->type == CSS_TOKEN_NUMBER) {
		value->type = CSS_MQ_VALUE_TYPE_NUM;
		value->data.num_or_ratio = css__number_from_lwc_string(
				token->idata, false, &consumed);
		parserutils_vector_iterate(vector, ctx);
		return CSS_OK;
	} else if (token->type == CSS_TOKEN_DIMENSION) {
		amount = css__number_from_lwc_string(token->idata, false,
				&consumed);
		error = css__parse_unit_keyword(lwc_string_data(token->idata) +
				consumed, lwc_string_length(token->idata) -
				consumed, &unit);
		if (error != CSS_OK && mq_container_unit(lwc_string_data(
				token->idata) + consumed, lwc_string_length(
				token->idata) - consumed, &unit,
				&value->container) == false)
			return error;
		parserutils_vector_iterate(vector, ctx);
	} else {
		return CSS_INVALID;
	}
	value->type = CSS_MQ_VALUE_TYPE_DIM;
	value->data.dim.len = amount;
	value->data.dim.unit = unit;

	return CSS_OK;
}

/** Parse the value of a feature: a number, a size, a word or a ratio. */
static css_error mq_parse_value(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_mq_value *value)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	css_mq_value second;
	css_error error;

	if (token != NULL && token->type == CSS_TOKEN_IDENT) {
		parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);
		value->type = CSS_MQ_VALUE_TYPE_IDENT;
		value->data.ident = lwc_string_ref(token->idata);
		return CSS_OK;
	}
	error = mq_parse_amount(strings, vector, ctx, value);
	if (error != CSS_OK)
		return error;
	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if (value->type != CSS_MQ_VALUE_TYPE_NUM || token == NULL ||
			tokenIsChar(token, '/') == false)
		return CSS_OK;
	parserutils_vector_iterate(vector, ctx);
	consumeWhitespace(vector, ctx);
	error = mq_parse_amount(strings, vector, ctx, &second);
	if (error != CSS_OK)
		return error;
	if (second.type != CSS_MQ_VALUE_TYPE_NUM ||
			value->data.num_or_ratio < 0 ||
			second.data.num_or_ratio < 0)
		return CSS_INVALID;
	consumeWhitespace(vector, ctx);
	value->data.dim.len = value->data.num_or_ratio;
	value->data.dim.unit = (uint32_t)second.data.num_or_ratio;
	value->type = CSS_MQ_VALUE_TYPE_RATIO;

	return CSS_OK;
}

static css_error mq_parse_op(const css_token *token,
		css_mq_feature_op *op)
{
	size_t len;
	const char *data;

	if (token == NULL || token->type != CSS_TOKEN_CHAR)
		return CSS_INVALID;

	len = lwc_string_length(token->idata);
	data = lwc_string_data(token->idata);

	if (len == 2) {
		if (strncasecmp(data, "<=", 2) == 0)
			*op = CSS_MQ_FEATURE_OP_LTE;
		else if (strncasecmp(data, ">=", 2) == 0)
			*op = CSS_MQ_FEATURE_OP_GTE;
		else
			return CSS_INVALID;
	} else if (len == 1) {
		if (*data == '<')
			*op = CSS_MQ_FEATURE_OP_LT;
		else if (*data == '=')
			*op = CSS_MQ_FEATURE_OP_EQ;
		else if (*data == '>')
			*op = CSS_MQ_FEATURE_OP_GT;
		else
			return CSS_INVALID;
	} else {
		return CSS_INVALID;
	}

	return CSS_OK;
}


/**
 * Convert level 3 ranged descriptors into level 4 style.
 *
 * Helper for \ref mq_parse_range().
 *
 * \param[in] feature  Range feature to convert.
 * \return CSS_OK, or error code.
 *
 * This detects the min- and max- prefixes, strips them, and converts
 * the operator.
 */
static css_error mq_parse_range__convert_to_level_4(
		css_mq_feature *feature)
{
	static const char ratio[] = "-webkit-device-pixel-ratio";
	lwc_string *new_name;
	const char *name = lwc_string_data(feature->name);
	size_t length = lwc_string_length(feature->name);

	if (feature->op != CSS_MQ_FEATURE_OP_EQ ||
			lwc_string_length(feature->name) <= 4) {
		return CSS_OK;
	}

	if (length == 30 && memcmp(name, ratio, 8) == 0 &&
			memcmp(name + 12, ratio + 8, 18) == 0 &&
			(memcmp(name + 8, "min-", 4) == 0 ||
			memcmp(name + 8, "max-", 4) == 0)) {
		if (lwc_intern_string(ratio, strlen(ratio), &new_name) !=
				lwc_error_ok)
			return CSS_NOMEM;
		feature->op = name[9] == 'i' ? CSS_MQ_FEATURE_OP_LTE :
				CSS_MQ_FEATURE_OP_GTE;
		lwc_string_unref(feature->name);
		feature->name = new_name;
	} else if (name[0] == 'm' && name[3] == '-') {
		if (name[1] == 'i' && name[2] == 'n') {
			if (lwc_intern_substring(feature->name,
					4, lwc_string_length(feature->name) - 4,
					&new_name) != lwc_error_ok) {
				return CSS_NOMEM;
			}
			lwc_string_unref(feature->name);
			feature->name = new_name;

			feature->op = CSS_MQ_FEATURE_OP_LTE;

		} else if (name[1] == 'a' && name[2] == 'x') {
			if (lwc_intern_substring(feature->name,
					4, lwc_string_length(feature->name) - 4,
					&new_name) != lwc_error_ok) {
				return CSS_NOMEM;
			}
			lwc_string_unref(feature->name);
			feature->name = new_name;

			feature->op = CSS_MQ_FEATURE_OP_GTE;
		}
	}

	return CSS_OK;
}

/** Turn an operator around, for a value on the other side. */
static css_mq_feature_op mq_other_side(css_mq_feature_op op)
{
	switch (op) {
	case CSS_MQ_FEATURE_OP_LT:  return CSS_MQ_FEATURE_OP_GT;
	case CSS_MQ_FEATURE_OP_LTE: return CSS_MQ_FEATURE_OP_GTE;
	case CSS_MQ_FEATURE_OP_GT:  return CSS_MQ_FEATURE_OP_LT;
	case CSS_MQ_FEATURE_OP_GTE: return CSS_MQ_FEATURE_OP_LTE;
	default: return op;
	}
}

/** Read an operator and the blanks around it. */
static css_error mq_read_op(const parserutils_vector *vector, int32_t *ctx,
		css_mq_feature_op *op)
{
	css_error error;

	consumeWhitespace(vector, ctx);
	error = mq_parse_op(parserutils_vector_iterate(vector, ctx), op);
	consumeWhitespace(vector, ctx);
	return error;
}

/** Tell if two operators may stand on the sides of one name. */
static bool mq_ops_fit(css_mq_feature_op op, css_mq_feature_op op2)
{
	bool less = op == CSS_MQ_FEATURE_OP_LT || op == CSS_MQ_FEATURE_OP_LTE;
	bool more = op == CSS_MQ_FEATURE_OP_GT || op == CSS_MQ_FEATURE_OP_GTE;

	return (less && (op2 == CSS_MQ_FEATURE_OP_LT ||
			op2 == CSS_MQ_FEATURE_OP_LTE)) ||
			(more && (op2 == CSS_MQ_FEATURE_OP_GT ||
			op2 == CSS_MQ_FEATURE_OP_GTE));
}

/**
 * Parse a feature up to and with its closing bracket.
 *
 * It is a name, a name with a value, or a range: a name and a value in any
 * order, or a name between two values.
 */
static css_error mq_parse_media_feature(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_mq_feature **feature)
{
	const css_token *token, *name = NULL;
	css_mq_value value, value2;
	css_mq_feature_op op = CSS_MQ_FEATURE_OP_BOOL;
	css_mq_feature_op op2 = CSS_MQ_FEATURE_OP_UNUSED;
	css_mq_feature *result = NULL;
	css_error error = CSS_OK;

	memset(&value, 0, sizeof(value));
	memset(&value2, 0, sizeof(value2));
	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if (token != NULL && token->type == CSS_TOKEN_IDENT) {
		name = parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_peek(vector, *ctx);
		if (token != NULL && tokenIsChar(token, ':')) {
			parserutils_vector_iterate(vector, ctx);
			consumeWhitespace(vector, ctx);
			op = CSS_MQ_FEATURE_OP_EQ;
			error = mq_parse_value(strings, vector, ctx, &value);
		} else if (token == NULL || tokenIsChar(token, ')') == false) {
			error = mq_read_op(vector, ctx, &op);
			op = mq_other_side(op);
			if (error == CSS_OK)
				error = mq_parse_value(strings, vector, ctx,
						&value);
			token = NULL;
		}
	} else {
		error = mq_parse_value(strings, vector, ctx, &value);
		if (error == CSS_OK)
			error = mq_read_op(vector, ctx, &op);
		if (error == CSS_OK)
			name = parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_peek(vector, *ctx);
		if (error == CSS_OK && (token == NULL ||
				tokenIsChar(token, ')') == false)) {
			error = mq_read_op(vector, ctx, &op2);
			if (error == CSS_OK && mq_ops_fit(op, op2) == false)
				error = CSS_INVALID;
			if (error == CSS_OK)
				error = mq_parse_value(strings, vector, ctx,
						&value2);
		}
		token = NULL;
	}
	if (error == CSS_OK && (name == NULL ||
			name->type != CSS_TOKEN_IDENT ||
			tokenIsChar(parserutils_vector_iterate(vector, ctx),
			')') == false))
		error = CSS_INVALID;
	if (error == CSS_OK)
		error = mq_create_feature(name->idata, &result);
	if (error != CSS_OK) {
		mq_value_clear(&value);
		mq_value_clear(&value2);
		return error;
	}
	result->op = op;
	result->op2 = op2;
	result->value = value;
	result->value2 = value2;
	if (token != NULL)
		error = mq_parse_range__convert_to_level_4(result);
	if (error != CSS_OK) {
		css__mq_feature_destroy(result);
		return error;
	}
	*feature = result;

	return CSS_OK;
}

/*
 * Consume any value
 *
 * CSS Syntax Module Level 3: 8.2
 */
static css_error mq_parse_consume_any_value(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		bool until, const char until_char)
{
	const css_token *token;
	css_error error;

	while (true) {
		consumeWhitespace(vector, ctx);

		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL) {
			return CSS_INVALID;
		}

		switch (token->type) {
		case CSS_TOKEN_INVALID_STRING:
			return CSS_INVALID;

		case CSS_TOKEN_FUNCTION:
			error = mq_parse_consume_any_value(strings, vector,
					ctx, true, ')');
			if (error != CSS_OK)
				return error;
			break;

		case CSS_TOKEN_CHAR:
			if (until && tokenIsChar(token, until_char)) {
				/* Found matching close bracket */
				return CSS_OK;

			} else if (tokenIsChar(token, ')') ||
			           tokenIsChar(token, ']') ||
			           tokenIsChar(token, '}')) {
				/* Non-matching close bracket */
				return CSS_INVALID;
			}
			if (tokenIsChar(token, '(')) {
				/* Need to consume until matching bracket. */
				error = mq_parse_consume_any_value(strings,
						vector, ctx, true, ')');
				if (error != CSS_OK) {
					return error;
				}
			} else if (tokenIsChar(token, '[')) {
				/* Need to consume until matching bracket. */
				error = mq_parse_consume_any_value(strings,
						vector, ctx, true, ']');
				if (error != CSS_OK) {
					return error;
				}
			} else if (tokenIsChar(token, '{')) {
				/* Need to consume until matching bracket. */
				error = mq_parse_consume_any_value(strings,
						vector, ctx, true, '}');
				if (error != CSS_OK) {
					return error;
				}
			}
			break;

		default:
			break;
		}
	}

	return CSS_OK;
}

static css_error mq_parse_general_enclosed(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx)
{
	const css_token *token;
	css_error error;

	/* <general-enclosed> = [ <function-token> <any-value> ) ]
	 *                    | ( <ident> <any-value> )
	 */

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL) {
		return CSS_INVALID;
	}

	switch (token->type) {
	case CSS_TOKEN_FUNCTION:
		error = mq_parse_consume_any_value(strings, vector, ctx,
				true, ')');
		if (error == CSS_OK)
			error = mq_parse_consume_any_value(strings, vector,
					ctx, true, ')');
		if (error != CSS_OK) {
			return error;
		}
		break;

	case CSS_TOKEN_IDENT:
		error = mq_parse_consume_any_value(strings, vector, ctx,
				true, ')');
		if (error != CSS_OK) {
			return error;
		}
		break;

	default:
		return CSS_INVALID;
	}

	return CSS_OK;
}

/** Test if a token is a given word or function. */
static bool mq_is_token(const css_token *token, css_token_type type,
		const char *word)
{
	return token != NULL && token->type == type &&
			lwc_string_length(token->idata) == strlen(word) &&
			strncasecmp(lwc_string_data(token->idata), word,
			strlen(word)) == 0;
}

/** Test if a token is the name of a custom property. */
static bool mq_is_custom(const css_token *token)
{
	return token != NULL && token->type == CSS_TOKEN_IDENT &&
			lwc_string_length(token->idata) > 2 &&
			memcmp(lwc_string_data(token->idata), "--", 2) == 0;
}

/** Write a token as text. */
static void mq_put_token(css_nested_text *out, const css_token *token)
{
	const char *before = "", *after = "";

	if (token->type == CSS_TOKEN_S) {
		if (out->used > 0 && out->data[out->used - 1] != ' ')
			css__nested_put(out, " ", 1);
		return;
	}
	if (token->type == CSS_TOKEN_STRING)
		before = after = "\"";
	else if (token->type == CSS_TOKEN_FUNCTION)
		after = "(";
	else if (token->type == CSS_TOKEN_PERCENTAGE)
		after = "%";
	else if (token->type == CSS_TOKEN_HASH)
		before = "#";
	css__nested_put(out, before, strlen(before));
	if (token->idata != NULL)
		css__nested_put(out, lwc_string_data(token->idata),
				lwc_string_length(token->idata));
	css__nested_put(out, after, strlen(after));
}

/**
 * Parse a property with or without a value up to the closing bracket.
 *
 * \param vector  Tokens
 * \param ctx     Place in the tokens, updated
 * \param result  Updated to the condition
 * \return CSS_OK on success, CSS_INVALID if it is something else,
 *         appropriate error otherwise
 */
static css_error mq_parse_style_feature(const parserutils_vector *vector,
		int32_t *ctx, css_mq_cond_or_feature **result)
{
	css_nested_text text = { NULL, 0, 0, false };
	const css_token *token, *name;
	css_mq_cond_or_feature *part;
	lwc_string *value = NULL;
	css_mq_style *style;
	int depth = 0;

	name = parserutils_vector_iterate(vector, ctx);
	if (name == NULL || name->type != CSS_TOKEN_IDENT)
		return CSS_INVALID;
	consumeWhitespace(vector, ctx);
	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || (tokenIsChar(token, ')') == false &&
			tokenIsChar(token, ':') == false))
		return CSS_INVALID;
	if (tokenIsChar(token, ':')) {
		consumeWhitespace(vector, ctx);
		while ((token = parserutils_vector_iterate(vector, ctx)) !=
				NULL) {
			if (tokenIsChar(token, '(') ||
					token->type == CSS_TOKEN_FUNCTION)
				depth++;
			else if (tokenIsChar(token, ')') && depth-- == 0)
				break;
			mq_put_token(&text, token);
		}
		while (text.used > 0 && text.data[text.used - 1] == ' ')
			text.used--;
		if (token == NULL || text.failed || lwc_intern_string(
				text.used > 0 ? text.data : "", text.used,
				&value) != lwc_error_ok) {
			free(text.data);
			return token == NULL ? CSS_INVALID : CSS_NOMEM;
		}
		free(text.data);
	}
	part = calloc(1, sizeof(*part));
	style = calloc(1, sizeof(*style));
	if (part == NULL || style == NULL) {
		free(part);
		free(style);
		lwc_string_unref(value);
		return CSS_NOMEM;
	}
	style->name = lwc_string_ref(name->idata);
	style->value = value;
	part->type = CSS_MQ_STYLE;
	part->data.style = style;
	*result = part;

	return CSS_OK;
}

/** Parse what is in the brackets of style(). */
static css_error mq_parse_style(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_mq_cond_or_feature **result)
{
	const css_token *token;
	css_mq_cond *cond;
	css_error error;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if (tokenIsChar(token, '(') == false &&
			mq_is_token(token, CSS_TOKEN_IDENT, "not") == false)
		return mq_parse_style_feature(vector, ctx, result);
	error = mq_parse_condition(strings, vector, ctx, true, &cond);
	if (error != CSS_OK)
		return error;
	token = parserutils_vector_iterate(vector, ctx);
	*result = tokenIsChar(token, ')') ? calloc(1, sizeof(**result)) : NULL;
	if (*result == NULL) {
		css__mq_cond_destroy(cond);
		return tokenIsChar(token, ')') ? CSS_NOMEM : CSS_INVALID;
	}
	(*result)->type = CSS_MQ_COND;
	(*result)->data.cond = cond;

	return CSS_OK;
}

static css_error mq_parse_media_in_parens(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_mq_cond_or_feature **cond_or_feature)
{
	const css_token *token;
	bool match;
	int old_ctx;
	css_mq_cond_or_feature *result = NULL;
	css_error error = CSS_OK;

	/* <media-in-parens> = ( <media-condition> ) | <media-feature> | <general-enclosed>
	 */

	//LPAREN -> condition-or-feature
	//	  "not" or LPAREN -> condition
	//	  IDENT | NUMBER | DIMENSION | RATIO -> feature

	token = parserutils_vector_iterate(vector, ctx);
	if (token != NULL && token->type == CSS_TOKEN_FUNCTION) {
		old_ctx = *ctx;
		*cond_or_feature = NULL;
		if (mq_is_token(token, CSS_TOKEN_FUNCTION, "style")) {
			error = mq_parse_style(strings, vector, ctx,
					cond_or_feature);
			if (error != CSS_INVALID)
				return error;
			*ctx = old_ctx;
		}
		return mq_parse_consume_any_value(strings, vector, ctx, true,
				')');
	}
	if (token == NULL || tokenIsChar(token, '(') == false) {
		return CSS_INVALID;
	}

	consumeWhitespace(vector, ctx);

	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL) {
		return CSS_INVALID;
	}

	old_ctx = *ctx;

	if (tokenIsChar(token, '(') || mq_is_token(token, CSS_TOKEN_FUNCTION,
			"style") || (token->type == CSS_TOKEN_IDENT &&
			lwc_string_caseless_isequal(token->idata,
				strings[NOT], &match) == lwc_error_ok &&
			match)) {
		css_mq_cond *cond;
		error = mq_parse_condition(strings, vector, ctx, true, &cond);
		if (error == CSS_OK) {
			token = parserutils_vector_iterate(vector, ctx);
			if (tokenIsChar(token, ')') == false) {
				return CSS_INVALID;
			}

			result = malloc(sizeof(*result));
			if (result == NULL) {
				css__mq_cond_destroy(cond);
				return CSS_NOMEM;
			}
			memset(result, 0, sizeof(*result));
			result->type = CSS_MQ_COND;
			result->data.cond = cond;
			*cond_or_feature = result;
			return CSS_OK;
		}
	} else if (mq_is_custom(token)) {
		error = mq_parse_style_feature(vector, ctx, cond_or_feature);
		if (error != CSS_INVALID)
			return error;
	} else if (token->type == CSS_TOKEN_IDENT ||
			token->type == CSS_TOKEN_NUMBER ||
			token->type == CSS_TOKEN_FUNCTION ||
			token->type == CSS_TOKEN_DIMENSION) {
		css_mq_feature *feature;
		error = mq_parse_media_feature(strings, vector, ctx, &feature);
		if (error == CSS_OK) {
			result = malloc(sizeof(*result));
			if (result == NULL) {
				css__mq_feature_destroy(feature);
				return CSS_NOMEM;
			}
			memset(result, 0, sizeof(*result));
			result->type = CSS_MQ_FEATURE;
			result->data.feat = feature;
			*cond_or_feature = result;
			return CSS_OK;
		}
	}

	*ctx = old_ctx;
	error = mq_parse_general_enclosed(strings, vector, ctx);
	if (error != CSS_OK) {
		return error;
	}

	*cond_or_feature = NULL;
	return CSS_OK;
}

static css_error mq_parse_condition(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		bool permit_or, css_mq_cond **cond)
{
	const css_token *token;
	bool match = false;
	int op = 0; /* Will be AND | OR once we've had one */
	css_mq_cond_or_feature *cond_or_feature, **parts;
	css_mq_cond *result;
	css_error error;

	/* <media-condition> = <media-not> | <media-in-parens> [ <media-and>* | <media-or>* ]
	 * <media-condition-without-or> = <media-not> | <media-in-parens> <media-and>*
	 * <media-not> = not <media-in-parens>
	 * <media-and> = and <media-in-parens>
	 * <media-or> = or <media-in-parens>
	 */

	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL ||
			(tokenIsChar(token, '(') == false &&
			token->type != CSS_TOKEN_FUNCTION &&
			token->type != CSS_TOKEN_IDENT &&
			lwc_string_caseless_isequal(token->idata,
				strings[NOT], &match) != lwc_error_ok &&
			match == false)) {
		return CSS_INVALID;
	}

	result = malloc(sizeof(*result));
	if (result == NULL) {
		return CSS_NOMEM;
	}
	memset(result, 0, sizeof(*result));

	if (tokenIsChar(token, '(') == false &&
			token->type != CSS_TOKEN_FUNCTION) {
		/* Must be "not" */
		parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);

		error = mq_parse_media_in_parens(strings,
				vector, ctx, &cond_or_feature);
		if (error != CSS_OK) {
			css__mq_cond_destroy(result);
			return CSS_INVALID;
		}

		result->negate = 1;
		result->parts = malloc(sizeof(*result->parts));
		if (result->parts == NULL) {
			css__mq_cond_or_feature_destroy(cond_or_feature);
			css__mq_cond_destroy(result);
			return CSS_NOMEM;
		}
		result->nparts = 1;
		result->parts[0] = cond_or_feature;

		*cond = result;

		return CSS_OK;
	}

	/* FOLLOW(media-condition) := RPAREN | COMMA | EOF */
	while (token != NULL && tokenIsChar(token, ')') == false &&
			tokenIsChar(token, ',') == false) {
		error = mq_parse_media_in_parens(strings, vector, ctx,
				&cond_or_feature);
		if (error != CSS_OK) {
			css__mq_cond_destroy(result);
			return CSS_INVALID;
		}

		parts = realloc(result->parts,
				(result->nparts+1)*sizeof(*result->parts));
		if (parts == NULL) {
			css__mq_cond_or_feature_destroy(cond_or_feature);
			css__mq_cond_destroy(result);
			return CSS_NOMEM;
		}
		parts[result->nparts] = cond_or_feature;
		result->parts = parts;
		result->nparts++;

		consumeWhitespace(vector, ctx);

		token = parserutils_vector_peek(vector, *ctx);
		if (token != NULL && tokenIsChar(token, ')') == false &&
				tokenIsChar(token, ',') == false) {
			if (token->type != CSS_TOKEN_IDENT) {
				css__mq_cond_destroy(result);
				return CSS_INVALID;
			} else if (lwc_string_caseless_isequal(token->idata,
					strings[AND], &match) == lwc_error_ok &&
					match) {
				if (op != 0 && op != AND) {
					css__mq_cond_destroy(result);
					return CSS_INVALID;
				}
				op = AND;
			} else if (lwc_string_caseless_isequal(token->idata,
						strings[OR], &match) == lwc_error_ok &&
					match) {
				if (permit_or == false || (op != 0 && op != OR)) {
					css__mq_cond_destroy(result);
					return CSS_INVALID;
				}
				op = OR;
			} else {
				/* Neither AND nor OR */
				css__mq_cond_destroy(result);
				return CSS_INVALID;
			}

			parserutils_vector_iterate(vector, ctx);
			consumeWhitespace(vector, ctx);
		}
	}

	if (op == OR) {
		result->op = 1;
	}

	*cond = result;

	return CSS_OK;
}

/**
 * Parse a media query type.
 */
static css_error mq_parse_type(lwc_string **strings, lwc_string *type,
		uint64_t *result)
{
	bool match;
	css_error error = CSS_OK;

	if (type == NULL) {
		*result = CSS_MEDIA_ALL;
	} else if (lwc_string_length(type) == 5 && strncasecmp(
			lwc_string_data(type), "layer", 5) == 0) {
		error = CSS_INVALID;
	} else if (lwc_string_caseless_isequal(
			type, strings[AURAL],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_AURAL;
	} else if (lwc_string_caseless_isequal(
			type, strings[BRAILLE],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_BRAILLE;
	} else if (lwc_string_caseless_isequal(
			type, strings[EMBOSSED],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_EMBOSSED;
	} else if (lwc_string_caseless_isequal(
			type, strings[HANDHELD],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_HANDHELD;
	} else if (lwc_string_caseless_isequal(
			type, strings[PRINT],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_PRINT;
	} else if (lwc_string_caseless_isequal(
			type, strings[PROJECTION],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_PROJECTION;
	} else if (lwc_string_caseless_isequal(
			type, strings[SCREEN],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_SCREEN;
	} else if (lwc_string_caseless_isequal(
			type, strings[SPEECH],
			&match) == lwc_error_ok && match) {
		*result =  CSS_MEDIA_SPEECH;
	} else if (lwc_string_caseless_isequal(
			type, strings[TTY],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_TTY;
	} else if (lwc_string_caseless_isequal(
			type, strings[TV],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_TV;
	} else if (lwc_string_caseless_isequal(
			type, strings[ALL],
			&match) == lwc_error_ok && match) {
		*result = CSS_MEDIA_ALL;
	} else if (lwc_string_caseless_isequal(
			type, strings[NOT],
			&match) == lwc_error_ok && match) {
		error = CSS_INVALID;
	} else if (lwc_string_caseless_isequal(
			type, strings[AND],
			&match) == lwc_error_ok && match) {
		error = CSS_INVALID;
	} else if (lwc_string_caseless_isequal(
			type, strings[OR],
			&match) == lwc_error_ok && match) {
		error = CSS_INVALID;
	} else if (lwc_string_caseless_isequal(
			type, strings[ONLY],
			&match) == lwc_error_ok && match) {
		error = CSS_INVALID;
	} else {
		/* Unknown type: same as not matching */
		*result = 0;
	}

	return error;
}

static css_error mq_parse_media_query(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_mq_query **query)
{
	const css_token *token;
	bool match, is_condition = false;
	css_mq_query *result;
	css_error error;

	/* <media-query> = <media-condition>
	 *               | [ not | only ]? <media-type> [ and <media-condition-without-or> ]?
	 * <media-type> = <ident> (except "not", "and", "or", "only")
	 */

	// LPAREN -> media-condition
	//    not LPAREN -> media-condition

	consumeWhitespace(vector, ctx);

	token = parserutils_vector_peek(vector, *ctx);
	if (tokenIsChar(token, '(')) {
		is_condition = true;
	} else if (token != NULL && token->type == CSS_TOKEN_IDENT &&
			lwc_string_caseless_isequal(token->idata,
				strings[NOT], &match) == lwc_error_ok &&
				match) {
		int32_t old_ctx = *ctx;

		parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);

		token = parserutils_vector_peek(vector, *ctx);
		if (tokenIsChar(token, '(')) {
			is_condition = true;
		}

		*ctx = old_ctx;
	}

	result = malloc(sizeof(*result));
	if (result == NULL) {
		return CSS_NOMEM;
	}
	memset(result, 0, sizeof(*result));

	if (is_condition) {
		/* media-condition */
		error = mq_parse_condition(strings, vector, ctx, true,
				&result->cond);
		if (error != CSS_OK) {
			free(result);
			return error;
		}

		result->type = CSS_MEDIA_ALL;
		goto finished;
	}

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || token->type != CSS_TOKEN_IDENT) {
		free(result);
		return CSS_INVALID;
	}

	if (lwc_string_caseless_isequal(token->idata,
			strings[NOT], &match) == lwc_error_ok && match) {
		result->negate_type = 1;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
	} else if (lwc_string_caseless_isequal(token->idata,
			strings[ONLY], &match) == lwc_error_ok && match) {
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
	}

	if (token == NULL || token->type != CSS_TOKEN_IDENT) {
		free(result);
		return CSS_INVALID;
	}

	error = mq_parse_type(strings, token->idata, &result->type);
	if (error != CSS_OK) {
		free(result);
		return error;
	}

	consumeWhitespace(vector, ctx);

	token = parserutils_vector_peek(vector, *ctx);
	if (token != NULL && tokenIsChar(token, ',') == false) {
		parserutils_vector_iterate(vector, ctx);
		if (token->type != CSS_TOKEN_IDENT ||
				lwc_string_caseless_isequal(token->idata,
					strings[AND], &match) != lwc_error_ok ||
				match == false) {
			free(result);
			return CSS_INVALID;
		}

		consumeWhitespace(vector, ctx);

		error = mq_parse_condition(strings, vector, ctx, false,
				&result->cond);
		if (error != CSS_OK) {
			free(result);
			return error;
		}
	}

finished:
	*query = result;
	return CSS_OK;
}

/**
 * Create a `not all` media query.
 *
 * > 3.2: "A media query that does not match the grammar in the previous
 * > section must be replaced by not all during parsing."
 *
 * https://www.w3.org/TR/mediaqueries-4/#error-handling
 *
 * \param[out]  Returns the created mq on success.
 * \return CSS_OK on success,
 */
static css_error css__mq_parse__create_not_all(
		css_mq_query **not_all_out)
{
	css_mq_query *not_all;

	not_all = calloc(1, sizeof(*not_all));
	if (not_all == NULL) {
		return CSS_NOMEM;
	}

	not_all->negate_type = 1;
	not_all->type = CSS_MEDIA_ALL;

	*not_all_out = not_all;
	return CSS_OK;
}

/** Move to the comma that ends a media query, or to the end. */
static void mq_skip_query(const parserutils_vector *vector, int32_t *ctx)
{
	const css_token *token;
	int depth = 0;

	while ((token = parserutils_vector_peek(vector, *ctx)) != NULL) {
		if (depth == 0 && tokenIsChar(token, ','))
			return;
		if (token->type == CSS_TOKEN_FUNCTION ||
				tokenIsChar(token, '(') ||
				tokenIsChar(token, '[') ||
				tokenIsChar(token, '{'))
			depth++;
		else if (depth > 0 && (tokenIsChar(token, ')') ||
				tokenIsChar(token, ']') ||
				tokenIsChar(token, '}')))
			depth--;
		parserutils_vector_iterate(vector, ctx);
	}
}

css_error css__mq_parse_media_list(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_mq_query **media)
{
	css_mq_query *result = NULL, *last = NULL;
	const css_token *token;
	css_error error;

	/* <media-query-list> = <media-query> [ COMMA <media-query> ]* */

	/* if {[(, push }]) to stack
	 * if func, push ) to stack
	 * on error, scan forward until stack is empty (or EOF), popping matching tokens off stack
	 * if stack is empty, the next input token must be comma or EOF
	 * if comma, consume, and start again from the next input token
	 */

	token = parserutils_vector_peek(vector, *ctx);
	while (token != NULL) {
		css_mq_query *query = NULL;
		int32_t start = *ctx;

		error = mq_parse_media_query(strings, vector, ctx, &query);
		if (error == CSS_OK) {
			consumeWhitespace(vector, ctx);
			token = parserutils_vector_peek(vector, *ctx);
			if (token != NULL && tokenIsChar(token, ',') == false) {
				css__mq_query_destroy(query);
				error = CSS_INVALID;
			}
		}
		if (error == CSS_INVALID) {
			*ctx = start;
			mq_skip_query(vector, ctx);
			error = css__mq_parse__create_not_all(&query);
		}

		if (error != CSS_OK) {
			css__mq_query_destroy(result);
			return error;
		}

		if (result == NULL) {
			result = last = query;
		} else {
			assert(last != NULL);
			last->next = query;
			last = query;
		}

		consumeWhitespace(vector, ctx);

		token = parserutils_vector_iterate(vector, ctx);
		if (token != NULL && tokenIsChar(token, ',') == false) {
			/* Give up */
			break;
		}
	}

	*media = result;

	return CSS_OK;
}

/* Function documented in mq.h */
void css__container_query_destroy(css_container_query *queries)
{
	css_container_query *next;

	for (; queries != NULL; queries = next) {
		next = queries->next;
		lwc_string_unref(queries->name);
		css__mq_cond_destroy(queries->cond);
		free(queries);
	}
}

/** Parse one query of an \@container rule. */
static css_error mq_parse_container(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_container_query *query)
{
	const css_token *token;
	bool match = false;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if (token != NULL && token->type == CSS_TOKEN_IDENT &&
			mq_is_token(token, CSS_TOKEN_IDENT, "not") == false) {
		if (mq_is_token(token, CSS_TOKEN_IDENT, "and") ||
				mq_is_token(token, CSS_TOKEN_IDENT, "or") ||
				mq_is_token(token, CSS_TOKEN_IDENT, "none"))
			return CSS_INVALID;
		query->name = lwc_string_ref(token->idata);
		parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_peek(vector, *ctx);
		if (token == NULL || tokenIsChar(token, ','))
			return CSS_OK;
	}
	match = tokenIsChar(token, '(') || (token != NULL &&
			token->type == CSS_TOKEN_FUNCTION) ||
			mq_is_token(token, CSS_TOKEN_IDENT, "not");
	return match ? mq_parse_condition(strings, vector, ctx, true,
			&query->cond) : CSS_INVALID;
}

/* Function documented in mq.h */
css_error css__mq_parse_container_list(lwc_string **strings,
		const parserutils_vector *vector, int32_t *ctx,
		css_container_query **queries)
{
	css_container_query *first = NULL, **end = &first;
	const css_token *token;
	css_error error;

	do {
		*end = calloc(1, sizeof(**end));
		error = *end == NULL ? CSS_NOMEM : mq_parse_container(strings,
				vector, ctx, *end);
		if (error != CSS_OK)
			break;
		end = &(*end)->next;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
		if (token != NULL && tokenIsChar(token, ',') == false)
			error = CSS_INVALID;
	} while (error == CSS_OK && token != NULL);
	if (error != CSS_OK) {
		css__container_query_destroy(first);
		first = NULL;
	}
	*queries = first;

	return error;
}

typedef struct css_mq_parse_ctx {
	lwc_string **strings;
	css_mq_query *media;
} css_mq_parse_ctx;

static css_error css_parse_media_query_handle_event(
		css_parser_event type,
		const parserutils_vector *tokens,
		void *pw)
{
	int32_t idx = 0;
	css_error err;
	css_mq_query *media;
	const css_token *tok;
	css_mq_parse_ctx *ctx = pw;
	lwc_string **strings = ctx->strings;

	UNUSED(type);

	/* Skip @media */
	tok = parserutils_vector_iterate(tokens, &idx);
	assert(tok->type == CSS_TOKEN_ATKEYWORD);
	UNUSED(tok);

	/* Skip whitespace */
	tok = parserutils_vector_iterate(tokens, &idx);
	assert(tok->type == CSS_TOKEN_S);
	UNUSED(tok);

	err = css__mq_parse_media_list(strings, tokens, &idx, &media);
	if (err != CSS_OK) {
		return CSS_OK;
	}

	ctx->media = media;
	return CSS_OK;
}

css_error css_parse_media_query(lwc_string **strings,
		const uint8_t *mq, size_t len,
		css_mq_query **media_out)
{
	css_error err;
	css_parser *parser;
	css_mq_parse_ctx ctx = {
		.strings = strings,
	};
	css_parser_optparams params_quirks = {
		.quirks = false,
	};
	css_parser_optparams params_handler = {
		.event_handler = {
			.handler = css_parse_media_query_handle_event,
			.pw = &ctx,
		},
	};

	if (mq == NULL || len == 0) {
		return CSS_BADPARM;
	}

	err = css__parser_create_for_media_query(NULL,
			CSS_CHARSET_DEFAULT, &parser);
	if (err != CSS_OK) {
		return err;
	}

	err = css__parser_setopt(parser, CSS_PARSER_QUIRKS,
			&params_quirks);
	if (err != CSS_OK) {
		css__parser_destroy(parser);
		return err;
	}

	err = css__parser_setopt(parser, CSS_PARSER_EVENT_HANDLER,
			&params_handler);
	if (err != CSS_OK) {
		css__parser_destroy(parser);
		return err;
	}

	err = css__parser_parse_chunk(parser,
			(const uint8_t *)"@media ",
			          strlen("@media "));
	if (err != CSS_OK && err != CSS_NEEDDATA) {
		css__parser_destroy(parser);
		return err;
	}

	err = css__parser_parse_chunk(parser, mq, len);
	if (err != CSS_OK && err != CSS_NEEDDATA) {
		css__parser_destroy(parser);
		return err;
	}

	err = css__parser_completed(parser);
	if (err != CSS_OK) {
		css__parser_destroy(parser);
		return err;
	}

	css__parser_destroy(parser);

	*media_out = ctx.media;
	return CSS_OK;
}

