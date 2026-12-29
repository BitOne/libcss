/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_parse_math_h_
#define css_parse_math_h_

#include <stdbool.h>

#include "bytecode/bytecode.h"
#include "parse/language.h"

/** Tell if a token starts one of the functions of mathematics. */
bool css__is_calc(css_language *c, const css_token *token);

/**
 * Parse the arguments and the end of a function of mathematics.
 *
 * \param c       Parsing context
 * \param name    The token of the function, which is already consumed
 * \param vector  Vector of tokens
 * \param ctx     Place in the vector, updated
 * \param result  Buffer to add the bytecode to, without CALC_FINISH
 */
css_error css__math_arguments(css_language *c, const css_token *name,
		const parserutils_vector *vector, int32_t *ctx,
		parserutils_buffer *result);

/**
 * Work out a function that depends on nothing.
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Place of the function, updated to its end
 * \param value   Updated to the result
 * \param type    Updated to its unit, as in css__calc_run()
 * \return false if it is wrong, or depends on something
 */
bool css__math_work_out(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, double *value, enum unit *type);

/** Add a word to an expression. */
css_error css__calc_append(parserutils_buffer *result, css_code_t op);

/**
 * Work out the functions that depend on nothing, before a value is parsed.
 *
 * Only what the parsers of the properties can not read themselves is changed.
 * It becomes calc() with one number in it.
 */
void css__math_fold(css_language *c, const parserutils_vector *vector,
		int32_t ctx);

/**
 * Work out a function of mathematics in a text.
 *
 * \param from   Start of the text, updated to the end of the function
 * \param end    End of the text
 * \param value  Updated to the result
 * \param type   Updated to its unit, as in css__calc_run()
 * \return false if it is wrong, or depends on something
 */
bool css__math_text(const char **from, const char *end, double *value,
		enum unit *type);

#endif
