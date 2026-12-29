/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 *
 * Copyright 2018 Michael Drake <tlsa@netsurf-browser.org>
 */

#ifndef css_select_mq_h_
#define css_select_mq_h_

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "select/helpers.h"
#include "select/strings.h"
#include "select/unit.h"

/** Result of a media test: a feature that is not known is neither. */
typedef enum {
	MQ_NO,
	MQ_YES,
	MQ_UNKNOWN
} mq_result;

/** Tell if a feature has a name. */
static inline bool mq_is(const css_mq_feature *feat, const char *name)
{
	size_t len = strlen(name);

	return lwc_string_length(feat->name) == len &&
			memcmp(lwc_string_data(feat->name), name, len) == 0;
}

/** Compare a value that stands before a feature with what there is. */
static inline bool mq_compare(css_mq_feature_op op, int64_t value, int64_t have)
{
	switch (op) {
	case CSS_MQ_FEATURE_OP_LT:  return value < have;
	case CSS_MQ_FEATURE_OP_LTE: return value <= have;
	case CSS_MQ_FEATURE_OP_EQ:  return value == have;
	case CSS_MQ_FEATURE_OP_GTE: return value >= have;
	case CSS_MQ_FEATURE_OP_GT:  return value > have;
	default: return true;
	}
}

/** Turn an operator around, for the second value of a range. */
static inline css_mq_feature_op mq_turned(css_mq_feature_op op)
{
	switch (op) {
	case CSS_MQ_FEATURE_OP_LT:  return CSS_MQ_FEATURE_OP_GT;
	case CSS_MQ_FEATURE_OP_LTE: return CSS_MQ_FEATURE_OP_GTE;
	case CSS_MQ_FEATURE_OP_GTE: return CSS_MQ_FEATURE_OP_LTE;
	case CSS_MQ_FEATURE_OP_GT:  return CSS_MQ_FEATURE_OP_LT;
	default: return op;
	}
}

/** Get a size in pixels. Returns false if the value is no size. */
static inline bool mq_get_length(const css_mq_value *value,
		const css_unit_ctx *unit_ctx, int64_t *out)
{
	uint32_t unit = value->data.dim.unit;

	if (value->type == CSS_MQ_VALUE_TYPE_NUM) {
		*out = 0;
		return value->data.num_or_ratio == 0;
	}
	if (value->type != CSS_MQ_VALUE_TYPE_DIM)
		return false;
	if (unit == UNIT_PX)
		*out = value->data.dim.len;
	else if (unit == UNIT_CALC_LENGTH)
		*out = css_unit_len2css_px(NULL, unit_ctx, value->data.dim.len,
				css__to_css_unit(unit));
	else if ((unit & UNIT_LENGTH) != 0)
		*out = css_unit_len2px_mq(unit_ctx, value->data.dim.len,
				css__to_css_unit(unit));
	else
		return false;
	return true;
}

/** Test a size. */
static inline mq_result mq_match_length(const css_mq_feature *feat,
		css_fixed have, const css_unit_ctx *unit_ctx)
{
	int64_t value, value2 = 0;

	if (feat->op == CSS_MQ_FEATURE_OP_BOOL)
		return have != 0 ? MQ_YES : MQ_NO;
	if (mq_get_length(&feat->value, unit_ctx, &value) == false ||
			(feat->op2 != CSS_MQ_FEATURE_OP_UNUSED &&
			mq_get_length(&feat->value2, unit_ctx, &value2) ==
			false))
		return MQ_UNKNOWN;
	return mq_compare(feat->op, value, have) &&
			mq_compare(mq_turned(feat->op2), value2, have) ?
			MQ_YES : MQ_NO;
}

/** Get a resolution in dots for each pixel, or a plain number. */
static inline bool mq_get_number(const css_mq_value *value, bool resolution,
		int64_t *out)
{
	css_fixed v = value->data.dim.len;

	if (resolution == false) {
		*out = value->data.num_or_ratio;
		return value->type == CSS_MQ_VALUE_TYPE_NUM;
	}
	if (value->type != CSS_MQ_VALUE_TYPE_DIM)
		return false;
	if (value->data.dim.unit == UNIT_DPI)
		v = FDIV(v, INTTOFIX(96));
	else if (value->data.dim.unit == UNIT_DPCM)
		v = FDIV(FMUL(v, FLTTOFIX(2.54)), INTTOFIX(96));
	else if (value->data.dim.unit != UNIT_DPPX)
		return false;
	*out = v;
	return true;
}

/** Test a number, or a number of dots for each pixel. */
static inline mq_result mq_match_number(const css_mq_feature *feat,
		css_fixed have, bool resolution)
{
	int64_t value, value2 = 0;

	if (feat->op == CSS_MQ_FEATURE_OP_BOOL)
		return have != 0 ? MQ_YES : MQ_NO;
	if (mq_get_number(&feat->value, resolution, &value) == false ||
			(feat->op2 != CSS_MQ_FEATURE_OP_UNUSED &&
			mq_get_number(&feat->value2, resolution, &value2) ==
			false))
		return MQ_UNKNOWN;
	return mq_compare(feat->op, value, have) &&
			mq_compare(mq_turned(feat->op2), value2, have) ?
			MQ_YES : MQ_NO;
}

/** Test one side of a ratio, without a division. */
static inline mq_result mq_match_ratio_side(css_mq_feature_op op,
		const css_mq_value *value, css_fixed width, css_fixed height)
{
	int64_t up = value->data.dim.len, down = value->data.dim.unit;

	if (value->type == CSS_MQ_VALUE_TYPE_NUM) {
		up = value->data.num_or_ratio;
		down = INTTOFIX(1);
	} else if (value->type != CSS_MQ_VALUE_TYPE_RATIO) {
		return MQ_UNKNOWN;
	}
	if (up < 0)
		up = 0;
	if (up == 0 && down == 0)
		up = 1;
	return mq_compare(op, up * FIXTOINT(height), down * FIXTOINT(width)) ?
			MQ_YES : MQ_NO;
}

/** Test the ratio of width and height. */
static inline mq_result mq_match_ratio(const css_mq_feature *feat,
		css_fixed width, css_fixed height)
{
	mq_result result, other;

	if (feat->op == CSS_MQ_FEATURE_OP_BOOL)
		return width != 0 && height != 0 ? MQ_YES : MQ_NO;
	result = mq_match_ratio_side(feat->op, &feat->value, width, height);
	if (feat->op2 == CSS_MQ_FEATURE_OP_UNUSED || result == MQ_UNKNOWN)
		return result;
	other = mq_match_ratio_side(mq_turned(feat->op2), &feat->value2, width,
			height);
	return other == MQ_YES ? result : other;
}

/**
 * Test a word.
 *
 * \param feat  The feature
 * \param all   The words it can have, each with a blank after it
 * \param have  The word that it has. "none" and "no-preference" are false.
 */
static inline mq_result mq_match_word(const css_mq_feature *feat,
		const char *all, const char *have)
{
	const lwc_string *v = feat->value.data.ident;
	size_t len, part;

	if (feat->op == CSS_MQ_FEATURE_OP_BOOL)
		return strcmp(have, "none") != 0 &&
				strcmp(have, "no-preference") != 0 ?
				MQ_YES : MQ_NO;
	if (feat->op != CSS_MQ_FEATURE_OP_EQ ||
			feat->value.type != CSS_MQ_VALUE_TYPE_IDENT)
		return MQ_UNKNOWN;
	len = lwc_string_length(v);
	if (len == strlen(have) && strncasecmp(lwc_string_data(v), have,
			len) == 0)
		return MQ_YES;
	for (; *all != '\0'; all += part + 1) {
		part = strcspn(all, " ");
		if (part == len && strncasecmp(lwc_string_data(v), all,
				len) == 0)
			return MQ_NO;
	}
	return MQ_UNKNOWN;
}

/** Test the preferred colours, which the program can choose. */
static inline mq_result mq_match_scheme(const css_mq_feature *feat,
		lwc_string *have)
{
	char word[16] = "light";

	if (have != NULL && lwc_string_length(have) < sizeof(word))
		snprintf(word, sizeof(word), "%.*s",
				(int)lwc_string_length(have),
				lwc_string_data(have));
	return mq_match_word(feat, "light dark ", word);
}

/**
 * Match media query features.
 *
 * \param[in] feat      Condition to match.
 * \param[in] unit_ctx  Current unit conversion context.
 * \param[in] media     Current media spec, to check against feat.
 * \return if the condition matches
 */
static inline mq_result mq_match_feature(
		const css_mq_feature *feat,
		const css_unit_ctx *unit_ctx,
		const css_media *media,
		const css_select_strings *str)
{
	static const struct {
		const char *name;
		const char *all;
		const char *have;
	} words[] = {
		{ "hover", "none hover ", "hover" },
		{ "any-hover", "none hover ", "hover" },
		{ "pointer", "none coarse fine ", "fine" },
		{ "any-pointer", "none coarse fine ", "fine" },
		{ "prefers-reduced-motion", "no-preference reduce ",
			"reduce" },
		{ "prefers-contrast", "no-preference more less custom ",
			"no-preference" },
		{ "prefers-reduced-data", "no-preference reduce ",
			"no-preference" },
		{ "prefers-reduced-transparency", "no-preference reduce ",
			"no-preference" },
		{ "forced-colors", "none active ", "none" },
		{ "inverted-colors", "none inverted ", "none" },
		{ "scripting", "none initial-only enabled ", "enabled" },
		{ "update", "none slow fast ", "fast" },
		{ "overflow-block", "none scroll paged ", "scroll" },
		{ "overflow-inline", "none scroll ", "scroll" },
		{ "scan", "interlace progressive ", "none" },
		{ "display-mode", "fullscreen standalone minimal-ui browser "
			"picture-in-picture window-controls-overlay "
			"unframed tabbed borderless ",
			"browser" },
		{ "dynamic-range", "standard high ", "standard" },
		{ "video-dynamic-range", "standard high ", "standard" },
	};
	size_t i;

	UNUSED(str);
	if (mq_is(feat, "width") || mq_is(feat, "device-width"))
		return mq_match_length(feat, media->width, unit_ctx);
	if (mq_is(feat, "height") || mq_is(feat, "device-height"))
		return mq_match_length(feat, media->height, unit_ctx);
	if (mq_is(feat, "prefers-color-scheme"))
		return mq_match_scheme(feat, media->prefers_color_scheme);
	if (mq_is(feat, "color"))
		return mq_match_number(feat, INTTOFIX(8), false);
	if (mq_is(feat, "color-index") || mq_is(feat, "monochrome") ||
			mq_is(feat, "grid"))
		return mq_match_number(feat, 0, false);
	if (mq_is(feat, "aspect-ratio") || mq_is(feat, "device-aspect-ratio"))
		return mq_match_ratio(feat, media->width, media->height);
	if (mq_is(feat, "resolution"))
		return mq_match_number(feat, INTTOFIX(1), true);
	if (mq_is(feat, "-webkit-device-pixel-ratio"))
		return mq_match_number(feat, INTTOFIX(1), false);
	if (mq_is(feat, "orientation"))
		return mq_match_word(feat, "portrait landscape ",
				media->width > media->height ?
				"landscape" : "portrait");
	if (mq_is(feat, "color-gamut"))
		return mq_match_word(feat, "srgb p3 rec2020 ", "srgb");
	for (i = 0; i < sizeof(words) / sizeof(words[0]); i++)
		if (mq_is(feat, words[i].name))
			return mq_match_word(feat, words[i].all,
					words[i].have);

	return MQ_UNKNOWN;
}

/**
 * Match media query conditions.
 *
 * \param[in] cond      Condition to match.
 * \param[in] unit_ctx  Current unit conversion context.
 * \param[in] media     Current media spec, to check against cond.
 * \return if the condition matches
 */
static inline mq_result mq_match_condition(
		const css_mq_cond *cond,
		const css_unit_ctx *unit_ctx,
		const css_media *media,
		const css_select_strings *str)
{
	mq_result matched = cond->op ? MQ_NO : MQ_YES, part;

	for (uint32_t i = 0; i < cond->nparts; i++) {
		if (cond->parts[i] == NULL) {
			part = MQ_UNKNOWN;
		} else if (cond->parts[i]->type == CSS_MQ_FEATURE) {
			part = mq_match_feature(cond->parts[i]->data.feat,
					unit_ctx, media, str);
		} else if (cond->parts[i]->type == CSS_MQ_COND) {
			part = mq_match_condition(cond->parts[i]->data.cond,
					unit_ctx, media, str);
		} else {
			part = MQ_UNKNOWN;
		}
		if (part == (cond->op ? MQ_YES : MQ_NO)) {
			matched = part;
			break;
		}
		if (part == MQ_UNKNOWN)
			matched = MQ_UNKNOWN;
	}

	if (matched == MQ_UNKNOWN || cond->negate == false)
		return matched;
	return matched == MQ_YES ? MQ_NO : MQ_YES;
}

/**
 * Test whether media query list matches current media.
 *
 * If anything in the list matches, the list matches.  If none match
 * it doesn't match.
 *
 * \param[in] m         Media query list.
 * \param[in] unit_ctx  Current unit conversion context.
 * \param[in] media     Current media spec, to check against m.
 * \return true if media query list matches media
 */
static inline bool mq__list_match(
		const css_mq_query *m,
		const css_unit_ctx *unit_ctx,
		const css_media *media,
		const css_select_strings *str)
{
	mq_result result;

	for (; m != NULL; m = m->next) {
		result = (m->type & media->type) != 0 ? MQ_YES : MQ_NO;
		if (result == MQ_YES && m->cond != NULL)
			result = mq_match_condition(m->cond, unit_ctx, media,
					str);
		if (result == (m->negate_type ? MQ_NO : MQ_YES))
			return true;
	}

	return false;
}

/**
 * Test whether the rule applies for current media.
 *
 * \param rule      Rule to test
 * \param unit_ctx  Current unit conversion context.
 * \param media     Current media spec
 * \return true iff chain's rule applies for media
 */
static inline bool mq_rule_good_for_media(
		const css_rule *rule,
		const css_unit_ctx *unit_ctx,
		const css_media *media,
		const css_select_strings *str)
{
	bool applies = true;
	const css_rule *ancestor = rule;

	while (ancestor != NULL) {
		const css_rule_media *m = (const css_rule_media *) ancestor;

		if (ancestor->type == CSS_RULE_MEDIA && m->media != NULL) {
			applies = mq__list_match(m->media,
					unit_ctx, media, str);
			if (applies == false) {
				break;
			}
		}

		if (ancestor->ptype != CSS_RULE_PARENT_STYLESHEET) {
			ancestor = ancestor->parent;
		} else {
			ancestor = NULL;
		}
	}

	return applies;
}

#endif
