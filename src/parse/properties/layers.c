/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 *
 * Properties for the drawing of boxes that are kept as text: backgrounds with
 * layers, rounded corners and shadows. The parser checks the value and writes
 * it in one form, so that the client can read it with little work:
 *
 * - lengths have a unit, percentages a %, zero is 0px
 * - colours are currentcolor or #aarrggbb
 * - all parts are there, in the order of the comments below
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "parse/math.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"

/** Text that grows */
struct text {
	char *s;
	size_t length;
	size_t space;
	bool failed;
};

/** Parts of a background layer */
enum part {
	PART_IMAGE,	/**< none, url("...") or a gradient */
	PART_POSITION,	/**< two lengths, each after right or bottom if so */
	PART_SIZE,	/**< cover, contain or two of auto and lengths */
	PART_REPEAT,	/**< two words */
	PART_ATTACHMENT,	/**< scroll, fixed or local */
	PART_ORIGIN,	/**< a box */
	PART_CLIP,	/**< a box, text or border-area */
	PART_COUNT
};

/** Parser for one item of a list */
typedef css_error (*item_parser)(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		struct text *t);

/** Add characters to a text. */
static void add_bytes(struct text *t, const char *s, size_t length)
{
	char *larger;
	size_t space = (t->length + length + 1) * 2;
	bool own = s == t->s;

	if (t->failed)
		return;
	if (t->length + length + 1 > t->space) {
		larger = realloc(t->s, space);
		if (larger == NULL) {
			t->failed = true;
			return;
		}
		t->s = larger;
		t->space = space;
	}
	if (own)
		s = t->s;
	memcpy(t->s + t->length, s, length);
	t->length += length;
	t->s[t->length] = 0;
}

/** Add a string to a text. */
static void add(struct text *t, const char *s)
{
	add_bytes(t, s, strlen(s));
}

/** Get the token at a place, after white space. */
static const css_token *peek(const parserutils_vector *vector, int32_t *ctx)
{
	consumeWhitespace(vector, ctx);
	return parserutils_vector_peek(vector, *ctx);
}

/** Take a character when it is next. */
static bool take_char(const parserutils_vector *vector, int32_t *ctx, char ch)
{
	const css_token *token = peek(vector, ctx);

	if (token == NULL || tokenIsChar(token, ch) == false)
		return false;
	parserutils_vector_iterate(vector, ctx);
	return true;
}

/** Whether a string has the letters of a word in any case. */
static bool is_word(lwc_string *s, const char *word)
{
	const char *d = lwc_string_data(s);
	size_t i, length = strlen(word);

	if (lwc_string_length(s) != length)
		return false;
	for (i = 0; i < length; i++)
		if ((d[i] >= 'A' && d[i] <= 'Z' ? d[i] + 32 : d[i]) != word[i])
			return false;
	return true;
}

/**
 * Take one word of a list that ends with NULL when it is next.
 *
 * \return the word, NULL if there is another thing
 */
static const char *take_word(const parserutils_vector *vector, int32_t *ctx,
		const char *const *words)
{
	const css_token *token = peek(vector, ctx);

	if (token == NULL || token->type != CSS_TOKEN_IDENT)
		return NULL;
	for (; *words != NULL; words++) {
		if (is_word(token->idata, *words)) {
			parserutils_vector_iterate(vector, ctx);
			return *words;
		}
	}
	return NULL;
}

/** Add a number with at most three digits after the point. */
static void add_number(struct text *t, css_fixed v)
{
	char s[32];
	int n = snprintf(s, sizeof(s), "%.3f", FIXTOFLT(v));

	while (s[n - 1] == '0')
		n--;
	if (s[n - 1] == '.')
		n--;
	if (n == 2 && s[0] == '-' && s[1] == '0')
		add(t, "0");
	else
		add_bytes(t, s, n);
}

/** Get the name of a unit of length, or NULL. */
static const char *unit_name(uint32_t unit)
{
	switch (unit) {
	case UNIT_PX: return "px";
	case UNIT_EX: return "ex";
	case UNIT_EM: return "em";
	case UNIT_IN: return "in";
	case UNIT_CM: return "cm";
	case UNIT_MM: return "mm";
	case UNIT_PT: return "pt";
	case UNIT_PC: return "pc";
	case UNIT_CH: return "ch";
	case UNIT_REM: return "rem";
	case UNIT_LH: return "lh";
	case UNIT_RLH: return "rlh";
	case UNIT_CAP: return "cap";
	case UNIT_IC: return "ic";
	case UNIT_REX: return "rex";
	case UNIT_RCH: return "rch";
	case UNIT_RCAP: return "rcap";
	case UNIT_VH: return "vh";
	case UNIT_VW: return "vw";
	case UNIT_VI: return "vi";
	case UNIT_VB: return "vb";
	case UNIT_VMIN: return "vmin";
	case UNIT_VMAX: return "vmax";
	case UNIT_Q: return "q";
	case UNIT_PCT: return "%";
	default: return NULL;
	}
}

/**
 * Take an expression and add it to the text. One that is not constant is
 * written as calc# and its number.
 */
static bool take_expression(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t, bool percent, bool negative)
{
	int32_t start = *ctx;
	css_fixed length;
	uint32_t unit;
	char s[24];

	if (css__parse_unit_specifier(c, vector, ctx, UNIT_PX, &length,
			&unit) != CSS_OK || (unit == UNIT_CALC_PCT &&
			percent == false)) {
		*ctx = start;
		return false;
	}
	if (unit == UNIT_CALC_PCT || unit == UNIT_CALC_LENGTH) {
		snprintf(s, sizeof(s), "calc#%d", (int) length);
		add(t, s);
		return true;
	}
	if (unit_name(unit) == NULL) {
		*ctx = start;
		return false;
	}
	add_number(t, negative ? length : max(length, 0));
	add(t, unit_name(unit));
	return true;
}

/** Take a length and add it to the text. */
static bool take_length(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t, bool percent, bool negative)
{
	const css_token *token = peek(vector, ctx);
	int32_t start = *ctx;
	css_fixed length;
	uint32_t unit;

	if (token != NULL && css__is_calc(c, token))
		return take_expression(c, vector, ctx, t, percent, negative);
	if (token == NULL || (token->type != CSS_TOKEN_NUMBER &&
			token->type != CSS_TOKEN_DIMENSION &&
			token->type != CSS_TOKEN_PERCENTAGE))
		return false;
	if (css__parse_unit_specifier(c, vector, ctx, UNIT_PX, &length,
			&unit) != CSS_OK || unit_name(unit) == NULL ||
			(token->type == CSS_TOKEN_NUMBER && length != 0) ||
			(unit == UNIT_PCT && percent == false) ||
			(length < 0 && negative == false)) {
		*ctx = start;
		return false;
	}
	add_number(t, length);
	add(t, unit_name(unit));
	return true;
}

/** Take a colour and add it to the text. */
static bool take_colour(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	const css_token *token = peek(vector, ctx);
	int32_t start = *ctx;
	uint16_t value;
	uint32_t colour;
	char s[16];

	if (token == NULL || (token->type != CSS_TOKEN_IDENT &&
			token->type != CSS_TOKEN_HASH &&
			token->type != CSS_TOKEN_FUNCTION) ||
			css__parse_colour_specifier(c, vector, ctx, &value,
			&colour) != CSS_OK) {
		*ctx = start;
		return false;
	}
	if (value == COLOR_CURRENT_COLOR) {
		add(t, "currentcolor");
	} else {
		snprintf(s, sizeof(s), "#%08x", value == COLOR_TRANSPARENT ?
				0 : (unsigned int) colour);
		add(t, s);
	}
	return true;
}

/** Take an angle and add it to the text in degrees. */
static bool take_angle(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	const css_token *token = peek(vector, ctx);
	int32_t start = *ctx;
	css_fixed angle;
	uint32_t unit;
	enum unit type;
	double v;

	if (token != NULL && css__is_calc(c, token)) {
		if (css__math_work_out(c, vector, ctx, &v, &type) == false ||
				type != UNIT_DEG) {
			*ctx = start;
			return false;
		}
		add_number(t, FLTTOFIX(v));
		add(t, "deg");
		return true;
	}
	if (token == NULL || (token->type != CSS_TOKEN_DIMENSION &&
			token->type != CSS_TOKEN_NUMBER))
		return false;
	if (css__parse_unit_specifier(c, vector, ctx, UNIT_DEG, &angle,
			&unit) != CSS_OK || (unit & UNIT_ANGLE) == 0 ||
			(token->type == CSS_TOKEN_NUMBER && angle != 0)) {
		*ctx = start;
		return false;
	}
	if (unit == UNIT_GRAD)
		angle = FMUL(angle, FLTTOFIX(0.9));
	else if (unit == UNIT_RAD)
		angle = FMUL(angle, FLTTOFIX(57.29578));
	else if (unit == UNIT_TURN)
		angle = FMUL(angle, INTTOFIX(360));
	add_number(t, angle);
	add(t, "deg");
	return true;
}

/** Add 100% less a percentage, false if the text is not one. */
static bool add_rest(struct text *t, const char *percentage)
{
	char *end;
	double v = strtod(percentage, &end);

	if (end == percentage || *end != '%')
		return false;
	add_number(t, FLTTOFIX(100 - v));
	add(t, "%");
	return true;
}

/** Take a position of one to four values, three only if allowed. */
static css_error take_place(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t, bool three)
{
	static const char *const words[] = { "left", "right", "top", "bottom",
			"center", NULL };
	struct text offset[4] = { { 0 } };
	const char *word[4] = { NULL };
	int count, i, x = -1, y = -1, keywords = 0;
	css_error error = CSS_INVALID;

	for (count = 0; count < 4; count++) {
		word[count] = take_word(vector, ctx, words);
		if (word[count] != NULL)
			keywords++;
		else if (take_length(c, vector, ctx, &offset[count], true,
				true) == false)
			break;
	}
	if (count == 0 || (count == 3 && three == false))
		goto out;
	if (count <= 2) {
		x = 0;
		y = count == 2 ? 1 : -1;
		if ((word[0] != NULL && strchr("tb", word[0][0]) != NULL) ||
				(count == 2 && word[1] != NULL &&
				strchr("lr", word[1][0]) != NULL)) {
			y = 0;
			x = count == 2 ? 1 : -1;
			if (count == 2 && keywords != 2)
				goto out;
		}
		if ((x >= 0 && word[x] != NULL &&
				strchr("tb", word[x][0]) != NULL) ||
				(y >= 0 && word[y] != NULL &&
				strchr("lr", word[y][0]) != NULL))
			goto out;
	} else {
		for (i = 0; i < count; i++) {
			if (word[i] == NULL) {
				if (i == 0 || word[i - 1] == NULL ||
						word[i - 1][0] == 'c')
					goto out;
			} else if (strchr("lr", word[i][0]) != NULL) {
				if (x >= 0)
					goto out;
				x = i;
			} else if (strchr("tb", word[i][0]) != NULL) {
				if (y >= 0)
					goto out;
				y = i;
			}
		}
		if (keywords != 2)
			goto out;
		for (i = 0; i < count; i++) {
			if (word[i] == NULL || word[i][0] != 'c')
				continue;
			if (x < 0)
				x = i;
			else if (y < 0)
				y = i;
		}
		if (x < 0 || y < 0)
			goto out;
	}
	for (i = 0; i < 2; i++) {
		int at = i == 0 ? x : y;
		const char *w = at < 0 ? "center" : word[at];
		bool more = count > 2 && at + 1 < count &&
				word[at + 1] == NULL;

		if (i == 1)
			add(t, " ");
		if (w == NULL)
			add(t, offset[at].s);
		else if (more && (w[0] == 'r' || w[0] == 'b')) {
			if (add_rest(t, offset[at + 1].s) == false)
				add(t, w), add(t, " "),
						add(t, offset[at + 1].s);
		}
		else if (more)
			add(t, offset[at + 1].s);
		else
			add(t, w[0] == 'c' ? "50%" : w[0] == 'r' ||
					w[0] == 'b' ? "100%" : "0%");
	}
	error = CSS_OK;
out:
	for (i = 0; i < 4; i++)
		free(offset[i].s);
	return error;
}

/** Take the position of a background. */
static css_error take_position(css_language *c,
		const parserutils_vector *vector, int32_t *ctx, struct text *t)
{
	return take_place(c, vector, ctx, t, true);
}

/** Take the position of a thing that is not a background. */
static css_error take_point(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	return take_place(c, vector, ctx, t, false);
}

/** Take the size of a background. */
static css_error take_size(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	static const char *const whole[] = { "cover", "contain", NULL };
	static const char *const automatic[] = { "auto", NULL };
	const char *word = take_word(vector, ctx, whole);

	if (word != NULL) {
		add(t, word);
		return CSS_OK;
	}
	word = take_word(vector, ctx, automatic);
	if (word != NULL)
		add(t, word);
	else if (take_length(c, vector, ctx, t, true, false) == false)
		return CSS_INVALID;
	add(t, " ");
	word = take_word(vector, ctx, automatic);
	if (word != NULL || take_length(c, vector, ctx, t, true, false) ==
			false)
		add(t, "auto");
	return CSS_OK;
}

/** Take the repetition of a background. */
static css_error take_repeat(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	static const char *const one[] = { "repeat-x", "repeat-y", NULL };
	static const char *const two[] = { "repeat", "no-repeat", "space",
			"round", NULL };
	const char *word = take_word(vector, ctx, one), *other;

	(void) c;
	if (word != NULL) {
		add(t, word[7] == 'x' ? "repeat no-repeat" :
				"no-repeat repeat");
		return CSS_OK;
	}
	word = take_word(vector, ctx, two);
	if (word == NULL)
		return CSS_INVALID;
	other = take_word(vector, ctx, two);
	add(t, word);
	add(t, " ");
	add(t, other != NULL ? other : word);
	return CSS_OK;
}

/** Take the name of a box. */
static css_error take_box(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	static const char *const words[] = { "border-box", "padding-box",
			"content-box", NULL };
	const char *word = take_word(vector, ctx, words);

	(void) c;
	if (word == NULL)
		return CSS_INVALID;
	add(t, word);
	return CSS_OK;
}

/** Take what a background moves with. */
static css_error take_attachment(css_language *c,
		const parserutils_vector *vector, int32_t *ctx, struct text *t)
{
	static const char *const words[] = { "scroll", "fixed", "local",
			NULL };
	const char *word = take_word(vector, ctx, words);

	(void) c;
	if (word == NULL)
		return CSS_INVALID;
	add(t, word);
	return CSS_OK;
}

/** Take the name of an area that a background is cut to. */
static css_error take_clip(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	static const char *const texts[] = { "text", NULL };
	static const char *const areas[] = { "border-area", NULL };
	bool text = take_word(vector, ctx, texts) != NULL;
	bool area = take_word(vector, ctx, areas) != NULL;

	if (area && text == false)
		text = take_word(vector, ctx, texts) != NULL;
	if (area == false && text == false)
		return take_box(c, vector, ctx, t);
	add(t, area && text ? "border-area text" : area ? "border-area" :
			"text");
	return CSS_OK;
}

/**
 * Take the colour space that a gradient mixes its colours in.
 *
 * \param t  Updated to the space and the way of the hue, unless there is none
 * \return false if the space is not known
 */
static bool take_space(const parserutils_vector *vector, int32_t *ctx,
		struct text *t)
{
	static const char *const in[] = { "in", NULL };
	static const char *const spaces[] = { "srgb", "srgb-linear",
			"display-p3", "display-p3-linear", "a98-rgb",
			"prophoto-rgb", "rec2020", "lab", "oklab", "xyz",
			"xyz-d50", "xyz-d65", NULL };
	static const char *const round[] = { "hsl", "hwb", "lch", "oklch",
			NULL };
	static const char *const ways[] = { "shorter", "longer", "increasing",
			"decreasing", NULL };
	static const char *const hue[] = { "hue", NULL };
	const char *space, *way;

	if (t->length > 0 || take_word(vector, ctx, in) == NULL)
		return true;
	space = take_word(vector, ctx, spaces);
	if (space != NULL) {
		add(t, space);
		return true;
	}
	space = take_word(vector, ctx, round);
	if (space == NULL)
		return false;
	add(t, space);
	way = take_word(vector, ctx, ways);
	if (way == NULL)
		return true;
	if (way[0] != 's') {
		add(t, " ");
		add(t, way);
		add(t, " hue");
	}
	return take_word(vector, ctx, hue) != NULL;
}

/** Whether the next colour is of the kind that is mixed in oklab. */
static bool is_new_colour(const parserutils_vector *vector, int32_t *ctx)
{
	static const char *const names[] = { "color", "color-mix", "lab",
			"oklab", "lch", "oklch" };
	const css_token *token = peek(vector, ctx);
	size_t i;

	if (token == NULL || token->type != CSS_TOKEN_FUNCTION)
		return false;
	for (i = 0; i < sizeof(names) / sizeof(*names); i++)
		if (is_word(token->idata, names[i]))
			return true;
	return false;
}

/** Take the direction of a linear gradient. */
static css_error take_direction(css_language *c,
		const parserutils_vector *vector, int32_t *ctx, struct text *t)
{
	static const char *const to[] = { "to", NULL };
	static const char *const sides[] = { "left", "right", "top", "bottom",
			NULL };
	const char *a, *b;

	if (take_word(vector, ctx, to) != NULL) {
		a = take_word(vector, ctx, sides);
		if (a == NULL)
			return CSS_INVALID;
		b = take_word(vector, ctx, sides);
		if (b != NULL && (strchr("lr", a[0]) != NULL) ==
				(strchr("lr", b[0]) != NULL))
			return CSS_INVALID;
		if (b != NULL && strchr("tb", b[0]) != NULL) {
			const char *swap = a;

			a = b;
			b = swap;
		}
		add(t, "to ");
		add(t, a);
		if (b != NULL)
			add(t, " "), add(t, b);
	} else {
		take_angle(c, vector, ctx, t);
	}
	return CSS_OK;
}

/** Take the shape of a radial or conic gradient. */
static css_error take_shape(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t, bool conic)
{
	static const char *const shapes[] = { "circle", "ellipse", NULL };
	static const char *const sizes[] = { "closest-side", "closest-corner",
			"farthest-side", "farthest-corner", NULL };
	static const char *const from[] = { "from", NULL };
	static const char *const at[] = { "at", NULL };
	const char *shape = NULL, *size = NULL;
	struct text length = { 0 };
	int lengths = 0, pass;
	bool any = false;

	if (conic) {
		if (take_word(vector, ctx, from) != NULL) {
			add(t, "from ");
			if (take_angle(c, vector, ctx, t) == false)
				return CSS_INVALID;
			any = true;
		}
	} else {
		for (pass = 0; pass < 2; pass++) {
			if (shape == NULL)
				shape = take_word(vector, ctx, shapes);
			if (size == NULL && lengths == 0)
				size = take_word(vector, ctx, sizes);
			while (size == NULL && lengths < 2) {
				if (lengths > 0)
					add(&length, " ");
				if (take_length(c, vector, ctx, &length, true,
						false) == false)
					break;
				lengths++;
			}
		}
		if (shape == NULL)
			shape = lengths == 1 ? "circle" : "ellipse";
		else
			any = true;
		if ((shape[0] == 'c' && lengths == 2) || (shape[0] == 'e' &&
				lengths == 1) || (lengths == 1 && length.s !=
				NULL && strchr(length.s, '%') != NULL)) {
			free(length.s);
			return CSS_INVALID;
		}
		if (size != NULL || lengths > 0)
			any = true;
		if (any || peek(vector, ctx) == NULL ||
				peek(vector, ctx)->type == CSS_TOKEN_IDENT) {
			struct text place = { 0 };
			int32_t start = *ctx;

			if (take_word(vector, ctx, at) != NULL) {
				if (take_point(c, vector, ctx, &place) !=
						CSS_OK) {
					free(place.s);
					free(length.s);
					return CSS_INVALID;
				}
				any = true;
			} else {
				*ctx = start;
			}
			if (any) {
				add(t, shape);
				add(t, " ");
				add(t, lengths > 0 ? length.s : size != NULL ?
						size : "farthest-corner");
				add(t, " at ");
				add(t, place.s != NULL ? place.s : "50% 50%");
			}
			free(place.s);
		}
		free(length.s);
		return CSS_OK;
	}
	if (take_word(vector, ctx, at) != NULL) {
		add(t, any ? " at " : "from 0deg at ");
		if (take_point(c, vector, ctx, t) != CSS_OK)
			return CSS_INVALID;
	} else if (any) {
		add(t, " at 50% 50%");
	}
	return CSS_OK;
}

/** Take the place of a colour in a gradient. */
static bool take_stop(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t, bool conic)
{
	const size_t length = t->length;
	int32_t start = *ctx;

	if (conic == false)
		return take_length(c, vector, ctx, t, true, true);
	if (take_angle(c, vector, ctx, t))
		return true;
	if (take_length(c, vector, ctx, t, true, true) && t->s != NULL &&
			t->s[t->length - 1] == '%')
		return true;
	*ctx = start;
	t->length = length;
	if (t->s != NULL)
		t->s[length] = 0;
	return false;
}

/** Take the rest of a gradient after its name. */
static css_error take_gradient(css_language *c,
		const parserutils_vector *vector, int32_t *ctx, struct text *t,
		char kind)
{
	int colours = 0, places;
	bool hint = true, is_new = false;
	struct text space = { 0 }, shape = { 0 }, stops = { 0 };
	css_error error = CSS_INVALID;

	if (take_space(vector, ctx, &space) == false)
		goto out;
	error = kind == 'l' ? take_direction(c, vector, ctx, &shape) :
			take_shape(c, vector, ctx, &shape, kind == 'c');
	if (error != CSS_OK)
		goto out;
	error = CSS_INVALID;
	if (take_space(vector, ctx, &space) == false || ((space.length > 0 ||
			shape.length > 0) && take_char(vector, ctx, ',') ==
			false))
		goto out;
	do {
		if (colours > 0)
			add(&stops, ", ");
		if (hint == false && take_stop(c, vector, ctx, &stops,
				kind == 'c')) {
			hint = true;
			continue;
		}
		is_new |= is_new_colour(vector, ctx);
		if (take_colour(c, vector, ctx, &stops) == false)
			goto out;
		hint = false;
		colours++;
		for (places = 0; places < 2; places++) {
			size_t length = stops.length;

			add(&stops, " ");
			if (take_stop(c, vector, ctx, &stops, kind == 'c') ==
					false) {
				stops.length = length;
				if (stops.s != NULL)
					stops.s[length] = 0;
				break;
			}
		}
	} while (take_char(vector, ctx, ','));
	if (hint || take_char(vector, ctx, ')') == false)
		goto out;
	if (space.length == 0 && is_new)
		add(&space, "oklab");
	if (space.length > 0 && strcmp(space.s, "srgb") != 0) {
		add(t, "in ");
		add(t, space.s);
		add(t, ", ");
	}
	if (shape.length > 0) {
		add(t, shape.s);
		add(t, ", ");
	}
	if (stops.length > 0)
		add(t, stops.s);
	add(t, ")");
	t->failed |= space.failed || shape.failed || stops.failed;
	error = CSS_OK;
out:
	free(space.s);
	free(shape.s);
	free(stops.s);
	return error;
}

/** Take a resolution, 0 or more pixels for each unit. */
static bool take_resolution(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		double *resolution)
{
	const css_token *token = peek(vector, ctx);
	int32_t start = *ctx;
	enum unit type;
	char *unit;
	double v;

	if (token != NULL && css__is_calc(c, token)) {
		if (css__math_work_out(c, vector, ctx, &v, &type) &&
				type == UNIT_DPI) {
			*resolution = v < 0 ? 0 : v / 96;
			return true;
		}
		*ctx = start;
		return false;
	}
	if (token == NULL || token->type != CSS_TOKEN_DIMENSION)
		return false;
	v = strtod(lwc_string_data(token->idata), &unit);
	if (strcasecmp(unit, "dpi") == 0)
		v /= 96;
	else if (strcasecmp(unit, "dpcm") == 0)
		v *= 2.54 / 96;
	else if (strcasecmp(unit, "x") != 0 && strcasecmp(unit, "dppx") != 0)
		return false;
	if (v < 0)
		return false;
	*resolution = v;
	parserutils_vector_iterate(vector, ctx);
	return true;
}

/** Take the type of a picture in a set. */
static bool take_type(const parserutils_vector *vector, int32_t *ctx,
		bool *known)
{
	static const char *const types[] = { "image/png", "image/jpeg",
			"image/jpg", "image/gif", "image/webp", "image/bmp",
			"image/svg+xml", "image/x-icon" };
	const css_token *token = peek(vector, ctx);
	size_t i;

	if (token == NULL || token->type != CSS_TOKEN_FUNCTION ||
			is_word(token->idata, "type") == false)
		return false;
	parserutils_vector_iterate(vector, ctx);
	token = peek(vector, ctx);
	if (token == NULL || token->type != CSS_TOKEN_STRING)
		return false;
	parserutils_vector_iterate(vector, ctx);
	*known = false;
	for (i = 0; i < sizeof(types) / sizeof(*types); i++)
		*known |= is_word(token->idata, types[i]);
	return take_char(vector, ctx, ')');
}

/** Add the address of a picture to the text. */
static css_error add_url(css_language *c, struct text *t, lwc_string *address)
{
	lwc_string *url;
	css_error error;

	if (lwc_string_length(address) > 0 && lwc_string_data(address)[0] ==
			'#') {
		add(t, "url(\"");
		add_bytes(t, lwc_string_data(address),
				lwc_string_length(address));
		add(t, "\")");
		return CSS_OK;
	}
	error = c->sheet->resolve(c->sheet->resolve_pw, c->sheet->url,
			address, &url);
	if (error != CSS_OK)
		return error;
	add(t, "url(\"");
	add_bytes(t, lwc_string_data(url), lwc_string_length(url));
	add(t, "\")");
	lwc_string_unref(url);
	return CSS_OK;
}

static css_error take_image(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t);

/**
 * Take the options of an image set and add the best one for a screen with one
 * pixel for each unit. Its resolution follows if it is another one.
 */
static css_error take_image_set(css_language *c,
		const parserutils_vector *vector, int32_t *ctx, struct text *t)
{
	struct text best = { 0 }, option;
	double resolution, chosen = 0;
	const css_token *token;
	char s[32];
	css_error error;
	bool known, sized, typed;

	do {
		memset(&option, 0, sizeof(option));
		resolution = 1;
		known = true;
		sized = typed = false;
		token = peek(vector, ctx);
		if (token != NULL && token->type == CSS_TOKEN_STRING) {
			parserutils_vector_iterate(vector, ctx);
			error = add_url(c, &option, token->idata);
		} else {
			error = take_image(c, vector, ctx, &option);
		}
		if (error == CSS_OK && strcmp(option.s, "none") == 0)
			error = CSS_INVALID;
		while (error == CSS_OK) {
			if (sized == false && take_resolution(c, vector, ctx,
					&resolution))
				sized = true;
			else if (typed == false && take_type(vector, ctx,
					&known))
				typed = true;
			else
				break;
		}
		if (error != CSS_OK) {
			free(option.s);
			free(best.s);
			return error;
		}
		if (known && resolution > 0 && (best.s == NULL ||
				(chosen < 1 && resolution > chosen) ||
				(resolution >= 1 && resolution < chosen))) {
			free(best.s);
			best = option;
			chosen = resolution;
		} else {
			free(option.s);
		}
	} while (take_char(vector, ctx, ','));
	if (take_char(vector, ctx, ')') == false) {
		free(best.s);
		return CSS_INVALID;
	}
	add(t, best.s != NULL ? best.s : "linear-gradient(#00000000)");
	if (best.s != NULL && best.s[0] == 'u' && chosen != 1) {
		snprintf(s, sizeof(s), " %gx", chosen);
		add(t, s);
	}
	free(best.s);
	return CSS_OK;
}

/* exported function documented in parse/properties/utils.h */
bool css__is_image_set(const css_token *token)
{
	return token->type == CSS_TOKEN_FUNCTION &&
			(is_word(token->idata, "image-set") ||
			is_word(token->idata, "-webkit-image-set"));
}

/* exported function documented in parse/properties/utils.h */
css_error css__parse_image_set(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **url)
{
	struct text t = { 0 };
	css_error error = take_image_set(c, vector, ctx, &t);

	*url = NULL;
	if (error == CSS_OK && (t.failed || t.s == NULL))
		error = CSS_NOMEM;
	if (error == CSS_OK && strncmp(t.s, "url(\"", 5) != 0)
		error = CSS_INVALID;
	if (error == CSS_OK && lwc_intern_string(t.s + 5, strcspn(t.s + 5,
			"\""), url) != lwc_error_ok)
		error = CSS_NOMEM;
	free(t.s);
	return error;
}

/** Take an image. */
static css_error take_image(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	static const char *const none[] = { "none", NULL };
	static const char *const gradients[] = { "linear-gradient",
			"repeating-linear-gradient", "radial-gradient",
			"repeating-radial-gradient", "conic-gradient",
			"repeating-conic-gradient" };
	const css_token *token;
	size_t i;

	if (take_word(vector, ctx, none) != NULL) {
		add(t, "none");
		return CSS_OK;
	}
	token = peek(vector, ctx);
	if (token != NULL && token->type == CSS_TOKEN_URI) {
		parserutils_vector_iterate(vector, ctx);
		return add_url(c, t, token->idata);
	}
	if (token == NULL || token->type != CSS_TOKEN_FUNCTION)
		return CSS_INVALID;
	if (css__is_image_set(token)) {
		parserutils_vector_iterate(vector, ctx);
		return take_image_set(c, vector, ctx, t);
	}
	if (is_word(token->idata, "image")) {
		parserutils_vector_iterate(vector, ctx);
		add(t, "linear-gradient(");
		if (take_colour(c, vector, ctx, t) == false ||
				take_char(vector, ctx, ')') == false)
			return CSS_INVALID;
		add(t, ")");
		return CSS_OK;
	}
	for (i = 0; i < sizeof(gradients) / sizeof(*gradients); i++) {
		if (is_word(token->idata, gradients[i]) == false)
			continue;
		parserutils_vector_iterate(vector, ctx);
		add(t, gradients[i]);
		add(t, "(");
		return take_gradient(c, vector, ctx, t, "lrc"[i / 2]);
	}
	return CSS_INVALID;
}

/* exported function documented in parse/properties/utils.h */
css_error css__parse_any_image(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **image)
{
	struct text t = { 0 };
	const css_token *token = peek(vector, ctx);
	css_error error;
	const char *s;
	size_t length;

	if (token == NULL || token->type == CSS_TOKEN_IDENT)
		return CSS_INVALID;
	error = take_image(c, vector, ctx, &t);
	if (error == CSS_OK && (t.failed || t.s == NULL))
		error = CSS_NOMEM;
	if (error == CSS_OK) {
		s = t.s;
		length = t.length;
		if (strncmp(s, "url(\"", 5) == 0) {
			s += 5;
			length = strcspn(s, "\"");
		}
		if (lwc_intern_string(s, length, image) != lwc_error_ok)
			error = CSS_NOMEM;
	}
	free(t.s);
	return error;
}

/** Take one shadow of a box: x, y, blur, spread, colour and maybe inset. */
static css_error take_shadow(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	static const char *const words[] = { "inset", NULL };
	struct text colour = { 0 };
	int lengths = 0;
	bool inset = false;

	for (;;) {
		if (inset == false && take_word(vector, ctx, words) != NULL) {
			inset = true;
		} else if (lengths == 0 && take_length(c, vector, ctx, t,
				false, true)) {
			for (lengths = 1; lengths < 4; lengths++) {
				size_t length = t->length;

				add(t, " ");
				if (take_length(c, vector, ctx, t, false,
						lengths != 2) == false) {
					t->length = length;
					if (t->s != NULL)
						t->s[length] = 0;
					break;
				}
			}
		} else if (colour.s != NULL || take_colour(c, vector, ctx,
				&colour) == false) {
			break;
		}
	}
	if (lengths >= 2) {
		for (; lengths < 4; lengths++)
			add(t, " 0px");
		add(t, " ");
		add(t, colour.s != NULL ? colour.s : "currentcolor");
		if (inset)
			add(t, " inset");
	}
	free(colour.s);
	return lengths < 2 ? CSS_INVALID : CSS_OK;
}

/** Take a list with commas. */
static css_error take_list(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t, item_parser item, int *count)
{
	css_error error;

	*count = 0;
	do {
		if (*count > 0)
			add(t, ", ");
		error = item(c, vector, ctx, t);
		if (error != CSS_OK)
			return error;
		++*count;
	} while (take_char(vector, ctx, ','));
	return t->failed ? CSS_NOMEM : CSS_OK;
}

/** Write a declaration with a text, or with none for the usual value. */
static css_error put_text(css_language *c, css_style *result, opcode_t op,
		const char *s)
{
	lwc_string *string;
	uint32_t number;
	css_error error;

	if (s == NULL)
		return css__stylesheet_style_appendOPV(result, op, 0,
				BACKGROUND_IMAGE_NONE);
	if (lwc_intern_string(s, strlen(s), &string) != lwc_error_ok)
		return CSS_NOMEM;
	error = css__stylesheet_string_add(c->sheet, string, &number);
	if (error == CSS_OK)
		error = css__stylesheet_style_appendOPV(result, op, 0,
				BACKGROUND_IMAGE_URI);
	if (error == CSS_OK)
		error = css__stylesheet_style_append(result, number);
	return error;
}

/**
 * Handle inherit, initial and the like for some properties.
 *
 * \return whether there was such a word, error is then set
 */
static bool take_flag(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_style *result, const opcode_t *ops,
		int count, css_error *error)
{
	const css_token *token = peek(vector, ctx);
	enum flag_value flag;
	int i;

	*error = CSS_OK;
	if (token == NULL)
		return false;
	flag = get_css_flag_value(c, token);
	if (flag == FLAG_VALUE__NONE)
		return false;
	for (i = 0; i < count && *error == CSS_OK; i++)
		*error = css_stylesheet_style_flag_value(result, flag, ops[i]);
	if (*error == CSS_OK)
		parserutils_vector_iterate(vector, ctx);
	return true;
}

/** Parse a property that is a list of items. */
static css_error parse_list(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_style *result, opcode_t op,
		item_parser item, const char *usual)
{
	int32_t start = *ctx;
	struct text t = { 0 };
	css_error error;
	int count;

	if (take_flag(c, vector, ctx, result, &op, 1, &error) == false) {
		error = take_list(c, vector, ctx, &t, item, &count);
		if (error == CSS_OK)
			error = put_text(c, result, op, strcmp(t.s, usual) ==
					0 ? NULL : t.s);
	}
	free(t.s);
	if (error != CSS_OK)
		*ctx = start;
	return error;
}

/** Write the image of a background from its text. */
static css_error put_image(css_language *c, css_style *result, const char *s,
		int count)
{
	lwc_string *url;
	uint32_t number;
	css_error error;
	size_t length = strlen(s);

	if (count > 1 || (strcmp(s, "none") != 0 && (strncmp(s, "url(", 4) !=
			0 || s[length - 1] != ')'))) {
		error = css__stylesheet_style_appendOPV(result,
				CSS_PROP_BACKGROUND_IMAGE, 0,
				BACKGROUND_IMAGE_NONE);
		return error != CSS_OK ? error : put_text(c, result,
				CSS_PROP_BACKGROUND_IMAGES, s);
	}
	if (s[0] == 'n') {
		error = css__stylesheet_style_appendOPV(result,
				CSS_PROP_BACKGROUND_IMAGE, 0,
				BACKGROUND_IMAGE_NONE);
	} else {
		if (lwc_intern_string(s + 5, length - 7, &url) != lwc_error_ok)
			return CSS_NOMEM;
		error = css__stylesheet_string_add(c->sheet, url, &number);
		if (error == CSS_OK)
			error = css__stylesheet_style_appendOPV(result,
					CSS_PROP_BACKGROUND_IMAGE, 0,
					BACKGROUND_IMAGE_URI);
		if (error == CSS_OK)
			error = css__stylesheet_style_append(result, number);
	}
	return error != CSS_OK ? error : put_text(c, result,
			CSS_PROP_BACKGROUND_IMAGES, NULL);
}

/** Read a length of a text again. */
static const char *read_length(const char *s, css_fixed *length,
		uint32_t *unit)
{
	char *end;
	size_t n;

	*length = FLTTOFIX(strtod(s, &end));
	n = strcspn(end, " ,");
	if (*end == '%')
		*unit = UNIT_PCT;
	else if (css__parse_unit_keyword(end, n, unit) != CSS_OK)
		*unit = UNIT_PX;
	return end + n;
}

/** Write the position of a background from its text. */
static css_error put_position(css_language *c, css_style *result,
		const char *s, int count)
{
	css_fixed h, v;
	uint32_t hu, vu;
	css_error error;
	const char *second;
	bool simple = count == 1 && strchr("rb", s[0]) == NULL &&
			strstr(s, " b") == NULL && strchr(s, '#') == NULL;

	if (simple) {
		second = read_length(s, &h, &hu);
		read_length(second + 1, &v, &vu);
	} else {
		h = v = 0;
		hu = vu = UNIT_PCT;
	}
	error = css__stylesheet_style_appendOPV(result,
			CSS_PROP_BACKGROUND_POSITION, 0,
			BACKGROUND_POSITION_HORZ_SET |
			BACKGROUND_POSITION_VERT_SET);
	if (error == CSS_OK)
		error = css__stylesheet_style_vappend(result, 4, h, hu, v, vu);
	return error != CSS_OK ? error : put_text(c, result,
			CSS_PROP_BACKGROUND_POSITIONS, simple ? NULL : s);
}

/** Write the repetition of a background from its text. */
static css_error put_repeat(css_language *c, css_style *result, const char *s,
		int count)
{
	uint16_t value = BACKGROUND_REPEAT_REPEAT;
	bool simple = true;
	css_error error;

	if (count > 1)
		simple = false;
	else if (strcmp(s, "repeat no-repeat") == 0)
		value = BACKGROUND_REPEAT_REPEAT_X;
	else if (strcmp(s, "no-repeat repeat") == 0)
		value = BACKGROUND_REPEAT_REPEAT_Y;
	else if (strcmp(s, "no-repeat no-repeat") == 0)
		value = BACKGROUND_REPEAT_NO_REPEAT;
	else if (strcmp(s, "repeat repeat") != 0)
		simple = false;
	error = css__stylesheet_style_appendOPV(result,
			CSS_PROP_BACKGROUND_REPEAT, 0, value);
	return error != CSS_OK ? error : put_text(c, result,
			CSS_PROP_BACKGROUND_REPEATS, simple ? NULL : s);
}

/** Parse a property of backgrounds that has a short and a long form. */
static css_error parse_pair(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_style *result, opcode_t simple, opcode_t list,
		item_parser item, css_error (*put)(css_language *c,
		css_style *result, const char *s, int count))
{
	const opcode_t ops[2] = { simple, list };
	int32_t start = *ctx;
	struct text t = { 0 };
	css_error error;
	int count;

	if (take_flag(c, vector, ctx, result, ops, 2, &error) == false) {
		error = take_list(c, vector, ctx, &t, item, &count);
		if (error == CSS_OK)
			error = put(c, result, t.s, count);
	}
	free(t.s);
	if (error != CSS_OK)
		*ctx = start;
	return error;
}

/** Parse background-image. */
css_error css__parse_background_image(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_pair(c, vector, ctx, result, CSS_PROP_BACKGROUND_IMAGE,
			CSS_PROP_BACKGROUND_IMAGES, take_image, put_image);
}

/** Parse background-position. */
css_error css__parse_background_position(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_pair(c, vector, ctx, result, CSS_PROP_BACKGROUND_POSITION,
			CSS_PROP_BACKGROUND_POSITIONS, take_position,
			put_position);
}

/** Parse background-repeat. */
css_error css__parse_background_repeat(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_pair(c, vector, ctx, result, CSS_PROP_BACKGROUND_REPEAT,
			CSS_PROP_BACKGROUND_REPEATS, take_repeat, put_repeat);
}

/** Parse background-size. */
css_error css__parse_background_size(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_BACKGROUND_SIZE,
			take_size, "auto auto");
}

/** Parse background-attachment. */
css_error css__parse_background_attachment(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result,
			CSS_PROP_BACKGROUND_ATTACHMENT, take_attachment,
			"scroll");
}

/** Parse background-origin. */
css_error css__parse_background_origin(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_BACKGROUND_ORIGIN,
			take_box, "padding-box");
}

/** Parse background-clip. */
css_error css__parse_background_clip(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_BACKGROUND_CLIP,
			take_clip, "border-box");
}

/** Parse box-shadow. */
css_error css__parse_box_shadow(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	const css_token *token = peek(vector, ctx);

	if (token != NULL && token->type == CSS_TOKEN_IDENT &&
			is_word(token->idata, "none")) {
		parserutils_vector_iterate(vector, ctx);
		return put_text(c, result, CSS_PROP_BOX_SHADOW, NULL);
	}
	return parse_list(c, vector, ctx, result, CSS_PROP_BOX_SHADOW,
			take_shadow, "none");
}

/** Take the two radii of a corner. */
static css_error take_radius(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	size_t length;

	if (take_length(c, vector, ctx, t, true, false) == false)
		return CSS_INVALID;
	length = t->length;
	add(t, " ");
	if (take_length(c, vector, ctx, t, true, false) == false)
		add_bytes(t, t->s, length);
	return CSS_OK;
}

/** Parse the radius of one corner. */
static css_error parse_radius(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_style *result, opcode_t op)
{
	int32_t start = *ctx;
	struct text t = { 0 };
	css_error error;

	if (take_flag(c, vector, ctx, result, &op, 1, &error) == false) {
		error = take_radius(c, vector, ctx, &t);
		if (error == CSS_OK)
			error = put_text(c, result, op, strcmp(t.s,
					"0px 0px") == 0 ? NULL : t.s);
	}
	free(t.s);
	if (error != CSS_OK)
		*ctx = start;
	return error;
}

/** Parse border-top-left-radius. */
css_error css__parse_border_top_left_radius(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_radius(c, vector, ctx, result,
			CSS_PROP_BORDER_TOP_LEFT_RADIUS);
}

/** Parse border-top-right-radius. */
css_error css__parse_border_top_right_radius(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_radius(c, vector, ctx, result,
			CSS_PROP_BORDER_TOP_RIGHT_RADIUS);
}

/** Parse border-bottom-right-radius. */
css_error css__parse_border_bottom_right_radius(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_radius(c, vector, ctx, result,
			CSS_PROP_BORDER_BOTTOM_RIGHT_RADIUS);
}

/** Parse border-bottom-left-radius. */
css_error css__parse_border_bottom_left_radius(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_radius(c, vector, ctx, result,
			CSS_PROP_BORDER_BOTTOM_LEFT_RADIUS);
}

/** Take one to four radii and give each corner its own. */
static bool take_corners(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text corner[4])
{
	static const int same[4] = { 0, 0, 0, 1 };
	int i, count;

	for (count = 0; count < 4; count++)
		if (take_length(c, vector, ctx, &corner[count], true, false) ==
				false)
			break;
	if (count == 0)
		return false;
	for (i = count; i < 4; i++)
		add(&corner[i], corner[same[i]].s);
	return true;
}

/** Parse border-radius. */
css_error css__parse_border_radius(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const opcode_t ops[4] = { CSS_PROP_BORDER_TOP_LEFT_RADIUS,
			CSS_PROP_BORDER_TOP_RIGHT_RADIUS,
			CSS_PROP_BORDER_BOTTOM_RIGHT_RADIUS,
			CSS_PROP_BORDER_BOTTOM_LEFT_RADIUS };
	struct text h[4] = { { 0 } }, v[4] = { { 0 } };
	int32_t start = *ctx;
	css_error error;
	int i;

	if (take_flag(c, vector, ctx, result, ops, 4, &error)) {
		if (error != CSS_OK)
			*ctx = start;
		return error;
	}
	error = take_corners(c, vector, ctx, h) ? CSS_OK : CSS_INVALID;
	if (error == CSS_OK && take_char(vector, ctx, '/') &&
			take_corners(c, vector, ctx, v) == false)
		error = CSS_INVALID;
	for (i = 0; i < 4 && error == CSS_OK; i++) {
		size_t length = h[i].length;

		add(&h[i], " ");
		if (v[i].s != NULL)
			add(&h[i], v[i].s);
		else
			add_bytes(&h[i], h[i].s, length);
		error = h[i].failed ? CSS_NOMEM : put_text(c, result, ops[i],
				strcmp(h[i].s, "0px 0px") == 0 ? NULL :
				h[i].s);
	}
	for (i = 0; i < 4; i++) {
		free(h[i].s);
		free(v[i].s);
	}
	if (error != CSS_OK)
		*ctx = start;
	return error;
}

/** Take one layer of the background shorthand. */
static css_error take_layer(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text part[PART_COUNT], bool first,
		struct text *colour)
{
	static const char *const usual[PART_COUNT] = { "none", "0% 0%",
			"auto auto", "repeat repeat", "scroll",
			"padding-box", "border-box" };
	static const item_parser items[PART_COUNT] = { take_image,
			take_position, NULL, take_repeat, take_attachment,
			take_box, take_clip };
	bool seen[PART_COUNT] = { false }, any = false, found;
	int i;

	for (i = 0; i < PART_COUNT && first == false; i++)
		add(&part[i], ", ");
	do {
		found = false;
		for (i = 0; i < PART_COUNT && found == false; i++) {
			struct text t = { 0 };
			int32_t start = *ctx;

			if (seen[i] || items[i] == NULL)
				continue;
			if (items[i](c, vector, ctx, &t) == CSS_OK) {
				add(&part[i], t.s);
				seen[i] = found = true;
			} else {
				*ctx = start;
			}
			free(t.s);
			if (found && i == PART_POSITION &&
					take_char(vector, ctx, '/')) {
				if (take_size(c, vector, ctx,
						&part[PART_SIZE]) != CSS_OK)
					return CSS_INVALID;
				seen[PART_SIZE] = true;
			}
		}
		if (found == false && colour->s == NULL)
			found = take_colour(c, vector, ctx, colour);
		any |= found;
	} while (found);
	if (any == false)
		return CSS_INVALID;
	if (seen[PART_ORIGIN] && seen[PART_CLIP] == false) {
		const char *s = strrchr(part[PART_ORIGIN].s, ' ');

		add(&part[PART_CLIP], s != NULL ? s + 1 :
				part[PART_ORIGIN].s);
		seen[PART_CLIP] = true;
	}
	for (i = 0; i < PART_COUNT; i++)
		if (seen[i] == false)
			add(&part[i], usual[i]);
	return CSS_OK;
}

/** Whether all items of a list are the same usual value. */
static bool all_usual(const char *s, const char *usual)
{
	size_t length = strlen(usual);

	for (; strncmp(s, usual, length) == 0; s += length + 2)
		if (s[length] != ',')
			return s[length] == 0;
	return false;
}

/** Parse background. */
css_error css__parse_background(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const opcode_t ops[] = { CSS_PROP_BACKGROUND_ATTACHMENT,
			CSS_PROP_BACKGROUND_COLOR, CSS_PROP_BACKGROUND_IMAGE,
			CSS_PROP_BACKGROUND_IMAGES,
			CSS_PROP_BACKGROUND_POSITION,
			CSS_PROP_BACKGROUND_POSITIONS,
			CSS_PROP_BACKGROUND_REPEAT,
			CSS_PROP_BACKGROUND_REPEATS, CSS_PROP_BACKGROUND_SIZE,
			CSS_PROP_BACKGROUND_ORIGIN, CSS_PROP_BACKGROUND_CLIP };
	struct text part[PART_COUNT] = { { 0 } }, colour = { 0 };
	int32_t start = *ctx;
	css_error error;
	int i, count = 0;

	if (take_flag(c, vector, ctx, result, ops, sizeof(ops) / sizeof(*ops),
			&error))
		goto out;
	do {
		if (colour.s != NULL) {
			error = CSS_INVALID;
			goto out;
		}
		error = take_layer(c, vector, ctx, part, count == 0, &colour);
		if (error != CSS_OK)
			goto out;
		count++;
	} while (take_char(vector, ctx, ','));
	for (i = 0; i < PART_COUNT; i++)
		if (part[i].failed)
			error = CSS_NOMEM;
	if (error == CSS_OK)
		error = put_text(c, result, CSS_PROP_BACKGROUND_ATTACHMENT,
				all_usual(part[PART_ATTACHMENT].s, "scroll") ?
				NULL : part[PART_ATTACHMENT].s);
	if (error == CSS_OK)
		error = css__stylesheet_style_appendOPV(result,
				CSS_PROP_BACKGROUND_COLOR, 0,
				colour.s == NULL ?
				BACKGROUND_COLOR_TRANSPARENT :
				colour.s[0] == 'c' ?
				BACKGROUND_COLOR_CURRENT_COLOR :
				BACKGROUND_COLOR_SET);
	if (error == CSS_OK && colour.s != NULL && colour.s[0] == '#')
		error = css__stylesheet_style_append(result,
				strtoul(colour.s + 1, NULL, 16));
	if (error == CSS_OK)
		error = put_image(c, result, part[PART_IMAGE].s, count);
	if (error == CSS_OK)
		error = put_position(c, result, part[PART_POSITION].s, count);
	if (error == CSS_OK)
		error = put_repeat(c, result, part[PART_REPEAT].s, count);
	if (error == CSS_OK)
		error = put_text(c, result, CSS_PROP_BACKGROUND_SIZE,
				all_usual(part[PART_SIZE].s, "auto auto") ?
				NULL : part[PART_SIZE].s);
	if (error == CSS_OK)
		error = put_text(c, result, CSS_PROP_BACKGROUND_ORIGIN,
				all_usual(part[PART_ORIGIN].s, "padding-box") ?
				NULL : part[PART_ORIGIN].s);
	if (error == CSS_OK)
		error = put_text(c, result, CSS_PROP_BACKGROUND_CLIP,
				all_usual(part[PART_CLIP].s, "border-box") ?
				NULL : part[PART_CLIP].s);
out:
	for (i = 0; i < PART_COUNT; i++)
		free(part[i].s);
	free(colour.s);
	if (error != CSS_OK)
		*ctx = start;
	return error;
}

/** Take one position and nothing more. */
css_error css__parse_object_position(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_OBJECT_POSITION,
			take_point, "50% 50%");
}

/** Parse mask-image. */
css_error css__parse_mask_image(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_MASK_IMAGE,
			take_image, "none");
}

/** Parse mask-position. */
css_error css__parse_mask_position(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_MASK_POSITION,
			take_point, "0% 0%");
}

/** Parse mask-size. */
css_error css__parse_mask_size(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_MASK_SIZE,
			take_size, "auto auto");
}

/** Parse mask-repeat. */
css_error css__parse_mask_repeat(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_MASK_REPEAT,
			take_repeat, "repeat repeat");
}

/** Parts of a layer of a mask */
enum mask_part {
	MASK_IMAGE,
	MASK_POSITION,
	MASK_SIZE,
	MASK_REPEAT,
	MASK_ORIGIN,
	MASK_CLIP,
	MASK_COMPOSITE,
	MASK_MODE,
	MASK_COUNT
};

/** Take a part of a mask that is one word. */
static bool take_mask_word(const parserutils_vector *vector, int32_t *ctx,
		struct text part[MASK_COUNT], bool seen[MASK_COUNT])
{
	static const char *const boxes[] = { "border-box", "padding-box",
			"content-box", "fill-box", "stroke-box", "view-box",
			"no-clip", NULL };
	static const char *const composites[] = { "add", "subtract",
			"intersect", "exclude", NULL };
	static const char *const modes[] = { "alpha", "luminance",
			"match-source", NULL };
	const char *word = NULL;
	int32_t before = *ctx;
	int which = MASK_COUNT;

	if (seen[MASK_COMPOSITE] == false && (word = take_word(vector, ctx,
			composites)) != NULL)
		which = MASK_COMPOSITE;
	else if (seen[MASK_MODE] == false && (word = take_word(vector, ctx,
			modes)) != NULL)
		which = MASK_MODE;
	else if ((seen[MASK_ORIGIN] == false || seen[MASK_CLIP] == false) &&
			(word = take_word(vector, ctx, boxes)) != NULL)
		which = word[0] == 'n' ? MASK_CLIP : MASK_ORIGIN;
	if (which == MASK_COUNT)
		return false;
	if (which == MASK_ORIGIN && seen[MASK_ORIGIN])
		which = MASK_CLIP;
	if (seen[which]) {
		*ctx = before;
		return false;
	}
	add(&part[which], word);
	seen[which] = true;
	return true;
}

/** Parse mask. */
css_error css__parse_mask(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const opcode_t ops[MASK_COUNT] = { CSS_PROP_MASK_IMAGE,
			CSS_PROP_MASK_POSITION, CSS_PROP_MASK_SIZE,
			CSS_PROP_MASK_REPEAT, CSS_PROP_MASK_ORIGIN,
			CSS_PROP_MASK_CLIP, CSS_PROP_MASK_COMPOSITE,
			CSS_PROP_MASK_MODE };
	static const char *const usual[MASK_COUNT] = { "none", "0% 0%",
			"auto auto", "repeat repeat", "border-box",
			"border-box", "add", "match-source" };
	static const item_parser items[] = { take_image, take_point, NULL,
			take_repeat };
	struct text part[MASK_COUNT] = { { 0 } };
	int32_t start = *ctx;
	bool seen[MASK_COUNT], found, any;
	css_error error;
	int i;

	if (take_flag(c, vector, ctx, result, ops, MASK_COUNT, &error))
		goto out;
	do {
		memset(seen, 0, sizeof(seen));
		any = false;
		for (i = 0; i < MASK_COUNT && part[0].s != NULL; i++)
			add(&part[i], ", ");
		do {
			found = take_mask_word(vector, ctx, part, seen);
			for (i = 0; i < 4 && found == false; i++) {
				struct text t = { 0 };
				int32_t before = *ctx;

				if (seen[i] || items[i] == NULL)
					continue;
				if (items[i](c, vector, ctx, &t) == CSS_OK) {
					add(&part[i], t.s);
					seen[i] = found = true;
				} else {
					*ctx = before;
				}
				free(t.s);
				if (found && i == 1 && take_char(vector, ctx,
						'/')) {
					error = take_size(c, vector, ctx,
							&part[2]);
					if (error != CSS_OK)
						goto out;
					seen[2] = true;
				}
			}
			any |= found;
		} while (found);
		if (any == false) {
			error = CSS_INVALID;
			goto out;
		}
		if (seen[MASK_ORIGIN] && seen[MASK_CLIP] == false) {
			const char *box = strrchr(part[MASK_ORIGIN].s, ' ');

			add(&part[MASK_CLIP], box == NULL ?
					part[MASK_ORIGIN].s : box + 1);
			seen[MASK_CLIP] = true;
		}
		for (i = 0; i < MASK_COUNT; i++)
			if (seen[i] == false)
				add(&part[i], usual[i]);
	} while (take_char(vector, ctx, ','));
	for (i = 0; i < MASK_COUNT && error == CSS_OK; i++)
		error = part[i].failed ? CSS_NOMEM : put_text(c, result,
				ops[i], all_usual(part[i].s, usual[i]) ? NULL :
				part[i].s);
out:
	for (i = 0; i < MASK_COUNT; i++)
		free(part[i].s);
	if (error != CSS_OK)
		*ctx = start;
	return error;
}

/** Parse border-image-source. */
css_error css__parse_border_image_source(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	struct text t = { 0 };
	int32_t start = *ctx;
	opcode_t op = CSS_PROP_BORDER_IMAGE_SOURCE;
	css_error error;

	if (take_flag(c, vector, ctx, result, &op, 1, &error) == false) {
		error = take_image(c, vector, ctx, &t);
		if (error == CSS_OK)
			error = t.failed ? CSS_NOMEM : put_text(c, result, op,
					strcmp(t.s, "none") == 0 ? NULL : t.s);
	}
	free(t.s);
	if (error != CSS_OK)
		*ctx = start;
	return error;
}

/** Parts of a border image */
enum border_image_part {
	BORDER_IMAGE_SLICE,
	BORDER_IMAGE_WIDTH,
	BORDER_IMAGE_OUTSET,
	BORDER_IMAGE_REPEAT,
	BORDER_IMAGE_SOURCE,
	BORDER_IMAGE_COUNT
};

/** Take a number, a word or a calc() of a border image. */
static bool take_side(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	static const char *const known[] = { "fill", "auto", NULL };
	const css_token *token = peek(vector, ctx);
	const char *word = take_word(vector, ctx, known);

	if (word == NULL && (token == NULL ||
			(token->type != CSS_TOKEN_NUMBER &&
			token->type != CSS_TOKEN_DIMENSION &&
			token->type != CSS_TOKEN_PERCENTAGE)))
		return false;
	if (t->length > 0)
		add(t, " ");
	if (word != NULL) {
		add(t, word);
		return true;
	}
	add_bytes(t, lwc_string_data(token->idata),
			lwc_string_length(token->idata));
	if (token->type == CSS_TOKEN_PERCENTAGE)
		add(t, "%");
	parserutils_vector_iterate(vector, ctx);
	return true;
}

/** Parse border-image. */
css_error css__parse_border_image(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	static const opcode_t ops[BORDER_IMAGE_COUNT] = {
			CSS_PROP_BORDER_IMAGE_SLICE,
			CSS_PROP_BORDER_IMAGE_WIDTH,
			CSS_PROP_BORDER_IMAGE_OUTSET,
			CSS_PROP_BORDER_IMAGE_REPEAT,
			CSS_PROP_BORDER_IMAGE_SOURCE };
	static const char *const usual[BORDER_IMAGE_COUNT] = { "100%", "1",
			"0", "stretch", "none" };
	static const char *const repeats[] = { "stretch", "repeat", "round",
			"space", NULL };
	struct text part[BORDER_IMAGE_COUNT] = { { 0 } };
	int32_t start = *ctx;
	css_error error;
	int i;

	if (take_flag(c, vector, ctx, result, ops, BORDER_IMAGE_COUNT, &error))
		return error;
	error = CSS_OK;
	for (;;) {
		const char *word;

		if (part[BORDER_IMAGE_SLICE].s == NULL && take_side(c, vector,
				ctx, &part[BORDER_IMAGE_SLICE])) {
			while (take_side(c, vector, ctx,
					&part[BORDER_IMAGE_SLICE]))
				;
			for (i = BORDER_IMAGE_WIDTH; i <= BORDER_IMAGE_OUTSET &&
					take_char(vector, ctx, '/'); i++)
				while (take_side(c, vector, ctx, &part[i]))
					;
			if (part[i - 1].s == NULL)
				error = CSS_INVALID;
			continue;
		}
		word = part[BORDER_IMAGE_REPEAT].s != NULL ? NULL :
				take_word(vector, ctx, repeats);
		if (word != NULL) {
			add(&part[BORDER_IMAGE_REPEAT], word);
			word = take_word(vector, ctx, repeats);
			if (word != NULL) {
				add(&part[BORDER_IMAGE_REPEAT], " ");
				add(&part[BORDER_IMAGE_REPEAT], word);
			}
			continue;
		}
		if (part[BORDER_IMAGE_SOURCE].s != NULL || take_image(c,
				vector, ctx, &part[BORDER_IMAGE_SOURCE]) !=
				CSS_OK)
			break;
	}
	for (i = 0; i < BORDER_IMAGE_COUNT; i++)
		if (part[i].s != NULL)
			break;
	if (i == BORDER_IMAGE_COUNT)
		error = CSS_INVALID;
	for (i = 0; i < BORDER_IMAGE_COUNT && error == CSS_OK; i++) {
		if (part[i].s != NULL && i < BORDER_IMAGE_REPEAT)
			error = css__style_check_text(c, result, ops[i],
					part[i].s);
		else
			error = part[i].failed ? CSS_NOMEM : put_text(c,
					result, ops[i], part[i].s == NULL ||
					strcmp(part[i].s, usual[i]) == 0 ?
					NULL : part[i].s);
	}
	for (i = 0; i < BORDER_IMAGE_COUNT; i++)
		free(part[i].s);
	if (error != CSS_OK)
		*ctx = start;
	return error;
}

/** Take a colour as an item of a list. */
static css_error take_fill(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, struct text *t)
{
	return take_colour(c, vector, ctx, t) ? CSS_OK : CSS_INVALID;
}

/** Parse text-fill-color. */
css_error css__parse_text_fill_color(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_TEXT_FILL_COLOR,
			take_fill, "currentcolor");
}

/** Parse text-decoration-color. */
css_error css__parse_text_decoration_color(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_TEXT_DECORATION_COLOR,
			take_fill, "currentcolor");
}

/** Parse text-emphasis-color. */
css_error css__parse_text_emphasis_color(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	return parse_list(c, vector, ctx, result, CSS_PROP_TEXT_EMPHASIS_COLOR,
			take_fill, "currentcolor");
}
