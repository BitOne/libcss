/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 *
 * Copyright 2021 Michael Drake <tlsa@netsurf-browser.org>
 */

#include <libcss/stylesheet.h>

#include "utils/utils.h"

#include "bytecode/bytecode.h"
#include "calc.h"
#include "propget.h"
#include "unit.h"

/**
 * Map viewport-relative length units to either vh or vw.
 *
 * Non-viewport-relative units are unchanged.
 *
 * \param[in] style            Reference style.
 * \param[in] viewport_height  Viewport height in px.
 * \param[in] viewport_width   Viewport width in px.
 * \param[in] unit             Unit to map.
 * \return the mapped unit.
 */
static inline css_unit css_unit__map_viewport_units(
		const css_computed_style *style,
		const css_fixed viewport_height,
		const css_fixed viewport_width,
		const css_unit unit)
{
	switch (unit) {
	case CSS_UNIT_VI:
		return (style != NULL && get_writing_mode(style) !=
				CSS_WRITING_MODE_HORIZONTAL_TB) ?
				CSS_UNIT_VH : CSS_UNIT_VW;

	case CSS_UNIT_VB:
		return (style != NULL && get_writing_mode(style) !=
				CSS_WRITING_MODE_HORIZONTAL_TB) ?
				CSS_UNIT_VW : CSS_UNIT_VH;

	case CSS_UNIT_VMIN:
		return (viewport_height < viewport_width) ?
				CSS_UNIT_VH : CSS_UNIT_VW;

	case CSS_UNIT_VMAX:
		return (viewport_height > viewport_width) ?
				CSS_UNIT_VH : CSS_UNIT_VW;

	default:
		return unit;
	}
}

/** The size of the window, for expressions without a style. */
struct viewport {
	const css_computed_style *style;
	css_fixed height;
	css_fixed width;
};

static css_fixed css_unit__absolute_len2pt(
		const css_computed_style *style,
		const css_fixed viewport_height,
		const css_fixed viewport_width,
		const css_fixed length,
		const css_unit unit);

/** Convert a length of the expression of a font size to CSS pixels. */
static css_fixed css_unit__font_length(void *pw, css_fixed value, css_unit unit)
{
	const struct viewport *v = pw;

	return FDIV(FMUL(css_unit__absolute_len2pt(v->style, v->height,
			v->width, value, unit), F_96), F_72);
}

/**
 * Convert an absolute length to points (pt).
 *
 * \param[in] style            Style to get font-size from, or NULL.
 * \param[in] viewport_height  Client viewport height.
 * \param[in] viewport_width   Client viewport width.
 * \param[in] length           Length to convert.
 * \param[in] unit             Current unit of length.
 * \return length in points (pt).
 */
static css_fixed css_unit__absolute_len2pt(
		const css_computed_style *style,
		const css_fixed viewport_height,
		const css_fixed viewport_width,
		const css_fixed length,
		const css_unit unit)
{
	/* Length must not be relative */
	assert(unit != CSS_UNIT_EM &&
	       unit != CSS_UNIT_EX &&
	       unit != CSS_UNIT_CH &&
	       unit != CSS_UNIT_REM);

	switch (css_unit__map_viewport_units(style,
			viewport_height,
			viewport_width,
			unit)) {
	case CSS_UNIT_PX:
		return FDIV(FMUL(length, F_72), F_96);

	case CSS_UNIT_IN:
		return FMUL(length, F_72);

	case CSS_UNIT_CM:
		return FMUL(length, FDIV(F_72, FLTTOFIX(2.54)));

	case CSS_UNIT_MM:
		return FMUL(length, FDIV(F_72, FLTTOFIX(25.4)));

	case CSS_UNIT_Q:
		return FMUL(length, FDIV(F_72, FLTTOFIX(101.6)));

	case CSS_UNIT_PT:
		return length;

	case CSS_UNIT_PC:
		return FMUL(length, INTTOFIX(12));

	case CSS_UNIT_VH:
		return FDIV(FMUL(FDIV(FMUL(length, viewport_height), F_100),
				F_72), F_96);

	case CSS_UNIT_VW:
		return FDIV(FMUL(FDIV(FMUL(length, viewport_width), F_100),
				F_72), F_96);

	case CSS_UNIT_CALC: {
		struct viewport v = { style, viewport_height, viewport_width };
		css_fixed px;
		enum unit type;

		if (css__calc_run(css__calc_code(length),
				css_unit__font_length, &v, 0, &type, &px) !=
				CSS_OK)
			return 0;
		return FDIV(FMUL(px, F_72), F_96);
	}

	default:
		return 0;
	}
}

/* Exported function, documented in libcss/unit.h. */
css_fixed css_unit_font_size_len2pt(
		const css_computed_style *style,
		const css_unit_ctx *ctx,
		const css_fixed length,
		const css_unit unit)
{
	return css_unit__absolute_len2pt(
			style,
			ctx->viewport_height,
			ctx->viewport_width,
			length,
			unit);
}

/**
 * Get font size from a style in CSS pixels.
 *
 * The style should have font size in absolute units.
 *
 * \param[in] style              Style to get font-size from, or NULL.
 * \param[in] font_size_default  Client font size for NULL style.
 * \param[in] font_size_minimum  Client minimum font size clamp.
 * \param[in] viewport_height    Client viewport height.
 * \param[in] viewport_width     Client viewport width.
 * \return font-size in CSS pixels.
 */
static inline css_fixed css_unit__font_size_px(
		const css_computed_style *style,
		const css_fixed font_size_default,
		const css_fixed font_size_minimum,
		const css_fixed viewport_height,
		const css_fixed viewport_width)
{
	css_fixed font_length = 0;
	css_unit font_unit = CSS_UNIT_PT;

	if (style == NULL) {
		return font_size_default;
	}

	get_font_size(style, &font_length, &font_unit);

	if (font_unit != CSS_UNIT_PX) {
		font_length = css_unit__absolute_len2pt(style,
				viewport_height,
				viewport_width,
				font_length,
				font_unit);

		/* Convert from pt to CSS pixels.*/
		font_length = FDIV(FMUL(font_length, F_96), F_72);
	}

	/* Clamp to configured minimum */
	if (font_length < font_size_minimum) {
		font_length = font_size_minimum;
	}

	return font_length;
}

/**
 * Scale a length by an exact ratio.
 *
 * \param[in] length  Length to scale.
 * \param[in] num     Ratio numerator.
 * \param[in] den     Ratio denominator.
 * \return length * num / den, saturated to the css_fixed range.
 */
static inline css_fixed css_unit__scale(
		const css_fixed length,
		const int64_t num,
		const int64_t den)
{
	int64_t v;

	if (num == den)
		return length;
	v = ((int64_t) length * num) / den;

	if (v < F_MIN) {
		return F_MIN;
	}
	if (v > F_MAX) {
		return F_MAX;
	}
	return v;
}

static css_fixed css_unit__len2px(
		const css_unit_len_measure measure,
		const css_computed_style *ref_style,
		const css_computed_style *root_style,
		const css_fixed font_size_default,
		const css_fixed font_size_minimum,
		const css_fixed viewport_height,
		const css_fixed viewport_width,
		const css_fixed length,
		const css_unit unit,
		void *pw);

/** Get the line height of a style in CSS pixels, see css_unit__len2px(). */
static css_fixed css_unit__line_height(
		const css_unit_len_measure measure,
		const css_computed_style *style,
		const css_computed_style *root_style,
		const css_fixed font_size_default,
		const css_fixed font_size_minimum,
		const css_fixed viewport_height,
		const css_fixed viewport_width,
		void *pw)
{
	css_fixed length = 0, size = css_unit__font_size_px(style,
			font_size_default, font_size_minimum, viewport_height,
			viewport_width);
	css_unit unit = CSS_UNIT_PX;
	uint8_t type = style == NULL ? CSS_LINE_HEIGHT_NORMAL :
			get_line_height(style, &length, &unit);

	if (type == CSS_LINE_HEIGHT_NUMBER)
		return FMUL(length, size);
	if (type == CSS_LINE_HEIGHT_DIMENSION && unit == CSS_UNIT_PCT)
		return FDIV(FMUL(length, size), F_100);
	if (type == CSS_LINE_HEIGHT_DIMENSION && unit != CSS_UNIT_CALC &&
			unit != CSS_UNIT_LH && unit != CSS_UNIT_RLH)
		return css_unit__len2px(measure, style, root_style,
				font_size_default, font_size_minimum,
				viewport_height, viewport_width, length, unit,
				pw);
	return measure != NULL ? measure(pw, style, CSS_UNIT_LH) :
			FMUL(size, FLTTOFIX(1.2));
}

/**
 * Convert a length to CSS pixels.
 *
 * \param[in] measure            Client callback for font measuring.
 * \param[in] ref_style          Reference style.  (Element or parent, or NULL).
 * \param[in] root_style         Root element style or NULL.
 * \param[in] font_size_default  Client default font size in CSS pixels.
 * \param[in] font_size_minimum  Client minimum font size in CSS pixels.
 * \param[in] viewport_height    Viewport height in CSS pixels.
 * \param[in] viewport_width     Viewport width in CSS pixels.
 * \param[in] length             The length to convert.
 * \param[in] unit               The unit to convert from.
 * \param[in] pw                 Client private word for measure callback.
 * \return The length in CSS pixels, unrounded.
 */
static css_fixed css_unit__len2px(
		const css_unit_len_measure measure,
		const css_computed_style *ref_style,
		const css_computed_style *root_style,
		const css_fixed font_size_default,
		const css_fixed font_size_minimum,
		const css_fixed viewport_height,
		const css_fixed viewport_width,
		const css_fixed length,
		const css_unit unit,
		void *pw)
{
	switch (css_unit__map_viewport_units(
			ref_style,
			viewport_height,
			viewport_width,
			unit)) {
	case CSS_UNIT_EM:
		return FMUL(length, css_unit__font_size_px(
				ref_style,
				font_size_default,
				font_size_minimum,
				viewport_height,
				viewport_width));

	case CSS_UNIT_EX:
		if (measure != NULL) {
			return FMUL(length,
					measure(pw, ref_style, CSS_UNIT_EX));
		}
		return FMUL(length, FMUL(css_unit__font_size_px(
				ref_style,
				font_size_default,
				font_size_minimum,
				viewport_height,
				viewport_width), FLTTOFIX(0.6)));

	case CSS_UNIT_CH:
		if (measure != NULL) {
			return FMUL(length,
					measure(pw, ref_style, CSS_UNIT_CH));
		}
		return FMUL(length, FMUL(css_unit__font_size_px(
				ref_style,
				font_size_default,
				font_size_minimum,
				viewport_height,
				viewport_width), FLTTOFIX(0.4)));

	case CSS_UNIT_PX:
		return length;

	case CSS_UNIT_IN:
		return css_unit__scale(length, 96, 1);

	case CSS_UNIT_CM:
		/* 96 / 2.54 */
		return css_unit__scale(length, 4800, 127);

	case CSS_UNIT_MM:
		/* 96 / 25.4 */
		return css_unit__scale(length, 480, 127);

	case CSS_UNIT_Q:
		/* 96 / 101.6 */
		return css_unit__scale(length, 120, 127);

	case CSS_UNIT_PT:
		/* 96 / 72 */
		return css_unit__scale(length, 4, 3);

	case CSS_UNIT_PC:
		/* 96 / 6 */
		return css_unit__scale(length, 16, 1);

	case CSS_UNIT_CAP:
	case CSS_UNIT_IC:
	case CSS_UNIT_RCAP:
	case CSS_UNIT_REX:
	case CSS_UNIT_RCH: {
		const css_computed_style *of = unit == CSS_UNIT_CAP ||
				unit == CSS_UNIT_IC ? ref_style : root_style;
		css_unit base = unit == CSS_UNIT_RCAP ? CSS_UNIT_CAP :
				unit == CSS_UNIT_REX ? CSS_UNIT_EX :
				unit == CSS_UNIT_RCH ? CSS_UNIT_CH : unit;

		if (measure != NULL)
			return FMUL(length, measure(pw, of, base));
		return FMUL(length, FMUL(css_unit__font_size_px(of,
				font_size_default, font_size_minimum,
				viewport_height, viewport_width),
				base == CSS_UNIT_IC ? FLTTOFIX(1) :
				base == CSS_UNIT_CAP ? FLTTOFIX(0.7) :
				base == CSS_UNIT_EX ? FLTTOFIX(0.6) :
				FLTTOFIX(0.5)));
	}

	case CSS_UNIT_LH:
	case CSS_UNIT_RLH:
		return FMUL(length, css_unit__line_height(measure,
				unit == CSS_UNIT_LH ? ref_style : root_style,
				root_style, font_size_default,
				font_size_minimum, viewport_height,
				viewport_width, pw));

	case CSS_UNIT_REM:
		return FMUL(length, css_unit__font_size_px(
				root_style,
				font_size_default,
				font_size_minimum,
				viewport_height,
				viewport_width));

	case CSS_UNIT_VH:
		/* length * viewport_height / 100, both fixed point */
		return css_unit__scale(length, viewport_height,
				100 << CSS_RADIX_POINT);

	case CSS_UNIT_VW:
		return css_unit__scale(length, viewport_width,
				100 << CSS_RADIX_POINT);

	default:
		return 0;
	}
}

/** What the lengths of an expression depend on. */
struct calc_lengths {
	const css_unit_ctx *ctx;
	const css_computed_style *style;
	const css_computed_style *root;
};

/** Convert a length of an expression to CSS pixels. */
static css_fixed css_unit__calc_length(void *pw, css_fixed value,
		css_unit unit)
{
	const struct calc_lengths *l = pw;

	return css_unit__len2px(l->ctx->measure, l->style, l->root,
			l->ctx->font_size_default, l->ctx->font_size_minimum,
			l->ctx->viewport_height, l->ctx->viewport_width,
			value, unit, l->ctx->pw);
}

/** Compute an expression in CSS pixels. */
static css_fixed css_unit__calc(const css_computed_style *style,
		const css_computed_style *root, const css_unit_ctx *ctx,
		css_fixed number, css_fixed base)
{
	struct calc_lengths lengths = { ctx, style, root };
	enum unit type;
	css_fixed px;

	if (css__calc_run(css__calc_code(number), css_unit__calc_length,
			&lengths, base, &type, &px) != CSS_OK)
		return 0;
	return px;
}

/* Exported function, documented in libcss/unit.h. */
bool css_unit_has_percent(css_fixed length, css_unit unit)
{
	return unit == CSS_UNIT_PCT || (unit == CSS_UNIT_CALC &&
			css__calc_has_percent(length));
}

/* Exported function, documented in unit.h. */
css_fixed css_unit_len2px_mq(
		const css_unit_ctx *ctx,
		const css_fixed length,
		const css_unit unit)
{
	/* In the media query context there is no reference or root element
	 * style, so these are hard-coded to NULL. */
	if (unit == CSS_UNIT_CALC)
		return FROUND(css_unit__calc(NULL, NULL, ctx, length, 0));
	return FROUND(css_unit__len2px(
			ctx->measure,
			NULL,
			NULL,
			ctx->font_size_default,
			ctx->font_size_minimum,
			ctx->viewport_height,
			ctx->viewport_width,
			length,
			unit,
			ctx->pw));
}

/* Exported function, documented in libcss/unit.h. */
css_fixed css_unit_len2css_px(
		const css_computed_style *style,
		const css_unit_ctx *ctx,
		const css_fixed length,
		const css_unit unit)
{
	if (unit == CSS_UNIT_CALC)
		return css_unit__calc(style, ctx->root_style, ctx, length, 0);
	return css_unit__len2px(
			ctx->measure,
			style,
			ctx->root_style,
			ctx->font_size_default,
			ctx->font_size_minimum,
			ctx->viewport_height,
			ctx->viewport_width,
			length,
			unit,
			ctx->pw);
}

/**
 * Round a length up that is just below a whole pixel.
 *
 * Fractions such as 0.2 are not exact in fixed point, so that 0.2em of 20px
 * would become 3 pixels, and -0.2em -5 pixels, for a caller that truncates.
 */
static inline css_fixed snap(css_fixed length)
{
	const css_fixed whole = INTTOFIX(1);

	return (length & (whole - 1)) >= whole - whole / 16 ?
			(length | (whole - 1)) + 1 : length;
}

/* Exported function, documented in libcss/unit.h. */
css_fixed css_unit_len2device_px(
		const css_computed_style *style,
		const css_unit_ctx *ctx,
		const css_fixed length,
		const css_unit unit)
{
	css_fixed px = css_unit_len2css_px(style, ctx, length, unit);

	return snap(css_unit__scale(px, ctx->device_dpi, F_96));
}

/* Exported function, documented in libcss/unit.h. */
css_fixed css_unit_len2css_px_of(
		const css_computed_style *style,
		const css_unit_ctx *ctx,
		const css_fixed length,
		const css_unit unit,
		const css_fixed base)
{
	if (unit == CSS_UNIT_PCT)
		return FDIV(FMUL(length, base), F_100);
	if (unit == CSS_UNIT_CALC)
		return css_unit__calc(style, ctx->root_style, ctx, length,
				base);
	return css_unit_len2css_px(style, ctx, length, unit);
}

/* Exported function, documented in libcss/unit.h. */
css_fixed css_unit_len2device_px_of(
		const css_computed_style *style,
		const css_unit_ctx *ctx,
		const css_fixed length,
		const css_unit unit,
		const css_fixed base)
{
	css_fixed px;

	if (unit == CSS_UNIT_PCT)
		return FDIV(FMUL(length, base), F_100);
	if (unit != CSS_UNIT_CALC)
		return css_unit_len2device_px(style, ctx, length, unit);
	px = css_unit__calc(style, ctx->root_style, ctx, length,
			css_unit__scale(base, 96 << CSS_RADIX_POINT,
			ctx->device_dpi));
	return snap(css_unit__scale(px, ctx->device_dpi, F_96));
}

/**
 * Get font size from a computed style.
 *
 * The computed style will have font-size with an absolute unit.
 * If no computed style is given, the client default font-size will be returned.
 *
 * \param[in] style              Reference style.  (Element or parent, or NULL).
 * \param[in] font_size_default  Client default font size in CSS pixels.
 * \return The font size in absolute units.
 */
static inline css_hint_length css_unit__get_font_size(
		const css_computed_style *style,
		css_fixed font_size_default)
{
	css_hint_length size = {
		.value = font_size_default,
		.unit = CSS_UNIT_PX,
	};

	if (style != NULL) {
		enum css_font_size_e status = get_font_size(style,
				&size.value,
				&size.unit);

		UNUSED(status);

		/* The font size must be absolute. */
		assert(status == CSS_FONT_SIZE_DIMENSION);
		assert(size.unit != CSS_UNIT_EM);
		assert(size.unit != CSS_UNIT_EX);
		assert(size.unit != CSS_UNIT_PCT);
	}

	return size;
}

/* Exported function, documented in unit.h. */
css_error css_unit_compute_absolute_font_size(
		const css_hint_length *ref_length,
		const css_computed_style *root_style,
		css_fixed font_size_default,
		css_hint *size)
{
	css_hint_length ref_len = {
		.value = font_size_default,
		.unit = CSS_UNIT_PX,
	};

	if (ref_length != NULL) {
		/* Must be absolute. */
		assert(ref_length->unit != CSS_UNIT_EM);
		assert(ref_length->unit != CSS_UNIT_EX);
		assert(ref_length->unit != CSS_UNIT_PCT);

		ref_len = *ref_length;
	}

	assert(size->status != CSS_FONT_SIZE_INHERIT);

	if (ref_len.unit == CSS_UNIT_CALC && (size->status ==
			CSS_FONT_SIZE_LARGER || size->status ==
			CSS_FONT_SIZE_SMALLER)) {
		size->data.length.value = size->status ==
				CSS_FONT_SIZE_LARGER ? FLTTOFIX(1.2) :
				FDIV(INTTOFIX(1), FLTTOFIX(1.2));
		size->data.length.unit = CSS_UNIT_EM;
		size->status = CSS_FONT_SIZE_DIMENSION;
	}
	if (size->status == CSS_FONT_SIZE_DIMENSION) {
		css_hint_length root = css_unit__get_font_size(root_style,
				font_size_default);

		if (size->data.length.unit == CSS_UNIT_CALC ||
				ref_len.unit == CSS_UNIT_CALC ||
				root.unit == CSS_UNIT_CALC)
			return css__calc_font_size(&size->data.length.value,
					&size->data.length.unit, &ref_len,
					&root);
	}

	switch (size->status) {
	case CSS_FONT_SIZE_XX_SMALL: /* Fall-through. */
	case CSS_FONT_SIZE_X_SMALL:  /* Fall-through. */
	case CSS_FONT_SIZE_SMALL:    /* Fall-through. */
	case CSS_FONT_SIZE_MEDIUM:   /* Fall-through. */
	case CSS_FONT_SIZE_LARGE:    /* Fall-through. */
	case CSS_FONT_SIZE_X_LARGE:  /* Fall-through. */
	case CSS_FONT_SIZE_XX_LARGE:
	{
		static const css_fixed factors[CSS_FONT_SIZE_XX_LARGE] = {
			[CSS_FONT_SIZE_XX_SMALL - 1] = FLTTOFIX(0.5625),
			[CSS_FONT_SIZE_X_SMALL  - 1] = FLTTOFIX(0.6250),
			[CSS_FONT_SIZE_SMALL    - 1] = FLTTOFIX(0.8125),
			[CSS_FONT_SIZE_MEDIUM   - 1] = FLTTOFIX(1.0000),
			[CSS_FONT_SIZE_LARGE    - 1] = FLTTOFIX(1.1250),
			[CSS_FONT_SIZE_X_LARGE  - 1] = FLTTOFIX(1.5000),
			[CSS_FONT_SIZE_XX_LARGE - 1] = FLTTOFIX(2.0000),
		};
		assert(CSS_FONT_SIZE_INHERIT  == 0);
		assert(CSS_FONT_SIZE_XX_SMALL == 1);

		size->data.length.value = FMUL(factors[size->status - 1],
				font_size_default);
		size->data.length.unit = CSS_UNIT_PX;
		size->status = CSS_FONT_SIZE_DIMENSION;
		break;
	}
	case CSS_FONT_SIZE_XXX_LARGE:
		size->data.length.value = 3 * font_size_default;
		size->data.length.unit = CSS_UNIT_PX;
		size->status = CSS_FONT_SIZE_DIMENSION;
		break;

	case CSS_FONT_SIZE_LARGER:
		size->data.length.value = FMUL(ref_len.value, FLTTOFIX(1.2));
		size->data.length.unit = ref_len.unit;
		size->status = CSS_FONT_SIZE_DIMENSION;
		break;

	case CSS_FONT_SIZE_SMALLER:
		size->data.length.value = FDIV(ref_len.value, FLTTOFIX(1.2));
		size->data.length.unit = ref_len.unit;
		size->status = CSS_FONT_SIZE_DIMENSION;
		break;

	case CSS_FONT_SIZE_DIMENSION:
		/* Convert any relative units to absolute. */
		switch (size->data.length.unit) {
		case CSS_UNIT_PCT:
			size->data.length.value = FDIV(FMUL(
					size->data.length.value,
					ref_len.value), INTTOFIX(100));
			size->data.length.unit = ref_len.unit;
			break;

		case CSS_UNIT_EM: /* Fall-through */
		case CSS_UNIT_EX: /* Fall-through */
		case CSS_UNIT_IC: /* Fall-through */
		case CSS_UNIT_CAP: /* Fall-through */
		case CSS_UNIT_CH:
			/* Parent relative units. */
			size->data.length.value = FMUL(
					size->data.length.value, ref_len.value);

			switch (size->data.length.unit) {
			case CSS_UNIT_EX:
				size->data.length.value = FMUL(
						size->data.length.value,
						FLTTOFIX(0.6));
				break;

			case CSS_UNIT_CH:
				size->data.length.value = FMUL(
						size->data.length.value,
						FLTTOFIX(0.4));
				break;

			case CSS_UNIT_CAP:
				size->data.length.value = FMUL(
						size->data.length.value,
						FLTTOFIX(0.7));
				break;

			default:
				break;
			}
			size->data.length.unit = ref_len.unit;
			break;

		case CSS_UNIT_REX: /* Fall-through */
		case CSS_UNIT_RCH: /* Fall-through */
		case CSS_UNIT_RCAP:
			size->data.length.value = FMUL(size->data.length.value,
					size->data.length.unit == CSS_UNIT_REX ?
					FLTTOFIX(0.6) : size->data.length.unit
					== CSS_UNIT_RCH ? FLTTOFIX(0.4) :
					FLTTOFIX(0.7));
			/* Fall-through */
		case CSS_UNIT_REM:
			/* Root element relative units. */
			ref_len = css_unit__get_font_size(root_style,
					font_size_default);

			size->data.length.unit = ref_len.unit;
			size->data.length.value = FMUL(
					size->data.length.value, ref_len.value);
			break;

		default:
			break;
		}
	default:
		break;
	}

	return CSS_OK;
}

/* Exported function, documented in utils/unit.h. */
css_fixed css_unit_angle2deg(const css_unit unit, const css_fixed angle)
{
	if (unit == CSS_UNIT_GRAD) {
		return FMUL(angle, FLTTOFIX(0.9));
	} else if (unit == CSS_UNIT_RAD) {
		return FDIV(FMUL(angle, F_180), F_PI);
	} else {
		/* Must be degrees as DEG/RAD/GRAD are all angle kinds */
		return angle;
	}
}
