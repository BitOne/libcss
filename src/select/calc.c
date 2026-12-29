/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2024 Daniel Silverstone <dsilvers@netsurf-browser.org>
 */

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "libcss/hint.h"

#include "select/calc.h"
#include "select/helpers.h"
#include "select/unit.h"

#include "utils/utils.h"

/** The default number of entries on a calculator stack */
#define DEFAULT_STACK_SIZE 32

#ifndef NDEBUG
#define CANARY "A css_calculator has leaked"
#define CANARY_SLEN SLEN(CANARY)
#endif

/****************************** Allocation **********************************/

/* Exported function, documented in calc.h */
css_error css_calculator_create(css_calculator **out)
{
	*out = calloc(1, sizeof(css_calculator));
	if (*out == NULL) {
		return CSS_NOMEM;
	}

#ifndef NDEBUG
	if (lwc_intern_string(CANARY, CANARY_SLEN, &((*out)->canary)) !=
	    lwc_error_ok) {
		free(*out);
		*out = NULL;
		return CSS_NOMEM;
	}
#endif

	(*out)->stack =
	    calloc(DEFAULT_STACK_SIZE, sizeof(css_calculator_stack_entry));
	if ((*out)->stack == NULL) {
#ifndef NDEBUG
		lwc_string_unref((*out)->canary);
#endif
		free(*out);
		*out = NULL;
		return CSS_NOMEM;
	}

	(*out)->refcount = 1;
	(*out)->stack_alloc = DEFAULT_STACK_SIZE;
	(*out)->stack_ptr = 0;

	return CSS_OK;
}

/* Exported function, documented in calc.h */
css_calculator *css_calculator_ref(css_calculator *calc)
{
	calc->refcount += 1;
	return calc;
}

/* Exported function, documented in calc.h */
void css_calculator_unref(css_calculator *calc)
{
	calc->refcount -= 1;
	if (calc->refcount == 0) {
#ifndef NDEBUG
		lwc_string_unref(calc->canary);
#endif
		free(calc->stack);
		free(calc);
	}
}

/****************************** Compute ************************************/

/** The deepest stack of an expression. */
#define CALC_DEPTH 64

/** A value on the stack. */
struct calc_value {
	unit unit;
	int power;	/**< How often the unit is multiplied, 0 for a number */
	double value;
};

/** Tell if an operator is not part of a sum, min() or max(). */
static bool calc_is_special(css_code_t op)
{
	switch (op) {
	case CALC_PUSH_VALUE:
	case CALC_PUSH_NUMBER:
	case CALC_PUSH_DOUBLE:
	case CALC_ADD:
	case CALC_SUBTRACT:
	case CALC_MULTIPLY:
	case CALC_DIVIDE:
	case CALC_MIN:
	case CALC_MAX:
		return false;
	default:
		return true;
	}
}

/** Get how many values an instruction takes from the stack. */
static unsigned int calc_arguments(css_code_t op)
{
	switch (op) {
	case CALC_PUSH_VALUE:
	case CALC_PUSH_NUMBER:
	case CALC_PUSH_DOUBLE:
		return 0;
	case CALC_ABS:
	case CALC_SIGN:
	case CALC_SIN:
	case CALC_COS:
	case CALC_TAN:
	case CALC_ASIN:
	case CALC_ACOS:
	case CALC_ATAN:
	case CALC_SQRT:
	case CALC_EXP:
		return 1;
	default:
		return 2;
	}
}

/** Get the CSS pixels in an absolute unit, or 0 for another one. */
static double calc_absolute(unit u)
{
	switch (u) {
	case UNIT_PX:
		return 1;
	case UNIT_IN:
		return 96;
	case UNIT_CM:
		return 96 / 2.54;
	case UNIT_MM:
		return 96 / 25.4;
	case UNIT_Q:
		return 96 / 101.6;
	case UNIT_PT:
		return 96 / 72.0;
	case UNIT_PC:
		return 16;
	default:
		return 0;
	}
}

/** Convert a value to the usual unit of its type. */
static css_error calc_normalise(struct calc_value *v, css_calc_length length,
		void *pw, css_fixed base)
{
	css_fixed f = (css_fixed) v->value;

	v->power = 1;
	if (v->unit == UNIT_PCT) {
		v->value = v->value * base / F_100;
		v->unit = UNIT_PX;
	} else if (v->unit & UNIT_LENGTH) {
		if (calc_absolute(v->unit) != 0)
			v->value *= calc_absolute(v->unit);
		else
			v->value = length(pw, f, css__to_css_unit(v->unit));
		v->unit = UNIT_PX;
	} else if (v->unit & UNIT_ANGLE) {
		if (v->unit == UNIT_TURN)
			v->value *= 360;
		else if (v->unit == UNIT_GRAD)
			v->value *= 0.9;
		else if (v->unit == UNIT_RAD)
			v->value *= 180 / M_PI;
		v->unit = UNIT_DEG;
	} else if (v->unit & UNIT_TIME) {
		if (v->unit == UNIT_S)
			v->value *= 1000;
		v->unit = UNIT_MS;
	} else if (v->unit & UNIT_FREQ) {
		if (v->unit == UNIT_KHZ)
			v->value *= 1000;
		v->unit = UNIT_HZ;
	} else if (v->unit & UNIT_RESOLUTION) {
		if (v->unit == UNIT_DPCM)
			v->value *= 2.54;
		else if (v->unit == UNIT_DPPX)
			v->value *= 96;
		v->unit = UNIT_DPI;
	} else if (v->unit == UNIT_CALC_NUMBER) {
		v->power = 0;
	} else {
		return CSS_INVALID;
	}
	return CSS_OK;
}

/** Round a value to a multiple of a step. */
static double calc_round(css_code_t op, double value, double step)
{
	double low, high;

	if (isnan(value) || isnan(step) || step == 0 ||
			(isinf(value) && isinf(step)))
		return NAN;
	if (isinf(value))
		return value;
	if (isinf(step)) {
		if (op == CALC_ROUND_UP && value > 0)
			return INFINITY;
		if (op == CALC_ROUND_DOWN && value < 0)
			return -INFINITY;
		return copysign(0, value);
	}
	step = fabs(step);
	low = floor(value / step) * step;
	high = ceil(value / step) * step;
	switch (op) {
	case CALC_ROUND_UP:
		return high;
	case CALC_ROUND_DOWN:
		return low;
	case CALC_ROUND_ZERO:
		return value < 0 ? high : low;
	default:
		return value - low < high - value ? low : high;
	}
}

/** Get what is left of a value after a division. */
static double calc_modulus(css_code_t op, double value, double step)
{
	double left;

	if (step == 0 || isinf(value) || isnan(value) || isnan(step))
		return NAN;
	if (isinf(step))
		return op == CALC_REM || value == 0 ||
				signbit(value) == signbit(step) ? value : NAN;
	left = fmod(value, step);
	if (op == CALC_MOD && left != 0 && (left < 0) != (step < 0))
		left += step;
	return left;
}

/** Apply a function with one argument. */
static css_error calc_operate_one(css_code_t op, struct calc_value *a)
{
	const double one = INTTOFIX(1);
	const double angle = a->value / one * (a->power == 0 ? 1 : M_PI / 180);
	const double v = a->value / one;
	const bool is_angle = a->unit == UNIT_DEG && a->power == 1;

	if (op == CALC_ABS) {
		a->value = fabs(a->value);
		return CSS_OK;
	}
	if (a->power != 0 && op != CALC_SIGN && (is_angle == false ||
			(op != CALC_SIN && op != CALC_COS && op != CALC_TAN)))
		return CSS_INVALID;
	a->unit = UNIT_CALC_NUMBER;
	a->power = 0;
	switch (op) {
	case CALC_SIGN:
		a->value = v > 0 ? one : v < 0 ? -one : a->value;
		break;
	case CALC_SIN:
		a->value = one * sin(angle);
		break;
	case CALC_COS:
		a->value = one * cos(angle);
		break;
	case CALC_TAN:
		a->value = one * tan(angle);
		if (fabs(a->value) > 1e15 * one)
			a->value = a->value > 0 ? INFINITY : -INFINITY;
		break;
	case CALC_SQRT:
		a->value = one * sqrt(v);
		break;
	case CALC_EXP:
		a->value = one * exp(v);
		break;
	default:
		a->value = one * 180 / M_PI * (op == CALC_ASIN ? asin(v) :
				op == CALC_ACOS ? acos(v) : atan(v));
		a->unit = UNIT_DEG;
		a->power = 1;
		break;
	}
	return CSS_OK;
}

/** Apply an operator to two values. The result goes in the first. */
static css_error calc_operate(css_code_t op, struct calc_value *a,
		const struct calc_value *b)
{
	const double one = INTTOFIX(1);

	switch (op) {
	case CALC_MULTIPLY:
	case CALC_DIVIDE:
		if (a->power != 0 && b->power != 0 && a->unit != b->unit)
			return CSS_INVALID;
		if (a->power == 0)
			a->unit = b->unit;
		a->power += op == CALC_MULTIPLY ? b->power : -b->power;
		if (a->power == 0)
			a->unit = UNIT_CALC_NUMBER;
		a->value = op == CALC_MULTIPLY ? a->value * b->value / one :
				a->value * one / b->value;
		return CSS_OK;
	case CALC_POW:
	case CALC_LOG:
		if (a->power != 0 || b->power != 0)
			return CSS_INVALID;
		a->value /= one;
		a->value = one * (op == CALC_POW ? pow(a->value,
				b->value / one) : log(a->value) /
				log(b->value / one));
		return CSS_OK;
	default:
		break;
	}
	if (a->unit != b->unit || a->power != b->power)
		return CSS_INVALID;
	switch (op) {
	case CALC_ADD:
		a->value += b->value;
		return CSS_OK;
	case CALC_SUBTRACT:
		a->value -= b->value;
		return CSS_OK;
	case CALC_MIN:
	case CALC_MAX:
		if (isnan(b->value) || (op == CALC_MIN ? b->value < a->value :
				b->value > a->value))
			a->value = b->value;
		return CSS_OK;
	case CALC_ROUND:
	case CALC_ROUND_UP:
	case CALC_ROUND_DOWN:
	case CALC_ROUND_ZERO:
		a->value = calc_round(op, a->value, b->value);
		return CSS_OK;
	case CALC_MOD:
	case CALC_REM:
		a->value = calc_modulus(op, a->value, b->value);
		return CSS_OK;
	case CALC_HYPOT:
		a->value = hypot(a->value, b->value);
		return CSS_OK;
	case CALC_ATAN2:
		a->value = one * atan2(a->value, b->value) * 180 / M_PI;
		a->unit = UNIT_DEG;
		a->power = 1;
		return CSS_OK;
	default:
		return CSS_INVALID;
	}
}

/** Evaluate an expression, see css__calc_run(). The value is not rounded. */
static css_error calc_evaluate(const css_code_t *code, css_calc_length length,
		void *pw, css_fixed base, unit *unit_out, double *value_out)
{
	struct calc_value stack[CALC_DEPTH];
	unsigned int depth = 0, count;
	css_error error;

	while (*code != CALC_FINISH) {
		css_code_t op = *code++;

		count = calc_arguments(op);
		if (depth < count || depth == CALC_DEPTH)
			return CSS_INVALID;
		if (op == CALC_PUSH_DOUBLE) {
			memcpy(&stack[depth].value, code, sizeof(double));
			stack[depth].value *= INTTOFIX(1);
			stack[depth].unit = UNIT_CALC_NUMBER;
			stack[depth++].power = 0;
			code += 2;
			error = CSS_OK;
		} else if (count == 0) {
			stack[depth].value = (css_fixed) *code++;
			stack[depth].unit = op == CALC_PUSH_VALUE ?
					(unit) *code++ : UNIT_CALC_NUMBER;
			error = calc_normalise(&stack[depth], length, pw,
					base);
			depth++;
		} else if (count == 1) {
			error = calc_operate_one(op, &stack[depth - 1]);
		} else {
			depth--;
			error = calc_operate(op, &stack[depth - 1],
					&stack[depth]);
		}
		if (error != CSS_OK)
			return error;
	}
	if (depth != 1 || stack[0].power != (stack[0].unit != UNIT_CALC_NUMBER))
		return CSS_INVALID;

	*unit_out = stack[0].unit;
	*value_out = stack[0].value;
	return CSS_OK;
}

/* Exported function, documented in calc.h */
css_error css__calc_run(const css_code_t *code, css_calc_length length,
		void *pw, css_fixed base, unit *unit_out, css_fixed *value_out)
{
	double value;
	css_error error = calc_evaluate(code, length, pw, base, unit_out,
			&value);

	if (error != CSS_OK)
		return error;
	if (isnan(value))
		*value_out = 0;
	else if (value >= F_MAX)
		*value_out = F_MAX;
	else if (value <= F_MIN)
		*value_out = F_MIN;
	else
		*value_out = (css_fixed) (value + (value < 0 ? -0.5 : 0.5));
	return CSS_OK;
}

/** Note that there is a length that depends on something. */
static css_fixed calc_constant_length(void *pw, css_fixed value, css_unit unit)
{
	UNUSED(unit);

	*(bool *) pw = false;
	return value;
}

/** Find the next instruction of an expression. */
static const css_code_t *calc_next(const css_code_t *code)
{
	return code + (*code == CALC_PUSH_VALUE || *code == CALC_PUSH_DOUBLE ?
			3 : *code == CALC_PUSH_NUMBER ? 2 : 1);
}

/* Exported function, documented in calc.h */
css_error css__calc_type(const css_code_t *code, unit *type, css_fixed *value,
		bool *constant, bool *percent)
{
	const css_code_t *c;
	bool fixed = true;
	css_error error;

	*percent = false;
	for (c = code; *c != CALC_FINISH; c = calc_next(c)) {
		if (*c == CALC_PUSH_VALUE && c[2] == UNIT_PCT)
			*percent = true;
	}
	error = css__calc_run(code, calc_constant_length, &fixed, F_100, type,
			value);
	*constant = fixed && *percent == false;
	return error;
}

/* Exported function, documented in calc.h */
bool css__calc_constant(const css_code_t *code, double *value, unit *type)
{
	const css_code_t *c;
	bool fixed = true;

	for (c = code; *c != CALC_FINISH; c = calc_next(c)) {
		if (*c == CALC_PUSH_VALUE && c[2] == UNIT_PCT)
			return false;
	}
	if (calc_evaluate(code, calc_constant_length, &fixed, F_100, type,
			value) != CSS_OK || fixed == false)
		return false;
	*value /= INTTOFIX(1);
	return true;
}

/** The expressions that got a number. */
static struct {
	struct {
		lwc_string *expr;
		bool percent;
	} *entries;
	uint32_t count;
	uint32_t allocated;
	uint32_t *slots;	/**< Numbers by hash, 0 is free */
	uint32_t slot_count;	/**< A power of two */
} known;

/** Put a number in the slots. */
static void calc_add_slot(uint32_t number)
{
	uint32_t i = lwc_string_hash_value(known.entries[number - 1].expr);

	while (known.slots[i & (known.slot_count - 1)] != 0)
		i++;
	known.slots[i & (known.slot_count - 1)] = number;
}

/** Make room for one more expression. */
static bool calc_grow(void)
{
	uint32_t size = known.allocated == 0 ? 64 : known.allocated * 2, i;
	void *entries;
	uint32_t *slots;

	if (known.count < known.allocated)
		return true;
	entries = realloc(known.entries, size * sizeof(*known.entries));
	if (entries == NULL)
		return false;
	known.entries = entries;
	slots = calloc(size * 2, sizeof(*slots));
	if (slots == NULL)
		return false;
	free(known.slots);
	known.slots = slots;
	known.slot_count = size * 2;
	known.allocated = size;
	for (i = 1; i <= known.count; i++)
		calc_add_slot(i);
	return true;
}

/* Exported function, documented in calc.h */
css_fixed css__calc_number(lwc_string *expr)
{
	uint32_t i, n;
	const css_code_t *c;

	if (calc_grow() == false)
		return 0;
	for (i = lwc_string_hash_value(expr); (n = known.slots[i &
			(known.slot_count - 1)]) != 0; i++) {
		if (known.entries[n - 1].expr == expr)
			return n;
	}
	known.entries[known.count].expr = lwc_string_ref(expr);
	known.entries[known.count].percent = false;
	for (c = (const css_code_t *)(const void *) lwc_string_data(expr);
			*c != CALC_FINISH; c = calc_next(c)) {
		if (*c == CALC_PUSH_VALUE && c[2] == UNIT_PCT)
			known.entries[known.count].percent = true;
	}
	known.count++;
	calc_add_slot(known.count);
	return known.count;
}

/* Exported function, documented in calc.h */
const css_code_t *css__calc_code(css_fixed number)
{
	static const css_code_t zero[] = { CALC_PUSH_VALUE, 0, UNIT_PX,
			CALC_FINISH };

	if (number < 1 || (uint32_t) number > known.count)
		return zero;
	return (const css_code_t *)(const void *) lwc_string_data(
			known.entries[number - 1].expr);
}

/* Exported function, documented in calc.h */
bool css__calc_has_percent(css_fixed number)
{
	return number >= 1 && (uint32_t) number <= known.count &&
			known.entries[number - 1].percent;
}

/** An expression that is being written. */
struct calc_writer {
	css_code_t code[256];
	unsigned int length;
	bool full;
};

/** Add a word to an expression. */
static void calc_put(struct calc_writer *w, css_code_t word)
{
	if (w->length == sizeof(w->code) / sizeof(*w->code))
		w->full = true;
	else
		w->code[w->length++] = word;
}

/** Get the unit of the bytecode for the units of absolute font sizes. */
static unit calc_from_css_unit(css_unit u)
{
	static const unit units[] = { UNIT_PX, UNIT_IN, UNIT_CM, UNIT_MM,
			UNIT_Q, UNIT_PT, UNIT_PC, UNIT_VH, UNIT_VW, UNIT_VI,
			UNIT_VB, UNIT_VMIN, UNIT_VMAX };
	size_t i;

	for (i = 0; i < sizeof(units) / sizeof(*units); i++) {
		if (css__to_css_unit(units[i]) == u)
			return units[i];
	}
	return UNIT_PX;
}

/** Add a font size times a factor to an expression. */
static void calc_put_size(struct calc_writer *w, const css_hint_length *size,
		css_fixed factor)
{
	const css_code_t *c, *next;

	if (size->unit == CSS_UNIT_CALC) {
		for (c = css__calc_code(size->value); *c != CALC_FINISH;
				c = next) {
			next = calc_next(c);
			while (c != next)
				calc_put(w, *c++);
		}
	} else {
		calc_put(w, CALC_PUSH_VALUE);
		calc_put(w, size->value);
		calc_put(w, calc_from_css_unit(size->unit));
	}
	calc_put(w, CALC_PUSH_NUMBER);
	calc_put(w, factor);
	calc_put(w, CALC_MULTIPLY);
}

/* Exported function, documented in calc.h */
css_error css__calc_font_size(css_fixed *value, css_unit *unit_io,
		const css_hint_length *parent, const css_hint_length *root)
{
	static const css_code_t one[] = { CALC_PUSH_VALUE, 0, 0, CALC_FINISH };
	struct calc_writer w = { .length = 0 };
	css_code_t single[4];
	const css_code_t *c, *next;
	css_fixed v;
	unit type;
	bool constant, percent;
	lwc_string *expr;

	if (*unit_io == CSS_UNIT_CALC) {
		c = css__calc_code(*value);
	} else {
		memcpy(single, one, sizeof(single));
		single[1] = *value;
		single[2] = *unit_io == CSS_UNIT_EM ? UNIT_EM :
				*unit_io == CSS_UNIT_EX ? UNIT_EX :
				*unit_io == CSS_UNIT_CH ? UNIT_CH :
				*unit_io == CSS_UNIT_REM ? UNIT_REM :
				*unit_io == CSS_UNIT_IC ? UNIT_IC :
				*unit_io == CSS_UNIT_CAP ? UNIT_CAP :
				*unit_io == CSS_UNIT_REX ? UNIT_REX :
				*unit_io == CSS_UNIT_RCH ? UNIT_RCH :
				*unit_io == CSS_UNIT_RCAP ? UNIT_RCAP :
				*unit_io == CSS_UNIT_PCT ? UNIT_PCT :
				calc_from_css_unit(*unit_io);
		c = single;
	}
	for (; *c != CALC_FINISH; c = next) {
		next = calc_next(c);
		v = *c == CALC_PUSH_VALUE ? (css_fixed) c[1] : 0;
		if (*c == CALC_PUSH_VALUE && c[2] == UNIT_EM)
			calc_put_size(&w, parent, v);
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_EX)
			calc_put_size(&w, parent, FMUL(v, FLTTOFIX(0.6)));
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_CH)
			calc_put_size(&w, parent, FMUL(v, FLTTOFIX(0.4)));
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_PCT)
			calc_put_size(&w, parent, FDIV(v, F_100));
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_IC)
			calc_put_size(&w, parent, v);
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_CAP)
			calc_put_size(&w, parent, FMUL(v, FLTTOFIX(0.7)));
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_REM)
			calc_put_size(&w, root, v);
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_REX)
			calc_put_size(&w, root, FMUL(v, FLTTOFIX(0.6)));
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_RCH)
			calc_put_size(&w, root, FMUL(v, FLTTOFIX(0.4)));
		else if (*c == CALC_PUSH_VALUE && c[2] == UNIT_RCAP)
			calc_put_size(&w, root, FMUL(v, FLTTOFIX(0.7)));
		else while (c != next)
			calc_put(&w, *c++);
	}
	calc_put(&w, CALC_FINISH);

	if (w.full || css__calc_type(w.code, &type, &v, &constant,
			&percent) != CSS_OK || type != UNIT_PX) {
		*value = parent->value;
		*unit_io = parent->unit;
		return CSS_OK;
	}
	if (constant) {
		*value = v;
		*unit_io = CSS_UNIT_PX;
		return CSS_OK;
	}
	if (lwc_intern_string((const char *) w.code, w.length *
			sizeof(*w.code), &expr) != lwc_error_ok)
		return CSS_NOMEM;
	*value = css__calc_number(expr);
	*unit_io = CSS_UNIT_CALC;
	lwc_string_unref(expr);
	return *value == 0 ? CSS_NOMEM : CSS_OK;
}

/** What the lengths of an expression depend on. */
struct calc_context {
	const css_unit_ctx *unit_ctx;
	const css_computed_style *style;
};

/** Convert a length of an expression with the style of an element. */
static css_fixed calc_style_length(void *pw, css_fixed value, css_unit unit)
{
	const struct calc_context *context = pw;

	return css_unit_len2css_px(context->style, context->unit_ctx, value,
			unit);
}

/* Exported function, documented in calc.h */
css_error css_calculator_calculate(css_calculator *calc,
				   const css_unit_ctx *unit_ctx,
				   int32_t available, lwc_string *expr,
				   const css_computed_style *style,
				   css_unit *unit_out, css_fixed *value_out)
{
	struct calc_context context = { unit_ctx, style };
	unit type;
	css_error error;
	css_fixed number;

	UNUSED(calc);

	number = css__calc_number(expr);
	if (available < 0 && css__calc_has_percent(number))
		return CSS_INVALID;
	error = css__calc_run(css__calc_code(number), calc_style_length,
			&context, css_unit_device2css_px(INTTOFIX(available),
			unit_ctx->device_dpi), &type, value_out);
	if (error == CSS_OK)
		*unit_out = css__to_css_unit(type);
	return error;
}

/* Exported function, documented in calc.h */
bool css__calc_used(void)
{
	return known.count != 0;
}

/** Tell if a unit depends on the window. */
static bool calc_is_viewport(css_code_t u)
{
	return u == UNIT_VW || u == UNIT_VH || u == UNIT_VI || u == UNIT_VB ||
			u == UNIT_VMIN || u == UNIT_VMAX;
}

/* Exported function, documented in calc.h */
css_error css__calc_resolve(const css_computed_style *style,
		const css_unit_ctx *unit_ctx, css_fixed *value, css_unit *unit)
{
	struct calc_writer w = { .length = 0 };
	const css_code_t *c, *next, *code;
	bool viewport = false, percent, fold = true;
	css_fixed low, high;
	lwc_string *expr;

	if (*unit != CSS_UNIT_CALC)
		return CSS_OK;
	code = css__calc_code(*value);
	percent = css__calc_has_percent(*value);
	for (c = code; *c != CALC_FINISH; c = next) {
		next = calc_next(c);
		if (*c == CALC_MIN || (*c == CALC_MAX && *next !=
				CALC_FINISH) || calc_is_special(*c))
			fold = false;
		if (*c == CALC_PUSH_VALUE && calc_is_viewport(c[2]))
			viewport = true;
		if (*c == CALC_PUSH_VALUE && c[2] != UNIT_PCT &&
				(c[2] & UNIT_LENGTH) != 0 &&
				calc_is_viewport(c[2]) == false) {
			calc_put(&w, CALC_PUSH_VALUE);
			calc_put(&w, css_unit_len2css_px(style, unit_ctx, c[1],
					css__to_css_unit(c[2])));
			calc_put(&w, UNIT_PX);
		} else while (c != next) {
			calc_put(&w, *c++);
		}
	}
	calc_put(&w, CALC_FINISH);
	if (percent == false && viewport == false) {
		*value = css_unit_len2css_px(style, unit_ctx, *value, *unit);
		*unit = CSS_UNIT_PX;
		return CSS_OK;
	}
	if (fold && viewport == false) {
		low = css_unit_len2css_px_of(style, unit_ctx, *value, *unit, 0);
		high = css_unit_len2css_px_of(style, unit_ctx, *value, *unit,
				INTTOFIX(1000));
		if (low == 0 && high > 0 && high % 10 == 0 &&
				css_unit_len2css_px_of(style, unit_ctx, *value,
				*unit, INTTOFIX(500)) == high / 2) {
			*value = high / 10;
			*unit = CSS_UNIT_PCT;
			return CSS_OK;
		}
	}
	if (w.full)
		return CSS_OK;
	if (lwc_intern_string((const char *) w.code, w.length *
			sizeof(*w.code), &expr) != lwc_error_ok)
		return CSS_NOMEM;
	*value = css__calc_number(expr);
	lwc_string_unref(expr);
	return *value == 0 ? CSS_NOMEM : CSS_OK;
}

/** Text that is being written. */
struct calc_text {
	char *text;
	size_t size;
	size_t length;
	struct calc_context context;
};

/** Add to a text. */
static void calc_print(struct calc_text *t, const char *format, ...)
{
	va_list args;
	int n;

	va_start(args, format);
	n = vsnprintf(t->text + t->length, t->size - t->length, format, args);
	va_end(args);
	if (n > 0)
		t->length += (size_t) n;
	if (t->length >= t->size)
		t->length = t->size - 1;
}

/** Find where the last operand of a part of an expression starts. */
static unsigned int calc_operand(const css_code_t *code,
		const unsigned int *at, unsigned int end)
{
	unsigned int need = 1;

	while (need != 0 && end != 0) {
		end--;
		need += calc_arguments(code[at[end]]);
		need--;
	}
	return end;
}

static void calc_print_part(struct calc_text *t, const css_code_t *code,
		const unsigned int *at, unsigned int start, unsigned int end,
		bool inner);

/** Write a function like round() with its arguments. */
static void calc_print_function(struct calc_text *t, const css_code_t *code,
		const unsigned int *at, unsigned int start, unsigned int end)
{
	static const struct {
		css_code_t op;
		const char *name;
	} names[] = {
		{ CALC_ROUND, "round(" }, { CALC_ROUND_UP, "round(up, " },
		{ CALC_ROUND_DOWN, "round(down, " },
		{ CALC_ROUND_ZERO, "round(to-zero, " }, { CALC_MOD, "mod(" },
		{ CALC_REM, "rem(" }, { CALC_ABS, "abs(" },
		{ CALC_SIGN, "sign(" }, { CALC_SIN, "sin(" },
		{ CALC_COS, "cos(" }, { CALC_TAN, "tan(" },
		{ CALC_ASIN, "asin(" }, { CALC_ACOS, "acos(" },
		{ CALC_ATAN, "atan(" }, { CALC_ATAN2, "atan2(" },
		{ CALC_POW, "pow(" }, { CALC_SQRT, "sqrt(" },
		{ CALC_HYPOT, "hypot(" }, { CALC_LOG, "log(" },
		{ CALC_EXP, "exp(" }
	};
	css_code_t op = code[at[end - 1]];
	unsigned int middle = calc_operand(code, at, end - 1);
	size_t i;

	for (i = 0; i < sizeof(names) / sizeof(*names); i++)
		if (names[i].op == op)
			calc_print(t, "%s", names[i].name);
	if (calc_arguments(op) == 2) {
		calc_print_part(t, code, at, start, middle, true);
		calc_print(t, ", ");
	}
	calc_print_part(t, code, at, middle, end - 1, true);
	calc_print(t, ")");
}

/** Write the first arguments of min() or max(). */
static void calc_print_arguments(struct calc_text *t, const css_code_t *code,
		const unsigned int *at, unsigned int start, unsigned int end,
		css_code_t op)
{
	unsigned int middle;

	if (code[at[end - 1]] != op) {
		calc_print_part(t, code, at, start, end, true);
		return;
	}
	middle = calc_operand(code, at, end - 1);
	calc_print_arguments(t, code, at, start, middle, op);
	calc_print(t, ", ");
	calc_print_part(t, code, at, middle, end - 1, true);
}

/**
 * Write a part of an expression.
 *
 * \param t      The text
 * \param code   The expression
 * \param at     Where each instruction is
 * \param start  First instruction of the part
 * \param end    After the last instruction of the part
 * \param inner  Whether calc() is not needed around it
 */
static void calc_print_part(struct calc_text *t, const css_code_t *code,
		const unsigned int *at, unsigned int start, unsigned int end,
		bool inner)
{
	css_code_t part[256 + 1];
	css_code_t op = code[at[end - 1]];
	unsigned int i, middle, length = at[end] - at[start];
	bool linear = true, percent = false;
	css_fixed low, high;
	unit type;

	for (i = start; i < end; i++) {
		if (code[at[i]] == CALC_MIN || code[at[i]] == CALC_MAX ||
				calc_is_special(code[at[i]]))
			linear = false;
		if (code[at[i]] == CALC_PUSH_VALUE &&
				code[at[i] + 2] == UNIT_PCT)
			percent = true;
	}
	if (linear || percent == false) {
		memcpy(part, code + at[start], length * sizeof(*part));
		part[length] = CALC_FINISH;
		if (css__calc_run(part, calc_style_length, &t->context, 0,
				&type, &low) != CSS_OK ||
				css__calc_run(part, calc_style_length,
				&t->context, F_100, &type, &high) != CSS_OK)
			return;
		if (type == UNIT_CALC_NUMBER)
			calc_print(t, "%g", FIXTOFLT(low));
		else if (percent == false)
			calc_print(t, "%gpx", FIXTOFLT(low));
		else if (low == 0)
			calc_print(t, "%g%%", FIXTOFLT(high));
		else
			calc_print(t, "%s%g%% %c %gpx%s", inner ? "" : "calc(",
					FIXTOFLT(high - low),
					low < 0 ? '-' : '+',
					FIXTOFLT(low < 0 ? -low : low),
					inner ? "" : ")");
		return;
	}
	if (calc_is_special(op)) {
		calc_print_function(t, code, at, start, end);
		return;
	}
	middle = calc_operand(code, at, end - 1);
	if (op == CALC_MIN || op == CALC_MAX) {
		calc_print(t, op == CALC_MIN ? "min(" : "max(");
		calc_print_arguments(t, code, at, start, middle, op);
		calc_print(t, ", ");
		calc_print_part(t, code, at, middle, end - 1, true);
		calc_print(t, ")");
		return;
	}
	calc_print(t, inner ? "(" : "calc(");
	calc_print_part(t, code, at, start, middle, true);
	calc_print(t, " %c ", (char) op);
	calc_print_part(t, code, at, middle, end - 1, true);
	calc_print(t, ")");
}

/* Exported function, documented in libcss/unit.h. */
void css_unit_calc_text(const css_computed_style *style,
		const css_unit_ctx *ctx, const css_fixed length, char *text,
		size_t size)
{
	struct calc_text t = { text, size, 0, { ctx, style } };
	unsigned int at[256 + 1], count = 0;
	const css_code_t *code = css__calc_code(length), *c;

	text[0] = '\0';
	for (c = code; *c != CALC_FINISH; c = calc_next(c)) {
		if (count == 256 || c - code > 250)
			return;
		at[count++] = c - code;
	}
	at[count] = c - code;
	if (count > 2 && code[at[count - 1]] == CALC_MAX &&
			code[at[count - 2]] == CALC_PUSH_VALUE &&
			code[at[count - 2] + 1] == 0 &&
			code[at[count - 2] + 2] == UNIT_PX)
		count -= 2;
	calc_print_part(&t, code, at, 0, count, false);
}
