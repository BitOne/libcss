/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2024 Daniel Silverstone <dsilvers@netsurf-browser.org>
 */

#ifndef css_select_calc_h_
#define css_select_calc_h_

#include <stdint.h>

#include "bytecode/bytecode.h"
#include "libcss/errors.h"
#include "libcss/hint.h"
#include "libcss/unit.h"

typedef struct {
	unit unit;
	css_fixed value;
} css_calculator_stack_entry;

typedef struct {
	uint32_t refcount;
	css_calculator_stack_entry *stack;
	size_t stack_alloc;
	size_t stack_ptr;
#ifndef NDEBUG
	lwc_string *canary;
#endif
} css_calculator;

/**
 * Create a new CSS calculator
 *
 * This creates a new CSS calculator with a reference count of one.
 *
 * The caller is responsible for calling \ref css_calculator_unref
 * when it is done with this calculator.
 *
 * \param out The created calculator in saved here
 * \return CSS_OK if no problems were encountered, likely CSS_NOMEM if there
 * were
 */
css_error css_calculator_create(css_calculator **out);

/**
 * Add a ref to a CSS calculator
 *
 * If you are storing a calculator in more than one place you should ref
 * it when storing it into a new place.  You will neeed to call \ref
 * css_calculator_unref to match any call to this.
 *
 * \param calc The calculator to add a reference to
 * \return The same calculator pointer for ease of use
 */
css_calculator *css_calculator_ref(css_calculator *calc);

/**
 * Unref a CSS calculator
 *
 * Every call to \ref css_calculator_create or \ref css_calculator_ref must be
 * matched with a call to this function.  When the last ref is removed then
 * the underlying calculator is freed.
 *
 * \param calc The calculator to unref
 */
void css_calculator_unref(css_calculator *calc);

/**
 * Perform a calculation
 *
 * To resolve the value of a calc() property, call this function.  This will
 * interpret the bytecode in the given expression, with the given display
 * context and available space, and will fill out the computed unit and value.
 *
 * \param calc The calculator to use
 * \param unit_ctx The display context for resolving units
 * \param available The available space (for percentages)
 * \param style The style from which the expression was derived
 * \param expr The expression to compute
 * \param unit_out The computed unit is placed here
 * \param value_out The computed value is placed here
 * \return CSS_OK if computation succeeded, otherwise likely CSS_INVALID or
 * CSS_NOMEM
 */
css_error css_calculator_calculate(css_calculator *calc,
				   const css_unit_ctx *unit_ctx,
				   int32_t available, lwc_string *expr,
				   const css_computed_style *style,
				   css_unit *unit_out, css_fixed *value_out);

/**
 * Convert a length to CSS pixels for an expression.
 *
 * \param pw     Private data of the caller
 * \param value  The length
 * \param unit   Its unit, never a percentage
 * \return the length in CSS pixels
 */
typedef css_fixed (*css_calc_length)(void *pw, css_fixed value, css_unit unit);

/**
 * Evaluate an expression.
 *
 * \param code       The expression, ends with CALC_FINISH
 * \param length     Function that converts lengths
 * \param pw         Private data for the function
 * \param base       What 100% is, in CSS pixels
 * \param unit_out   Set to UNIT_PX, UNIT_CALC_NUMBER, UNIT_DEG, UNIT_MS,
 *                   UNIT_HZ or UNIT_DPI
 * \param value_out  Set to the value
 * \return CSS_OK, or CSS_INVALID if the types do not fit
 */
css_error css__calc_run(const css_code_t *code, css_calc_length length,
		void *pw, css_fixed base, unit *unit_out,
		css_fixed *value_out);

/**
 * Get the type of the result of an expression. Lengths and percentages are
 * UNIT_PX. A value without relative lengths is also computed.
 *
 * \param code      The expression
 * \param type      Set to the type, as in css__calc_run()
 * \param value     Set to the value if it is constant
 * \param constant  Set to whether the value is constant
 * \param percent   Set to whether there is a percentage
 * \return CSS_OK, or CSS_INVALID if the types do not fit
 */
css_error css__calc_type(const css_code_t *code, unit *type, css_fixed *value,
		bool *constant, bool *percent);

/**
 * Work out an expression that depends on nothing.
 *
 * \param code   The expression
 * \param value  Set to the value
 * \param type   Set to the type, as in css__calc_run()
 * \return false if it depends on something, or if the types do not fit
 */
bool css__calc_constant(const css_code_t *code, double *value, unit *type);

/**
 * Get the number of an expression. Equal expressions have equal numbers, so
 * the number can be the value of a length with the unit CSS_UNIT_CALC. The
 * expression is kept until the program ends.
 *
 * \return the number, or 0 if memory is short
 */
css_fixed css__calc_number(lwc_string *expr);

/** Get the code of an expression by its number. */
const css_code_t *css__calc_code(css_fixed number);

/** Tell if an expression has a percentage. */
bool css__calc_has_percent(css_fixed number);

/** Tell if there is any expression. */
bool css__calc_used(void);

/**
 * Resolve a length that is an expression as far as possible.
 *
 * \param style     The style of the element, with an absolute font size
 * \param unit_ctx  Length conversion context
 * \param value     The length, updated
 * \param unit      Its unit, updated
 */
css_error css__calc_resolve(const css_computed_style *style,
		const css_unit_ctx *unit_ctx, css_fixed *value, css_unit *unit);

/**
 * Make the expression of a font size absolute.
 *
 * \param value      The size, updated
 * \param unit       Its unit, updated
 * \param parent     Font size of the parent, absolute
 * \param root       Font size of the root element, absolute
 */
css_error css__calc_font_size(css_fixed *value, css_unit *unit,
		const css_hint_length *parent, const css_hint_length *root);

#endif /* css_select_calc_h_ */
