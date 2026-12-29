/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2011 Things Made Out Of Other Things Ltd.
 * Written by James Montgomerie <jamie@th.ingsmadeoutofotherthin.gs>
 */

#include "parse/font_face.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "parse/propstrings.h"
#include "parse/properties/utils.h"
#include "parse/properties/value_text.h"
#include "select/font_face.h"

static bool font_rule_font_family_reserved(css_language *c,
		const css_token *ident)
{
	bool match;

	return (lwc_string_caseless_isequal(ident->idata, c->strings[SERIF],
			&match) == lwc_error_ok && match) ||
		(lwc_string_caseless_isequal(ident->idata,
			c->strings[SANS_SERIF], &match) == lwc_error_ok &&
			match) ||
		(lwc_string_caseless_isequal(ident->idata, c->strings[CURSIVE],
			&match) == lwc_error_ok && match) ||
		(lwc_string_caseless_isequal(ident->idata, c->strings[FANTASY],
			&match) == lwc_error_ok && match) ||
		(lwc_string_caseless_isequal(ident->idata,
			c->strings[MONOSPACE], &match) == lwc_error_ok &&
			match) ||
		(lwc_string_caseless_isequal(ident->idata, c->strings[INHERIT],
			&match) == lwc_error_ok && match) ||
		(lwc_string_caseless_isequal(ident->idata, c->strings[INITIAL],
			&match) == lwc_error_ok && match) ||
		(lwc_string_caseless_isequal(ident->idata, c->strings[DEFAULT],
			&match) == lwc_error_ok && match);
}

static css_error font_face_parse_font_family(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_font_face *font_face)
{
	css_error error;
	lwc_string *string;

	error = css__ident_list_or_string_to_string(c, vector, ctx,
				font_rule_font_family_reserved, &string);
	if (error != CSS_OK)
		return error;

	css__font_face_set_font_family(font_face, string);

	lwc_string_unref(string);

	return CSS_OK;
}

/** Names of the formats, some have "-variations" after them */
static const struct {
	const char *name;
	css_font_face_format format;
} formats[] = {
	{ "woff2", CSS_FONT_FACE_FORMAT_WOFF },
	{ "woff", CSS_FONT_FACE_FORMAT_WOFF },
	{ "truetype", CSS_FONT_FACE_FORMAT_OPENTYPE },
	{ "opentype", CSS_FONT_FACE_FORMAT_OPENTYPE },
	{ "collection", CSS_FONT_FACE_FORMAT_OPENTYPE },
	{ "embedded-opentype", CSS_FONT_FACE_FORMAT_EMBEDDED_OPENTYPE },
	{ "svg", CSS_FONT_FACE_FORMAT_SVG }
};

/** Find a format by its name. */
static css_font_face_format format_by_name(lwc_string *name)
{
	const char *s = lwc_string_data(name);
	size_t length = lwc_string_length(name), n, i;

	for (i = 0; i < sizeof(formats) / sizeof(*formats); i++) {
		n = strlen(formats[i].name);
		if (length >= n && strncasecmp(s, formats[i].name, n) == 0 &&
				(length == n || (length == n + 11 &&
				strncasecmp(s + n, "-variations", 11) == 0)))
			return formats[i].format;
	}
	return CSS_FONT_FACE_FORMAT_UNKNOWN;
}

/** Parse the names of format(), after the name of the function. */
static css_error font_face_src_parse_format(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_font_face_format *format)
{
	const css_token *token;

	(void) c;
	*format = CSS_FONT_FACE_FORMAT_UNSPECIFIED;
	do {
		consumeWhitespace(vector, ctx);

		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || (token->type != CSS_TOKEN_STRING &&
				token->type != CSS_TOKEN_IDENT))
			return CSS_INVALID;
		*format |= format_by_name(token->idata);

		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
	} while (token != NULL && tokenIsChar(token, ','));

	return token != NULL && tokenIsChar(token, ')') ? CSS_OK :
			CSS_INVALID;
}

/**
 * Parse the names of tech(), after the name of the function. A font that needs
 * coloured letters gets a format that nobody loads.
 */
static css_error font_face_src_parse_tech(
		const parserutils_vector *vector, int32_t *ctx,
		css_font_face_format *format)
{
	const css_token *token;

	do {
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || token->type != CSS_TOKEN_IDENT)
			return CSS_INVALID;
		if (strncasecmp(lwc_string_data(token->idata), "color-", 6) ==
				0 || strncasecmp(lwc_string_data(token->idata),
				"incremental", 11) == 0)
			*format = CSS_FONT_FACE_FORMAT_SVG;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
	} while (token != NULL && tokenIsChar(token, ','));

	return token != NULL && tokenIsChar(token, ')') ? CSS_OK :
			CSS_INVALID;
}

static css_error font_face_src_parse_spec_or_name(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **location,
		css_font_face_location_type *location_type,
		css_font_face_format *format)
{
	const css_token *token;
	css_error error;
	bool match;

 	/* spec-or-name    ::= font-face-spec | font-face-name
 	 * font-face-spec  ::= URI [ 'format(' STRING [ ',' STRING ]* ')' ]?
 	 * font-face-name  ::= 'local(' ident-list-or-string ')'
 	 * ident-list-or-string ::= IDENT IDENT* | STRING
 	 */

	consumeWhitespace(vector, ctx);

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL)
		return CSS_INVALID;

	if (token->type == CSS_TOKEN_URI) {
		error = c->sheet->resolve(c->sheet->resolve_pw,
				c->sheet->url, token->idata,
				location);
		if (error != CSS_OK)
			return error;

		*location_type = CSS_FONT_FACE_LOCATION_TYPE_URI;

		consumeWhitespace(vector, ctx);

		token = parserutils_vector_peek(vector, *ctx);
		if (token != NULL && token->type == CSS_TOKEN_FUNCTION &&
				lwc_string_caseless_isequal(token->idata,
				c->strings[FORMAT], &match) == lwc_error_ok &&
				match) {
			parserutils_vector_iterate(vector, ctx);

			error = font_face_src_parse_format(c, vector, ctx,
					format);
			if (error != CSS_OK) {
				lwc_string_unref(*location);
				return error;
			}
			consumeWhitespace(vector, ctx);
			token = parserutils_vector_peek(vector, *ctx);
		}
		if (token != NULL && token->type == CSS_TOKEN_FUNCTION &&
				strcasecmp(lwc_string_data(token->idata),
				"tech") == 0) {
			parserutils_vector_iterate(vector, ctx);
			error = font_face_src_parse_tech(vector, ctx, format);
			if (error != CSS_OK) {
				lwc_string_unref(*location);
				return error;
			}
		}
	} else if (token->type == CSS_TOKEN_FUNCTION &&
			lwc_string_caseless_isequal(token->idata,
					c->strings[LOCAL],
					&match) == lwc_error_ok && match) {
		consumeWhitespace(vector, ctx);

		error = css__ident_list_or_string_to_string(
				c, vector, ctx, NULL, location);
		if (error != CSS_OK)
			return error;

		consumeWhitespace(vector, ctx);

		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || tokenIsChar(token, ')') == false) {
			lwc_string_unref(*location);
			return CSS_INVALID;
		}

		*location_type = CSS_FONT_FACE_LOCATION_TYPE_LOCAL;
	} else {
		return CSS_INVALID;
	}

	return CSS_OK;
}

/** Put the smaller one of two numbers first. */
static void sort_range(css_fixed range[2])
{
	css_fixed first = range[0];

	if (first > range[1]) {
		range[0] = range[1];
		range[1] = first;
	}
}

/** Read the angles after oblique, one or the first and last of a range. */
static css_error take_angles(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_fixed angles[2])
{
	int32_t before;
	css_error error = css__parse_slant(c, vector, ctx, &angles[0]);

	if (error != CSS_OK)
		return error;
	before = *ctx;
	error = css__parse_slant(c, vector, ctx, &angles[1]);
	if (error == CSS_OK && *ctx == before)
		angles[1] = angles[0];
	sort_range(angles);
	return error;
}

/** Go on after the next comma, past a source that is wrong. */
static const css_token *skip_source(const parserutils_vector *vector,
		int32_t *ctx)
{
	const css_token *token;
	int depth = 0;

	while ((token = parserutils_vector_iterate(vector, ctx)) != NULL) {
		if (token->type == CSS_TOKEN_FUNCTION || tokenIsChar(token,
				'('))
			depth++;
		else if (tokenIsChar(token, ')'))
			depth--;
		else if (depth <= 0 && tokenIsChar(token, ','))
			break;
	}
	return token;
}

static css_error font_face_parse_src(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
	     	css_font_face *font_face)
{
	int32_t orig_ctx = *ctx;
	css_error error = CSS_OK;
	const css_token *token;
	css_font_face_src *srcs = NULL, *new_srcs = NULL;
	uint32_t n_srcs = 0;

	/* src             ::= spec-or-name [ ',' spec-or-name ]*
 	 * spec-or-name    ::= font-face-spec | font-face-name
 	 * font-face-spec  ::= URI [ 'format(' STRING [ ',' STRING ]* ')' ]?
 	 * font-face-name  ::= 'local(' ident-list-or-string ')'
 	 * ident-list-or-string ::= IDENT IDENT* | STRING
 	 */

	/* Create one css_font_face_src for each consecutive location and
	 * [potentially] type pair in the comma-separated list
	 */
	do {
		lwc_string *location;
		css_font_face_location_type location_type =
				CSS_FONT_FACE_LOCATION_TYPE_UNSPECIFIED;
		css_font_face_format format =
				CSS_FONT_FACE_FORMAT_UNSPECIFIED;

		error = font_face_src_parse_spec_or_name(c, vector, ctx,
				&location, &location_type, &format);
		if (error == CSS_OK) {
			consumeWhitespace(vector, ctx);
			token = parserutils_vector_peek(vector, *ctx);
			if (token != NULL && tokenIsChar(token, ',') ==
					false) {
				lwc_string_unref(location);
				error = CSS_INVALID;
			}
		}
		if (error == CSS_INVALID) {
			token = skip_source(vector, ctx);
			continue;
		}
		if (error != CSS_OK)
			goto cleanup;

		/* This will be inefficient if there are a lot of locations -
		 * probably not a problem in practice.
		 */
		new_srcs = realloc(srcs,
				(n_srcs + 1) * sizeof(css_font_face_src));
		if (new_srcs == NULL) {
			error = CSS_NOMEM;
			goto cleanup;
		}
		srcs = new_srcs;

		srcs[n_srcs].location = location;
		srcs[n_srcs].bits[0] = format << 2 | location_type;

		++n_srcs;

		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
	} while (token != NULL && tokenIsChar(token, ','));

	error = n_srcs == 0 ? CSS_INVALID :
			css__font_face_set_srcs(font_face, srcs, n_srcs);

cleanup:
	if (error != CSS_OK) {
		*ctx = orig_ctx;
		if (srcs != NULL)
			free(srcs);
	}

	return error;
}

static css_error font_face_parse_font_style(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_font_face *font_face)
{
	int32_t orig_ctx = *ctx;
	css_error error = CSS_OK;
	const css_token *token;
	enum css_font_style_e style = 0;
	bool match;

	/* IDENT(normal, italic, oblique) */

	token = parserutils_vector_iterate(vector, ctx);
	if ((token == NULL) || ((token->type != CSS_TOKEN_IDENT))) {
		*ctx = orig_ctx;
		return CSS_INVALID;
	}

	if ((lwc_string_caseless_isequal(token->idata,
			c->strings[NORMAL], &match) == lwc_error_ok && match)) {
		style = CSS_FONT_STYLE_NORMAL;
	} else if ((lwc_string_caseless_isequal(token->idata,
			c->strings[ITALIC], &match) == lwc_error_ok && match)) {
		style = CSS_FONT_STYLE_ITALIC;
	} else if ((lwc_string_caseless_isequal(token->idata,
			c->strings[OBLIQUE], &match) == lwc_error_ok &&
			match)) {
		style = CSS_FONT_STYLE_OBLIQUE;
	} else {
		error = CSS_INVALID;
	}

	if (error == CSS_OK && style == CSS_FONT_STYLE_OBLIQUE)
		error = take_angles(c, vector, ctx,
				font_face->details.angles);
	if (error == CSS_OK) {
		font_face->style = style;
		font_face->details.slant_set = true;
	} else {
		*ctx = orig_ctx;
	}

	return error;
}

/** Read one weight of a font, 0 if there is none. */
static css_fixed take_weight(css_language *c, const parserutils_vector *vector,
		int32_t *ctx)
{
	const css_token *token;
	size_t consumed = 0;
	css_fixed number, weight = 0;
	uint32_t unit;
	bool match = false;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL)
		return 0;
	if (css__is_calc(c, token)) {
		if (css__parse_calc_now(c, vector, ctx, &number, &unit) !=
				CSS_OK || unit != UNIT_CALC_NUMBER)
			return 0;
		return number < INTTOFIX(1) ? INTTOFIX(1) : number >
				INTTOFIX(1000) ? INTTOFIX(1000) : number;
	}
	if (token->type == CSS_TOKEN_NUMBER) {
		number = css__number_from_lwc_string(token->idata, false,
				&consumed);
		if (consumed == lwc_string_length(token->idata) &&
				number >= INTTOFIX(1) &&
				number <= INTTOFIX(1000))
			weight = number;
	} else if (token->type == CSS_TOKEN_IDENT) {
		if (lwc_string_caseless_isequal(token->idata,
				c->strings[NORMAL], &match) == lwc_error_ok &&
				match)
			weight = INTTOFIX(400);
		else if (lwc_string_caseless_isequal(token->idata,
				c->strings[BOLD], &match) == lwc_error_ok &&
				match)
			weight = INTTOFIX(700);
	}
	if (weight != 0)
		parserutils_vector_iterate(vector, ctx);
	return weight;
}

/** Parse font-weight, one weight or the first and last of a range. */
static css_error font_face_parse_font_weight(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_font_face *font_face)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	css_fixed range[2];
	bool match;

	if (token != NULL && token->type == CSS_TOKEN_IDENT &&
			lwc_string_caseless_isequal(token->idata,
			c->strings[AUTO], &match) == lwc_error_ok && match) {
		parserutils_vector_iterate(vector, ctx);
		return CSS_OK;
	}
	range[0] = take_weight(c, vector, ctx);
	if (range[0] == 0)
		return CSS_INVALID;
	range[1] = take_weight(c, vector, ctx);
	if (range[1] == 0)
		range[1] = range[0];
	sort_range(range);
	memcpy(font_face->details.weights, range, sizeof(range));
	font_face->details.weights_set = true;
	return CSS_OK;
}

/** Read a percentage that is not negative, or -1 if there is none. */
static css_fixed take_percent(css_language *c, const parserutils_vector *vector,
		int32_t *ctx)
{
	const css_token *token;
	css_fixed value;
	uint32_t unit;
	css_error error;
	bool calc;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	calc = css__is_calc(c, token);
	if (token == NULL || (calc == false && token->type !=
			CSS_TOKEN_PERCENTAGE))
		return -1;
	if (calc) {
		lwc_string *text;
		int32_t start = *ctx;

		if (css__parse_value_text(CSS_PROP_FONT_STRETCH, vector, ctx,
				&text) != CSS_OK) {
			*ctx = start;
			return -1;
		}
		value = FLTTOFIX(strtod(lwc_string_data(text) + 5, NULL));
		lwc_string_unref(text);
		return value < 0 ? 0 : value;
	}
	error = css__parse_unit_specifier(c, vector, ctx, UNIT_PCT, &value,
			&unit);
	return error != CSS_OK || unit != UNIT_PCT || value < 0 ? -1 : value;
}

/** Read a width of the letters in percent, or -1 if there is none. */
static css_fixed take_width(css_language *c, const parserutils_vector *vector,
		int32_t *ctx)
{
	static const struct {
		const char *name;
		css_fixed width;
	} widths[] = {
		{ "ultra-condensed", FLTTOFIX(50) },
		{ "extra-condensed", FLTTOFIX(62.5) },
		{ "condensed", FLTTOFIX(75) },
		{ "semi-condensed", FLTTOFIX(87.5) },
		{ "normal", FLTTOFIX(100) },
		{ "semi-expanded", FLTTOFIX(112.5) },
		{ "expanded", FLTTOFIX(125) },
		{ "extra-expanded", FLTTOFIX(150) },
		{ "ultra-expanded", FLTTOFIX(200) }
	};
	const css_token *token;
	size_t i;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL || token->type != CSS_TOKEN_IDENT)
		return take_percent(c, vector, ctx);
	for (i = 0; i < sizeof(widths) / sizeof(*widths); i++) {
		if (strcasecmp(lwc_string_data(token->idata),
				widths[i].name) == 0) {
			parserutils_vector_iterate(vector, ctx);
			return widths[i].width;
		}
	}
	return -1;
}

/** Parse font-width, one width or the first and last of a range. */
static css_error font_face_parse_width(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_font_face *font_face)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	css_fixed range[2];
	bool match;

	if (token != NULL && token->type == CSS_TOKEN_IDENT &&
			lwc_string_caseless_isequal(token->idata,
			c->strings[AUTO], &match) == lwc_error_ok && match) {
		parserutils_vector_iterate(vector, ctx);
		return CSS_OK;
	}
	range[0] = take_width(c, vector, ctx);
	if (range[0] < 0)
		return CSS_INVALID;
	range[1] = take_width(c, vector, ctx);
	if (range[1] < 0)
		range[1] = range[0];
	sort_range(range);
	memcpy(font_face->details.widths, range, sizeof(range));
	font_face->details.widths_set = true;
	return CSS_OK;
}

/** Parse a measure of a font in percent, or normal. */
static css_error font_face_parse_measure(css_language *c,
		const parserutils_vector *vector, int32_t *ctx, bool normal,
		css_fixed *measure)
{
	const css_token *token;
	css_fixed value;
	bool match;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if (normal && token != NULL && token->type == CSS_TOKEN_IDENT &&
			lwc_string_caseless_isequal(token->idata,
			c->strings[NORMAL], &match) == lwc_error_ok && match) {
		parserutils_vector_iterate(vector, ctx);
		*measure = -1;
		return CSS_OK;
	}
	value = take_percent(c, vector, ctx);
	if (value < 0)
		return CSS_INVALID;
	*measure = value;
	return CSS_OK;
}

/** Parse a descriptor that is kept as text. */
static css_error font_face_parse_text(enum css_properties_e prop,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **text)
{
	lwc_string *value;
	css_error error = css__parse_value_text(prop, vector, ctx, &value);

	if (error != CSS_OK)
		return error;
	if (*text != NULL)
		lwc_string_unref(*text);
	*text = value;
	return CSS_OK;
}

/** Parse the descriptors that only change how a font is used. */
static css_error font_face_parse_other(css_language *c, const char *name,
		const parserutils_vector *vector, int32_t *ctx,
		css_font_face *font_face)
{
	css_font_face_details *d = &font_face->details;

	if (strcasecmp(name, "font-stretch") == 0 ||
			strcasecmp(name, "font-width") == 0)
		return font_face_parse_width(c, vector, ctx, font_face);
	if (strcasecmp(name, "size-adjust") == 0)
		return font_face_parse_measure(c, vector, ctx, false,
				&d->size_adjust);
	if (strcasecmp(name, "ascent-override") == 0)
		return font_face_parse_measure(c, vector, ctx, true,
				&d->ascent);
	if (strcasecmp(name, "descent-override") == 0)
		return font_face_parse_measure(c, vector, ctx, true,
				&d->descent);
	if (strcasecmp(name, "line-gap-override") == 0)
		return font_face_parse_measure(c, vector, ctx, true,
				&d->line_gap);
	if (strcasecmp(name, "font-feature-settings") == 0)
		return font_face_parse_text(CSS_PROP_FONT_FEATURE_SETTINGS,
				vector, ctx, &d->features);
	if (strcasecmp(name, "font-variation-settings") == 0)
		return font_face_parse_text(CSS_PROP_FONT_VARIATION_SETTINGS,
				vector, ctx, &d->axes);
	if (strcasecmp(name, "font-language-override") == 0)
		return font_face_parse_text(CSS_PROP_FONT_LANGUAGE_OVERRIDE,
				vector, ctx, &d->language);
	return CSS_INVALID;
}

/** Read a range such as U+0-7F or U+4??, of which the text has no U+. */
static bool read_range(lwc_string *text, uint32_t range[2])
{
	const char *s = lwc_string_data(text);
	const char *end = lwc_string_data(text) + lwc_string_length(text);
	uint32_t digit;
	bool open = false;

	range[0] = range[1] = 0;
	for (; s < end && *s != '-'; s++) {
		if (*s == '?') {
			range[0] <<= 4;
			range[1] = range[1] << 4 | 15;
			open = true;
			continue;
		}
		digit = *s <= '9' ? *s - '0' : (*s | 32) - 'a' + 10;
		range[0] = range[0] << 4 | digit;
		range[1] = range[1] << 4 | digit;
	}
	if (s < end && open)
		return false;
	if (s < end) {
		range[1] = 0;
		for (s++; s < end; s++)
			range[1] = range[1] << 4 | (*s <= '9' ? *s - '0' :
					(*s | 32) - 'a' + 10);
	}
	return range[0] <= range[1] && range[1] <= 0x10ffff;
}

/** Parse unicode-range. */
static css_error font_face_parse_ranges(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_font_face *font_face)
{
	const css_token *token;
	uint32_t *ranges = NULL, *more, count = 0;

	(void) c;
	do {
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
		more = realloc(ranges, (count + 1) * 2 * sizeof(*ranges));
		if (more != NULL)
			ranges = more;
		if (token == NULL || token->type != CSS_TOKEN_UNICODE_RANGE ||
				more == NULL || read_range(token->idata,
				ranges + 2 * count) == false) {
			free(ranges);
			return more == NULL ? CSS_NOMEM : CSS_INVALID;
		}
		count++;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
	} while (token != NULL && tokenIsChar(token, ','));

	free(font_face->ranges);
	font_face->ranges = ranges;
	font_face->n_ranges = count;
	return CSS_OK;
}

/**
 * Parse a descriptor in an @font-face rule
 *
 * \param c           Parsing context
 * \param descriptor  Token for this descriptor
 * \param vector      Vector of tokens to process
 * \param ctx	      Pointer to vector iteration context
 * \param rule	      Rule to process descriptor into
 * \return CSS_OK on success,
 *         CSS_BADPARM on bad parameters,
 *         CSS_INVALID on invalid syntax,
 *         CSS_NOMEM on memory exhaustion
 */
css_error css__parse_font_descriptor(css_language *c,
		const css_token *descriptor, const parserutils_vector *vector,
		int32_t *ctx, css_rule_font_face *rule)
{
	css_font_face *font_face = rule->font_face;
	css_error error;
	bool match;

	if (font_face == NULL) {
		error = css__font_face_create(&font_face);
		if (error != CSS_OK) {
			return error;
		}

		rule->font_face = font_face;
	}

	if (lwc_string_caseless_isequal(descriptor->idata,
			c->strings[FONT_FAMILY], &match) == lwc_error_ok &&
			match) {
		return font_face_parse_font_family(c, vector, ctx, font_face);
	} else if (lwc_string_caseless_isequal(descriptor->idata,
			c->strings[SRC], &match) == lwc_error_ok && match) {
		return font_face_parse_src(c, vector, ctx, font_face);
	} else if (lwc_string_caseless_isequal(descriptor->idata,
			c->strings[FONT_STYLE], &match) == lwc_error_ok &&
			match) {
		return font_face_parse_font_style(c, vector, ctx, font_face);
	} else if (lwc_string_caseless_isequal(descriptor->idata,
			c->strings[FONT_WEIGHT], &match) == lwc_error_ok &&
			match) {
		return font_face_parse_font_weight(c, vector, ctx, font_face);
	} else if (strcasecmp(lwc_string_data(descriptor->idata),
			"unicode-range") == 0) {
		return font_face_parse_ranges(c, vector, ctx, font_face);
	}

	return font_face_parse_other(c, lwc_string_data(descriptor->idata),
			vector, ctx, font_face);
}

