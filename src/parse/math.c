/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * The functions of mathematics, like calc() and round().
 *
 * An expression becomes bytecode in postfix order. calc.h runs it.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "stylesheet.h"
#include "parse/math.h"
#include "parse/properties/utils.h"
#include "select/calc.h"
#include "utils/parserutilserror.h"

/** Most tokens of a function in a text */
#define MAX_TOKENS 128

/** The functions */
static const struct {
	const char *name;
	css_code_t op;		/**< Operator, or 0 */
	uint8_t least;		/**< Fewest arguments */
	uint8_t most;		/**< Most arguments */
	bool basic;		/**< Whether all parsers know it */
} functions[] = {
	{ "calc", 0, 1, 1, true },
	{ "min", CALC_MIN, 1, 255, true },
	{ "max", CALC_MAX, 1, 255, true },
	{ "clamp", 0, 3, 3, true },
	{ "round", CALC_ROUND, 1, 2, false },
	{ "mod", CALC_MOD, 2, 2, false },
	{ "rem", CALC_REM, 2, 2, false },
	{ "abs", CALC_ABS, 1, 1, false },
	{ "sign", CALC_SIGN, 1, 1, false },
	{ "sin", CALC_SIN, 1, 1, false },
	{ "cos", CALC_COS, 1, 1, false },
	{ "tan", CALC_TAN, 1, 1, false },
	{ "asin", CALC_ASIN, 1, 1, false },
	{ "acos", CALC_ACOS, 1, 1, false },
	{ "atan", CALC_ATAN, 1, 1, false },
	{ "atan2", CALC_ATAN2, 2, 2, false },
	{ "pow", CALC_POW, 2, 2, false },
	{ "sqrt", CALC_SQRT, 1, 1, false },
	{ "hypot", CALC_HYPOT, 1, 255, false },
	{ "log", CALC_LOG, 1, 2, false },
	{ "exp", CALC_EXP, 1, 1, false },
	{ "-webkit-calc", 0, 1, 1, true }
};

/** Numbers that have a name */
static const struct {
	const char *name;
	double value;
} constants[] = {
	{ "pi", M_PI }, { "e", M_E }, { "infinity", INFINITY },
	{ "-infinity", -INFINITY }, { "nan", NAN }
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

/** Tell if a string is a word, in letters of any size. */
static bool is_word(lwc_string *s, const char *word)
{
	size_t length = strlen(word);

	return lwc_string_length(s) == length &&
			strncasecmp(lwc_string_data(s), word, length) == 0;
}

/** Find a function by its token, COUNT(functions) if it is another one. */
static size_t find_function(const css_token *token)
{
	size_t i = COUNT(functions);

	if (token != NULL && token->type == CSS_TOKEN_FUNCTION)
		for (i = 0; i < COUNT(functions); i++)
			if (is_word(token->idata, functions[i].name))
				break;
	return i;
}

/** Find a constant by its token, COUNT(constants) if it is another one. */
static size_t find_constant(const css_token *token)
{
	size_t i = COUNT(constants);

	if (token != NULL && token->type == CSS_TOKEN_IDENT)
		for (i = 0; i < COUNT(constants); i++)
			if (is_word(token->idata, constants[i].name))
				break;
	return i;
}

/* Documented in math.h */
bool css__is_calc(css_language *c, const css_token *token)
{
	UNUSED(c);

	return find_function(token) != COUNT(functions);
}

/* Documented in math.h */
css_error css__calc_append(parserutils_buffer *result, css_code_t op)
{
	return css_error_from_parserutils_error(parserutils_buffer_append(
			result, (const uint8_t *) &op, sizeof(op)));
}

/** Add a number to an expression. */
static css_error put_number(parserutils_buffer *result, double value)
{
	css_code_t code[3] = { CALC_PUSH_DOUBLE };
	double scaled = value * (1 << CSS_RADIX_POINT);
	size_t length = 3;

	if (scaled == floor(scaled) && fabs(scaled) < F_MAX &&
			(scaled != 0 || signbit(scaled) == 0)) {
		code[0] = CALC_PUSH_NUMBER;
		code[1] = (css_code_t) (css_fixed) scaled;
		length = 2;
	} else {
		memcpy(code + 1, &value, sizeof(value));
	}
	return css_error_from_parserutils_error(parserutils_buffer_append(
			result, (const uint8_t *) code,
			length * sizeof(*code)));
}

static css_error parse_sum(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, parserutils_buffer *result);

/** Read the way of rounding, and the comma after it. */
static css_code_t rounding(const parserutils_vector *vector, int32_t *ctx)
{
	static const struct {
		const char *name;
		css_code_t op;
	} ways[] = {
		{ "nearest", CALC_ROUND }, { "up", CALC_ROUND_UP },
		{ "down", CALC_ROUND_DOWN }, { "to-zero", CALC_ROUND_ZERO }
	};
	int32_t at = *ctx;
	const css_token *token;
	size_t i;

	consumeWhitespace(vector, &at);
	token = parserutils_vector_iterate(vector, &at);
	if (token == NULL || token->type != CSS_TOKEN_IDENT)
		return CALC_ROUND;
	for (i = 0; i < COUNT(ways); i++)
		if (is_word(token->idata, ways[i].name))
			break;
	consumeWhitespace(vector, &at);
	if (i == COUNT(ways) || tokenIsChar(parserutils_vector_iterate(vector,
			&at), ',') == false)
		return CALC_ROUND;
	*ctx = at;
	return ways[i].op;
}

/** Read the word none, for a side of clamp() that is open. */
static bool take_none(const parserutils_vector *vector, int32_t *ctx)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);

	if (token == NULL || token->type != CSS_TOKEN_IDENT ||
			is_word(token->idata, "none") == false)
		return false;
	parserutils_vector_iterate(vector, ctx);
	return true;
}

/* Documented in math.h */
css_error css__math_arguments(css_language *c, const css_token *name,
		const parserutils_vector *vector, int32_t *ctx,
		parserutils_buffer *result)
{
	size_t which = find_function(name);
	const css_token *token;
	css_error error = CSS_OK;
	unsigned int count = 0;
	bool clamp, low = true, high = true;
	css_code_t op;

	if (which == COUNT(functions))
		return CSS_INVALID;
	op = functions[which].op;
	clamp = functions[which].least == 3;
	if (op == CALC_ROUND)
		op = rounding(vector, ctx);

	do {
		consumeWhitespace(vector, ctx);
		if (clamp && count != 1 && take_none(vector, ctx))
			*(count == 0 ? &low : &high) = false;
		else
			error = parse_sum(c, vector, ctx, result);
		if (error != CSS_OK)
			return error;
		count++;
		if (count > 1 && functions[which].most == 255)
			error = css__calc_append(result, op);
		if (error != CSS_OK)
			return error;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
	} while (tokenIsChar(token, ',') && count < functions[which].most);

	if ((token != NULL && tokenIsChar(token, ')') == false) ||
			count < functions[which].least)
		return CSS_INVALID;
	if (clamp) {
		if (high)
			error = css__calc_append(result, CALC_MIN);
		if (error == CSS_OK && low)
			error = css__calc_append(result, CALC_MAX);
		return error;
	}
	if (op == CALC_HYPOT)
		return count > 1 ? CSS_OK : css__calc_append(result, CALC_ABS);
	if (count < functions[which].most && functions[which].most == 2)
		error = put_number(result, op == CALC_LOG ? M_E : 1);
	if (op == 0 || functions[which].most == 255 || error != CSS_OK)
		return error;
	return css__calc_append(result, op);
}

/** Read a number, a length and so on, a bracket or a function. */
static css_error parse_value(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, parserutils_buffer *result)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	size_t constant = find_constant(token);
	css_code_t push = CALC_PUSH_VALUE;
	css_error error = CSS_INVALID;
	css_fixed length = 0;
	uint32_t unit = 0;
	char text[64];

	if (token == NULL)
		return CSS_INVALID;
	if (tokenIsChar(token, '(')) {
		parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);
		error = parse_sum(c, vector, ctx, result);
		token = parserutils_vector_iterate(vector, ctx);
		if (error == CSS_OK && token != NULL &&
				tokenIsChar(token, ')') == false)
			error = CSS_INVALID;
	} else if (css__is_calc(c, token)) {
		parserutils_vector_iterate(vector, ctx);
		error = css__math_arguments(c, token, vector, ctx, result);
	} else if (constant != COUNT(constants)) {
		parserutils_vector_iterate(vector, ctx);
		error = put_number(result, constants[constant].value);
	} else if (token->type == CSS_TOKEN_NUMBER) {
		parserutils_vector_iterate(vector, ctx);
		snprintf(text, sizeof(text), "%.*s",
				(int) lwc_string_length(token->idata),
				lwc_string_data(token->idata));
		error = put_number(result, strtod(text, NULL));
	} else if (token->type == CSS_TOKEN_DIMENSION ||
			token->type == CSS_TOKEN_PERCENTAGE) {
		error = css__parse_unit_specifier(c, vector, ctx,
				UNIT_CALC_NUMBER, &length, &unit);
		if (error == CSS_OK)
			error = css_error_from_parserutils_error(
					parserutils_buffer_appendv(result, 3,
					&push, sizeof(push),
					&length, sizeof(length),
					&unit, sizeof(unit)));
	}
	if (error == CSS_OK)
		consumeWhitespace(vector, ctx);
	return error;
}

/** Read a product. It stops before what can not be part of it. */
static css_error parse_product(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		parserutils_buffer *result)
{
	css_error error = parse_value(c, vector, ctx, result);
	const css_token *token;
	css_code_t op;

	while (error == CSS_OK) {
		token = parserutils_vector_peek(vector, *ctx);
		if (tokenIsChar(token, '*'))
			op = CALC_MULTIPLY;
		else if (tokenIsChar(token, '/'))
			op = CALC_DIVIDE;
		else
			break;
		parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);
		error = parse_value(c, vector, ctx, result);
		if (error == CSS_OK)
			error = css__calc_append(result, op);
	}
	return error;
}

/** Read a sum. It stops before the comma or the bracket after it. */
static css_error parse_sum(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, parserutils_buffer *result)
{
	css_error error = parse_product(c, vector, ctx, result);
	const css_token *token;
	css_code_t op;

	while (error == CSS_OK) {
		token = parserutils_vector_peek(vector, *ctx);
		if (tokenIsChar(token, '+'))
			op = CALC_ADD;
		else if (tokenIsChar(token, '-'))
			op = CALC_SUBTRACT;
		else if (token == NULL || tokenIsChar(token, ')') ||
				tokenIsChar(token, ','))
			break;
		else
			return CSS_INVALID;
		parserutils_vector_iterate(vector, ctx);
		consumeWhitespace(vector, ctx);
		error = parse_product(c, vector, ctx, result);
		if (error == CSS_OK)
			error = css__calc_append(result, op);
	}
	return error;
}

/* Documented in math.h */
bool css__math_work_out(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, double *value, enum unit *type)
{
	const css_token *name = parserutils_vector_iterate(vector, ctx);
	parserutils_buffer *code;
	bool ok;

	if (parserutils_buffer_create(&code) != PARSERUTILS_OK)
		return false;
	ok = css__math_arguments(c, name, vector, ctx, code) == CSS_OK &&
			css__calc_append(code, CALC_FINISH) == CSS_OK &&
			css__calc_constant((const css_code_t *)(void *)
			code->data, value, type);
	parserutils_buffer_destroy(code);
	return ok;
}

/** Write the result of an expression as the text of a token. */
static void write_result(double value, enum unit type, char *text, size_t size)
{
	const double most = F_MAX / (1 << CSS_RADIX_POINT);
	size_t length;

	value = isnan(value) ? 0 : value > most ? most :
			value < -most ? -most : value;
	snprintf(text, size, "%.8f", value);
	length = strlen(text);
	while (text[length - 1] == '0')
		length--;
	if (text[length - 1] == '.')
		length--;
	snprintf(text + length, size - length, "%s",
			type == UNIT_PX ? "px" : type == UNIT_DEG ? "deg" :
			type == UNIT_MS ? "ms" : type == UNIT_HZ ? "hz" :
			type == UNIT_DPI ? "dpi" : "");
}

/** Change a token of a value. */
static void change_token(css_token *token, css_token_type type,
		lwc_string *text)
{
	if (token->idata != NULL)
		lwc_string_unref(token->idata);
	token->idata = text;
	token->type = type;
}

/* Documented in math.h */
void css__math_fold(css_language *c, const parserutils_vector *vector,
		int32_t ctx)
{
	const css_token *token;
	lwc_string *calc, *number;
	char text[64];
	enum unit type;
	double value;
	int32_t start, at, i;
	unsigned int depth;
	size_t which;
	bool special;

	for (start = ctx; (token = parserutils_vector_peek(vector, start)) !=
			NULL; start++) {
		which = find_function(token);
		if (which == COUNT(functions))
			continue;
		special = functions[which].basic == false;
		depth = 1;
		for (at = start + 1; depth != 0 && (token =
				parserutils_vector_peek(vector, at)) != NULL;
				at++) {
			which = find_function(token);
			if (which != COUNT(functions) ?
					functions[which].basic == false :
					find_constant(token) !=
					COUNT(constants))
				special = true;
			if (token->type == CSS_TOKEN_FUNCTION ||
					tokenIsChar(token, '('))
				depth++;
			else if (tokenIsChar(token, ')'))
				depth--;
		}
		if (depth != 0)
			return;
		i = start;
		if (special == false || at < start + 3 ||
				css__math_work_out(c, vector, &i, &value, &type) == false)
			continue;
		write_result(value, type, text, sizeof(text));
		if (lwc_intern_string(text, strlen(text), &number) !=
				lwc_error_ok)
			return;
		if (lwc_intern_string("calc", 4, &calc) != lwc_error_ok) {
			lwc_string_unref(number);
			return;
		}
		change_token((css_token *) parserutils_vector_peek(vector,
				start), CSS_TOKEN_FUNCTION, calc);
		change_token((css_token *) parserutils_vector_peek(vector,
				start + 1), type == UNIT_CALC_NUMBER ?
				CSS_TOKEN_NUMBER : CSS_TOKEN_DIMENSION, number);
		for (i = start + 2; i < at - 1; i++)
			change_token((css_token *) parserutils_vector_peek(
					vector, i), CSS_TOKEN_S, NULL);
		start = at - 1;
	}
}

/** Whether a character can be in a name. */
static bool is_name(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
			(c >= '0' && c <= '9') || c == '-' || c == '_' ||
			(c & 0x80) != 0;
}

/** Whether a number starts at a place of a text. */
static bool is_number(const char *p, const char *end)
{
	if (p < end && (*p == '+' || *p == '-'))
		p++;
	if (p < end && *p == '.')
		p++;
	return p < end && *p >= '0' && *p <= '9';
}

/** Read one token of a text. */
static bool read_token(const char **from, const char *end, css_token *token)
{
	const char *p = *from, *start = p;

	memset(token, 0, sizeof(*token));
	if (strchr(" \t\r\n\f", *p) != NULL) {
		while (p < end && *p != '\0' && strchr(" \t\r\n\f", *p) !=
				NULL)
			p++;
		token->type = CSS_TOKEN_S;
		*from = p;
		return true;
	}
	if (is_number(p, end)) {
		p++;
		while (p < end && ((*p >= '0' && *p <= '9') || (*p == '.' &&
				is_number(p, end))))
			p++;
		if (p < end && (*p | 32) == 'e' && is_number(p + 1, end) &&
				p[1] != '.')
			for (p += 2; p < end && *p >= '0' && *p <= '9'; p++)
				;
		token->type = CSS_TOKEN_NUMBER;
		if (p < end && *p == '%') {
			token->type = CSS_TOKEN_PERCENTAGE;
		} else if (p < end && is_name(*p)) {
			token->type = CSS_TOKEN_DIMENSION;
			while (p < end && is_name(*p))
				p++;
		}
	} else if (is_name(*p) && (*p != '-' || (p + 1 < end &&
			is_name(p[1])))) {
		while (p < end && is_name(*p))
			p++;
		token->type = p < end && *p == '(' ? CSS_TOKEN_FUNCTION :
				CSS_TOKEN_IDENT;
	} else {
		p++;
		token->type = CSS_TOKEN_CHAR;
	}
	*from = p + (token->type == CSS_TOKEN_FUNCTION ||
			token->type == CSS_TOKEN_PERCENTAGE);
	return lwc_intern_string(start, p - start, &token->idata) ==
			lwc_error_ok;
}

/* Documented in math.h */
bool css__math_text(const char **from, const char *end, double *value,
		enum unit *type)
{
	parserutils_vector *vector;
	const css_token *old;
	const char *p = *from;
	css_token token;
	unsigned int depth = 0, count = 0;
	int32_t ctx = 0;
	bool ok = true;

	if (parserutils_vector_create(sizeof(token), 16, &vector) !=
			PARSERUTILS_OK)
		return false;
	do {
		ok = p < end && count++ < MAX_TOKENS &&
				read_token(&p, end, &token);
		if (ok && parserutils_vector_append(vector, &token) !=
				PARSERUTILS_OK) {
			if (token.idata != NULL)
				lwc_string_unref(token.idata);
			ok = false;
		}
		if (ok && (token.type == CSS_TOKEN_FUNCTION ||
				tokenIsChar(&token, '(')))
			depth++;
		else if (ok && tokenIsChar(&token, ')'))
			depth--;
	} while (ok && depth != 0);
	ok = ok && css__is_calc(NULL, parserutils_vector_peek(vector, 0)) &&
			css__math_work_out(NULL, vector, &ctx, value, type);
	ctx = 0;
	while ((old = parserutils_vector_iterate(vector, &ctx)) != NULL)
		if (old->idata != NULL)
			lwc_string_unref(old->idata);
	parserutils_vector_destroy(vector);
	if (ok)
		*from = p;
	return ok;
}
