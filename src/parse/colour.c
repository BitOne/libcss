/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Colour functions of CSS Color 4 and 5.
 *
 * Each colour is kept in its own colour space, because mixes and relative
 * colours need this. The result is always turned into sRGB with 8 bits for
 * each part, and what is outside of sRGB is cut off.
 *
 * The colour of the text is not known here. A mix with it gives the colour of
 * the text itself if that is at least half of the mix. Else black is used.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <libcss/properties.h>

#include "parse/colour.h"
#include "utils/utils.h"

/** Most colours in one color-mix() */
#define MAX_MIX 16

/** Deepest nesting of functions */
#define MAX_DEPTH 24

/** Colour spaces */
enum space {
	SPACE_SRGB,
	SPACE_SRGB_LINEAR,
	SPACE_P3,
	SPACE_P3_LINEAR,
	SPACE_A98,
	SPACE_PROPHOTO,
	SPACE_REC2020,
	SPACE_XYZ,
	SPACE_XYZ_D50,
	SPACE_LAB,
	SPACE_OKLAB,
	SPACE_LCH,
	SPACE_OKLCH,
	SPACE_HSL,
	SPACE_HWB
};

/** Names of the spaces, and the names of their parts in relative colours */
static const struct {
	const char *name;
	enum space space;
	const char *part[3];
} spaces[] = {
	{ "srgb", SPACE_SRGB, { "r", "g", "b" } },
	{ "srgb-linear", SPACE_SRGB_LINEAR, { "r", "g", "b" } },
	{ "display-p3", SPACE_P3, { "r", "g", "b" } },
	{ "display-p3-linear", SPACE_P3_LINEAR, { "r", "g", "b" } },
	{ "a98-rgb", SPACE_A98, { "r", "g", "b" } },
	{ "prophoto-rgb", SPACE_PROPHOTO, { "r", "g", "b" } },
	{ "rec2020", SPACE_REC2020, { "r", "g", "b" } },
	{ "xyz", SPACE_XYZ, { "x", "y", "z" } },
	{ "xyz-d65", SPACE_XYZ, { "x", "y", "z" } },
	{ "xyz-d50", SPACE_XYZ_D50, { "x", "y", "z" } },
	{ "lab", SPACE_LAB, { "l", "a", "b" } },
	{ "oklab", SPACE_OKLAB, { "l", "a", "b" } },
	{ "lch", SPACE_LCH, { "l", "c", "h" } },
	{ "oklch", SPACE_OKLCH, { "l", "c", "h" } },
	{ "hsl", SPACE_HSL, { "h", "s", "l" } },
	{ "hwb", SPACE_HWB, { "h", "w", "b" } }
};

/** A colour in one of the spaces */
struct shade {
	enum space space;
	double v[4];		/**< three parts and the opacity */
	bool none[4];		/**< the part is missing */
	bool legacy;		/**< scripts see it as rgb() */
	bool current;		/**< it comes from the colour of the text */
};

/** Text that is read */
struct reader {
	const char *p;
	const char *end;
	int depth;
	css_colour_name_fn find;
	void *pw;
	const char *const *part;	/**< names of the parts, or NULL */
	double value[4];		/**< values for these names */
};

/** What a number was written with */
enum unit {
	UNIT_NONE,
	UNIT_PLAIN,
	UNIT_PERCENT,
	UNIT_TURN
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static bool read_shade(struct reader *r, struct shade *out);

/** Go over spaces, and tell if the text ends. */
static bool at_end(struct reader *r)
{
	while (r->p < r->end && (*r->p == ' ' || *r->p == '\t' ||
			*r->p == '\n' || *r->p == '\r' || *r->p == '\f'))
		r->p++;
	return r->p == r->end;
}

/** Read one character. */
static bool take(struct reader *r, char c)
{
	if (at_end(r) || *r->p != c)
		return false;
	r->p++;
	return true;
}

/** Whether a character can be in a name. */
static bool is_name(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
			(c >= '0' && c <= '9') || c == '-' || c == '_';
}

/** Get the length of the name that comes next, 0 if there is none. */
static size_t name_length(struct reader *r)
{
	const char *p;

	if (at_end(r) || (*r->p >= '0' && *r->p <= '9'))
		return 0;
	for (p = r->p; p < r->end && is_name(*p); p++)
		;
	return p - r->p;
}

/** Read a word if it is next, but not when it is the name of a function. */
static bool take_word(struct reader *r, const char *word)
{
	size_t length = name_length(r);

	if (length == 0 || length != strlen(word) ||
			strncasecmp(r->p, word, length) != 0 ||
			(r->p + length < r->end && r->p[length] == '('))
		return false;
	r->p += length;
	return true;
}

/** Read the name of a function and its bracket if it is next. */
static bool take_function(struct reader *r, const char *name)
{
	size_t length = name_length(r);

	if (length == 0 || length != strlen(name) ||
			strncasecmp(r->p, name, length) != 0 ||
			r->p + length == r->end || r->p[length] != '(')
		return false;
	r->p += length + 1;
	return true;
}

/** Read a number and its unit. Angles become degrees. */
static enum unit read_number(struct reader *r, double *v)
{
	static const struct { const char *name; double factor; } units[] = {
		{ "deg", 1 }, { "grad", 0.9 }, { "rad", 180 / M_PI },
		{ "turn", 360 }
	};
	char text[64], *end;
	const char *p;
	size_t n = 0, i;

	if (at_end(r))
		return UNIT_NONE;
	p = r->p;
	while (p < r->end && n < sizeof(text) - 1 && ((*p >= '0' && *p <= '9') ||
			*p == '.' || ((*p == '+' || *p == '-') && (n == 0 ||
			text[n - 1] == 'e' || text[n - 1] == 'E')) || ((*p ==
			'e' || *p == 'E') && n > 0 && p + 1 < r->end &&
			(p[1] == '-' || p[1] == '+' || (p[1] >= '0' &&
			p[1] <= '9')))))
		text[n++] = *p++;
	text[n] = '\0';
	if (n == 0 || strpbrk(text, "0123456789") == NULL)
		return UNIT_NONE;
	*v = strtod(text, &end);
	if (*end != '\0')
		return UNIT_NONE;
	r->p = p;
	if (p < r->end && *p == '%') {
		r->p++;
		return UNIT_PERCENT;
	}
	n = 0;
	while (p + n < r->end && is_name(p[n]))
		n++;
	if (n == 0)
		return UNIT_PLAIN;
	for (i = 0; i < COUNT(units); i++) {
		if (strlen(units[i].name) == n && strncasecmp(p, units[i].name,
				n) == 0) {
			*v *= units[i].factor;
			r->p += n;
			return UNIT_TURN;
		}
	}
	return UNIT_NONE;
}

/**
 * Read a sum in a function like calc().
 *
 * \param r      Text
 * \param scale  What 100% stands for
 * \param v      Updated to the result
 * \return what the result is
 */
static enum unit read_sum(struct reader *r, double scale, double *v);

/** Read one value of a sum. */
static enum unit read_factor(struct reader *r, double scale, double *v)
{
	static const char *const names[] = { "calc", "min", "max", "clamp",
		"sign", "abs", "sin", "cos", "tan", "sqrt", "pow", "hypot",
		"mod", "round" };
	enum unit unit = UNIT_NONE, next;
	double a[3] = { 0, 0, 0 };
	size_t which;
	int i, count = 0;

	if (++r->depth > MAX_DEPTH)
		return UNIT_NONE;
	if (take(r, '(')) {
		unit = read_sum(r, scale, v);
		r->depth--;
		return take(r, ')') ? unit : UNIT_NONE;
	}
	for (i = 0; r->part != NULL && i < 4; i++) {
		if (take_word(r, i == 3 ? "alpha" : r->part[i])) {
			r->depth--;
			*v = r->value[i];
			return UNIT_PLAIN;
		}
	}
	if (take_word(r, "pi") || take_word(r, "e")) {
		*v = r->p[-1] == 'i' || r->p[-1] == 'I' ? M_PI : M_E;
		r->depth--;
		return UNIT_PLAIN;
	}
	for (which = 0; which < COUNT(names); which++)
		if (take_function(r, names[which]))
			break;
	if (which == COUNT(names)) {
		r->depth--;
		unit = read_number(r, v);
		if (unit == UNIT_PERCENT)
			*v = *v * scale / 100;
		return unit;
	}
	do {
		next = read_sum(r, scale, &a[min(count, 2)]);
		if (next == UNIT_NONE)
			return UNIT_NONE;
		unit = count == 0 || next != UNIT_PLAIN ? next : unit;
		if (count > 1 && which == 1)
			a[0] = fmin(a[0], a[2]);
		if (count > 1 && which == 2)
			a[0] = fmax(a[0], a[2]);
		count++;
	} while (take(r, ','));
	r->depth--;
	if (take(r, ')') == false)
		return UNIT_NONE;
	*v = a[0];
	switch (which) {
	case 1:
		*v = count > 1 ? fmin(a[0], a[1]) : a[0];
		break;
	case 2:
		*v = count > 1 ? fmax(a[0], a[1]) : a[0];
		break;
	case 3:
		*v = fmax(a[0], fmin(a[1], a[2]));
		break;
	case 4:
		*v = (a[0] > 0) - (a[0] < 0);
		break;
	case 5:
		*v = fabs(a[0]);
		break;
	case 6:
		*v = sin(unit == UNIT_TURN ? a[0] * M_PI / 180 : a[0]);
		break;
	case 7:
		*v = cos(unit == UNIT_TURN ? a[0] * M_PI / 180 : a[0]);
		break;
	case 8:
		*v = tan(unit == UNIT_TURN ? a[0] * M_PI / 180 : a[0]);
		break;
	case 9:
		*v = sqrt(a[0]);
		break;
	case 10:
		*v = pow(a[0], a[1]);
		break;
	case 11:
		*v = hypot(a[0], a[1]);
		break;
	case 12:
		*v = a[1] == 0 ? 0 : a[0] - a[1] * floor(a[0] / a[1]);
		break;
	case 13:
		*v = count > 1 && a[1] != 0 ? a[1] * floor(a[0] / a[1] + 0.5) :
				floor(a[0] + 0.5);
		break;
	}
	return which >= 6 && which <= 8 ? UNIT_PLAIN : unit;
}

/** Read a product in a function like calc(). */
static enum unit read_product(struct reader *r, double scale, double *v)
{
	enum unit unit = read_factor(r, scale, v), next;
	double other;

	while (unit != UNIT_NONE && at_end(r) == false && (*r->p == '*' ||
			*r->p == '/')) {
		bool times = *r->p++ == '*';

		next = read_factor(r, scale, &other);
		if (next == UNIT_NONE)
			return UNIT_NONE;
		*v = times ? *v * other : other == 0 ? 0 : *v / other;
		if (unit == UNIT_PLAIN)
			unit = next;
	}
	return unit;
}

/* documented above */
static enum unit read_sum(struct reader *r, double scale, double *v)
{
	enum unit unit = read_product(r, scale, v), next;
	double other;

	while (unit != UNIT_NONE && at_end(r) == false && (*r->p == '+' ||
			*r->p == '-')) {
		bool plus = *r->p++ == '+';

		next = read_product(r, scale, &other);
		if (next == UNIT_NONE)
			return UNIT_NONE;
		*v += plus ? other : -other;
		if (unit == UNIT_PLAIN)
			unit = next;
	}
	return unit;
}

/** Read a part of a colour. */
static enum unit read_part(struct reader *r, double scale, double *v,
		bool *none)
{
	*none = false;
	if (take_word(r, "none")) {
		*none = true;
		*v = 0;
		return UNIT_PLAIN;
	}
	return read_factor(r, scale, v);
}

/** Cut a number to a range. */
static double limit(double v, double low, double high)
{
	return v != v ? low : v < low ? low : v > high ? high : v;
}

/** Bring an angle between 0 and 360 degrees. */
static double turn(double v)
{
	v = fmod(v, 360);
	return v < 0 ? v + 360 : v;
}

/** Multiply a colour with a matrix. */
static void multiply(const double m[9], double v[3])
{
	double a = v[0], b = v[1], c = v[2];
	int i;

	for (i = 0; i < 3; i++)
		v[i] = m[i * 3] * a + m[i * 3 + 1] * b + m[i * 3 + 2] * c;
}

/** Multiply a colour with the inverse of a matrix. */
static void divide(const double m[9], double v[3])
{
	double inverse[9], d = 0;
	int i, k;

	for (i = 0; i < 3; i++)
		d += m[i] * (m[3 + (i + 1) % 3] * m[6 + (i + 2) % 3] -
				m[3 + (i + 2) % 3] * m[6 + (i + 1) % 3]);
	for (i = 0; i < 3; i++)
		for (k = 0; k < 3; k++)
			inverse[k * 3 + i] = (m[(i + 1) % 3 * 3 + (k + 1) % 3] *
					m[(i + 2) % 3 * 3 + (k + 2) % 3] -
					m[(i + 1) % 3 * 3 + (k + 2) % 3] *
					m[(i + 2) % 3 * 3 + (k + 1) % 3]) / d;
	multiply(inverse, v);
}

static const double srgb_matrix[9] = {
	0.41239079926595934, 0.357584339383878, 0.1804807884018343,
	0.21263900587151027, 0.715168678767756, 0.07219231536073371,
	0.01933081871559182, 0.11919477979462598, 0.9505321522496607
};
static const double p3_matrix[9] = {
	0.4865709486482162, 0.26566769316909306, 0.1982172852343625,
	0.2289745640697488, 0.6917385218365064, 0.079286914093745,
	0, 0.04511338185890264, 1.043944368900976
};
static const double a98_matrix[9] = {
	0.5766690429101305, 0.1855582379065463, 0.1882286462349947,
	0.29734497525053605, 0.6273635662554661, 0.07529145849399788,
	0.02703136138641234, 0.07068885253582723, 0.9913375368376388
};
static const double prophoto_matrix[9] = {
	0.7977666449006423, 0.13518129740053308, 0.0313477341283922,
	0.2880748288194013, 0.711835234241873, 0.00008993693872564,
	0, 0, 0.8251046025104602
};
static const double rec2020_matrix[9] = {
	0.6369580483012914, 0.14461690358620832, 0.1688809751641721,
	0.2627002120112671, 0.6779980715188708, 0.05930171646986196,
	0, 0.028072693049087428, 1.060985057710791
};
static const double d50_to_d65[9] = {
	0.955473421488075, -0.02309845494876471, 0.06325924320057072,
	-0.0283697093338637, 1.0099953980813041, 0.021041441191917323,
	0.012314014864481998, -0.020507649298898964, 1.330365926242124
};
static const double lms_matrix[9] = {
	0.8190224379967030, 0.3619062600528904, -0.1288737815209879,
	0.0329836539323885, 0.9292868615863434, 0.0361446663506424,
	0.0481771893596242, 0.2642395317527308, 0.6335478284694309
};
static const double oklab_matrix[9] = {
	0.2104542683093140, 0.7936177747023054, -0.0040720430116193,
	1.9779985324311684, -2.4285922420485799, 0.4505937096174110,
	0.0259040424655478, 0.7827717124575296, -0.8086757549230774
};
static const double white_d50[3] = { 0.3457 / 0.3585, 1,
	(1 - 0.3457 - 0.3585) / 0.3585 };

/** Apply a power that keeps the sign. */
static double power(double v, double p)
{
	return v < 0 ? -pow(-v, p) : pow(v, p);
}

/** Turn a part of an RGB space with its curve into a linear one. */
static double to_linear(enum space space, double v)
{
	double a = fabs(v);

	switch (space) {
	case SPACE_A98:
		return power(v, 563 / 256.);
	case SPACE_PROPHOTO:
		return a <= 16 / 512. ? v / 16 : power(v, 1.8);
	case SPACE_REC2020:
		return power(v, 2.4);
	default:
		return a <= 0.04045 ? v / 12.92 :
				copysign(pow((a + 0.055) / 1.055, 2.4), v);
	}
}

/** Turn a linear part of an RGB space into one with its curve. */
static double from_linear(enum space space, double v)
{
	double a = fabs(v);

	switch (space) {
	case SPACE_A98:
		return power(v, 256 / 563.);
	case SPACE_PROPHOTO:
		return a >= 1 / 512. ? power(v, 1 / 1.8) : v * 16;
	case SPACE_REC2020:
		return power(v, 1 / 2.4);
	default:
		return a > 0.0031308 ? copysign(1.055 * pow(a, 1 / 2.4) -
				0.055, v) : v * 12.92;
	}
}

/** Get one part of a colour with a hue. */
static double hue_part(double h, double s, double l, int n)
{
	double k = fmod(n + h / 30, 12), a = s * fmin(l, 1 - l);

	return l - a * fmax(-1, fmin(fmin(k - 3, 9 - k), 1));
}

/** Get the space with plain axes for a space with a hue. */
static enum space plain_space(enum space space)
{
	return space == SPACE_LCH ? SPACE_LAB : space == SPACE_OKLCH ?
			SPACE_OKLAB : space == SPACE_HSL || space ==
			SPACE_HWB ? SPACE_SRGB : space;
}

/** Turn a hue and what goes with it into plain axes. */
static void unwrap(enum space space, double v[3])
{
	double a = v[0], b = v[1], c = v[2];

	switch (space) {
	case SPACE_LCH:
	case SPACE_OKLCH:
		v[1] = b * cos(c * M_PI / 180);
		v[2] = b * sin(c * M_PI / 180);
		break;
	case SPACE_HSL:
		a = turn(a);
		v[0] = hue_part(a, b / 100, c / 100, 0);
		v[1] = hue_part(a, b / 100, c / 100, 8);
		v[2] = hue_part(a, b / 100, c / 100, 4);
		break;
	case SPACE_HWB:
		a = turn(a);
		if (b + c >= 100) {
			v[0] = v[1] = v[2] = b / (b + c);
			break;
		}
		v[0] = hue_part(a, 1, .5, 0) * (1 - (b + c) / 100) + b / 100;
		v[1] = hue_part(a, 1, .5, 8) * (1 - (b + c) / 100) + b / 100;
		v[2] = hue_part(a, 1, .5, 4) * (1 - (b + c) / 100) + b / 100;
		break;
	default:
		break;
	}
}

/** Turn plain axes into a hue and what goes with it. */
static void wrap(enum space space, double v[3], bool none[3])
{
	double r = v[0], g = v[1], b = v[2], high, low, d, h = 0, l, s;

	if (space == SPACE_LCH || space == SPACE_OKLCH) {
		v[1] = hypot(g, b);
		none[2] = v[1] <= (space == SPACE_LCH ? 0.0015 : 0.000004);
		v[2] = none[2] ? 0 : turn(atan2(b, g) * 180 / M_PI);
		return;
	}
	if (space != SPACE_HSL && space != SPACE_HWB)
		return;
	high = fmax(r, fmax(g, b));
	low = fmin(r, fmin(g, b));
	d = high - low;
	l = (high + low) / 2;
	if (d > 1e-5)
		h = high == r ? (g - b) / d + (g < b ? 6 : 0) : high == g ?
				(b - r) / d + 2 : (r - g) / d + 4;
	none[0] = d <= 1e-5;
	v[0] = h * 60;
	if (space == SPACE_HWB) {
		v[1] = low * 100;
		v[2] = (1 - high) * 100;
		return;
	}
	s = d <= 1e-5 || l == 0 || l == 1 ? 0 : (high - l) / fmin(l, 1 - l);
	if (s < 0) {
		v[0] = turn(v[0] + 180);
		s = -s;
	}
	v[1] = s * 100;
	v[2] = l * 100;
}

/** Turn a colour in a space with plain axes into XYZ. */
static void to_xyz(enum space space, double v[3])
{
	double f[3];
	int i;

	switch (space) {
	case SPACE_SRGB:
	case SPACE_P3:
	case SPACE_A98:
	case SPACE_PROPHOTO:
	case SPACE_REC2020:
		for (i = 0; i < 3; i++)
			v[i] = to_linear(space, v[i]);
		break;
	default:
		break;
	}
	switch (space) {
	case SPACE_SRGB:
	case SPACE_SRGB_LINEAR:
		multiply(srgb_matrix, v);
		break;
	case SPACE_P3:
	case SPACE_P3_LINEAR:
		multiply(p3_matrix, v);
		break;
	case SPACE_A98:
		multiply(a98_matrix, v);
		break;
	case SPACE_REC2020:
		multiply(rec2020_matrix, v);
		break;
	case SPACE_PROPHOTO:
		multiply(prophoto_matrix, v);
		multiply(d50_to_d65, v);
		break;
	case SPACE_XYZ_D50:
		multiply(d50_to_d65, v);
		break;
	case SPACE_LAB:
		f[1] = (v[0] + 16) / 116;
		f[0] = v[1] / 500 + f[1];
		f[2] = f[1] - v[2] / 200;
		for (i = 0; i < 3; i++)
			v[i] = (f[i] > 6 / 29. ? f[i] * f[i] * f[i] : (116 *
					f[i] - 16) * 27 / 24389) * white_d50[i];
		multiply(d50_to_d65, v);
		break;
	case SPACE_OKLAB:
		divide(oklab_matrix, v);
		for (i = 0; i < 3; i++)
			v[i] = v[i] * v[i] * v[i];
		divide(lms_matrix, v);
		break;
	default:
		break;
	}
}

/** Turn XYZ into a space with plain axes. */
static void from_xyz(enum space space, double v[3])
{
	double f[3];
	int i;

	switch (space) {
	case SPACE_SRGB:
	case SPACE_SRGB_LINEAR:
		divide(srgb_matrix, v);
		break;
	case SPACE_P3:
	case SPACE_P3_LINEAR:
		divide(p3_matrix, v);
		break;
	case SPACE_A98:
		divide(a98_matrix, v);
		break;
	case SPACE_REC2020:
		divide(rec2020_matrix, v);
		break;
	case SPACE_PROPHOTO:
		divide(d50_to_d65, v);
		divide(prophoto_matrix, v);
		break;
	case SPACE_XYZ_D50:
		divide(d50_to_d65, v);
		break;
	case SPACE_LAB:
		divide(d50_to_d65, v);
		for (i = 0; i < 3; i++) {
			f[i] = v[i] / white_d50[i];
			f[i] = f[i] > 216 / 24389. ? cbrt(f[i]) : (24389 /
					27. * f[i] + 16) / 116;
		}
		v[0] = 116 * f[1] - 16;
		v[1] = 500 * (f[0] - f[1]);
		v[2] = 200 * (f[1] - f[2]);
		break;
	case SPACE_OKLAB:
		multiply(lms_matrix, v);
		for (i = 0; i < 3; i++)
			v[i] = cbrt(v[i]);
		multiply(oklab_matrix, v);
		break;
	default:
		break;
	}
	switch (space) {
	case SPACE_SRGB:
	case SPACE_P3:
	case SPACE_A98:
	case SPACE_PROPHOTO:
	case SPACE_REC2020:
		for (i = 0; i < 3; i++)
			v[i] = from_linear(space, v[i]);
		break;
	default:
		break;
	}
}

/** Whether a part is an amount of colour. */
static bool is_chroma(enum space space, int i)
{
	return i == 1 && (space == SPACE_LCH || space == SPACE_OKLCH ||
			space == SPACE_HSL);
}

/** Get which part is the hue, or -1. */
static int hue_of(enum space space)
{
	return space == SPACE_LCH || space == SPACE_OKLCH ? 2 :
			space == SPACE_HSL || space == SPACE_HWB ? 0 : -1;
}

/** Turn a colour into another space. */
static void convert(struct shade *s, enum space space)
{
	enum space from = s->space, a = plain_space(from);
	enum space b = plain_space(space);
	bool hue = hue_of(from) >= 0 && s->none[hue_of(from)];
	bool chroma = hue_of(from) >= 0 && is_chroma(from, 1) && s->none[1];
	bool light = (from == SPACE_LAB || from == SPACE_LCH || from ==
			SPACE_OKLAB || from == SPACE_OKLCH) && s->none[0];
	int i;

	if (from == space)
		return;
	unwrap(from, s->v);
	if (a != b) {
		to_xyz(a, s->v);
		from_xyz(b, s->v);
	}
	for (i = 0; i < 3; i++)
		s->none[i] = false;
	wrap(space, s->v, s->none);
	if (hue_of(space) >= 0 && hue)
		s->none[hue_of(space)] = true;
	if (is_chroma(space, 1) && chroma)
		s->none[1] = true;
	if (light && (b == SPACE_LAB || b == SPACE_OKLAB))
		s->none[0] = true;
	s->space = space;
}

/** Read what comes after the parts: an opacity and the bracket. */
static bool read_opacity(struct reader *r, struct shade *s, bool commas)
{
	if (commas ? take(r, ',') : take(r, '/')) {
		if (read_part(r, 1, &s->v[3], &s->none[3]) == UNIT_NONE ||
				(commas && s->none[3]))
			return false;
		s->v[3] = limit(s->v[3], 0, 1);
	}
	return take(r, ')');
}

/**
 * Read the start of a relative colour, and set the names of its parts.
 *
 * \param r      Text, updated
 * \param s       Colour with its space, gets the opacity of the other one
 * \param rgb     Whether the parts go from 0 to 255
 * \param origin  The other colour
 */
static void read_origin(struct reader *r, struct shade *s, bool rgb,
		const struct shade *origin)
{
	struct shade o = *origin;
	size_t i;

	convert(&o, s->space);
	for (i = 0; i < COUNT(spaces) && spaces[i].space != s->space; i++)
		;
	r->part = spaces[i].part;
	for (i = 0; i < 4; i++)
		r->value[i] = o.none[i] ? 0 : o.v[i];
	if (rgb)
		for (i = 0; i < 3; i++)
			r->value[i] *= 255;
	s->v[3] = o.v[3];
	s->none[3] = o.none[3];
	s->current = o.current;
	s->legacy = false;
}

/** Read the parts of a function that is not color(). */
static bool read_parts(struct reader *r, struct shade *s, bool rgb)
{
	static const double scales[][3] = {
		[SPACE_LAB] = { 100, 125, 125 },
		[SPACE_OKLAB] = { 1, 0.4, 0.4 },
		[SPACE_LCH] = { 100, 150, 360 },
		[SPACE_OKLCH] = { 1, 0.4, 360 },
		[SPACE_HSL] = { 360, 100, 100 },
		[SPACE_HWB] = { 360, 100, 100 }
	};
	enum unit unit[3];
	struct shade origin;
	bool commas = false, relative = false;
	int i, hue = hue_of(s->space);

	if (take_word(r, "from")) {
		if (read_shade(r, &origin) == false)
			return false;
		relative = true;
		read_origin(r, s, rgb, &origin);
	}
	for (i = 0; i < 3; i++) {
		if (i == 1 && relative == false && s->legacy && s->space !=
				SPACE_HWB)
			commas = take(r, ',');
		else if (i > 0 && commas && take(r, ',') == false)
			return false;
		unit[i] = read_part(r, rgb ? 255 : scales[s->space][i],
				&s->v[i], &s->none[i]);
		if (unit[i] == UNIT_NONE || (unit[i] == UNIT_TURN && i != hue) ||
				(unit[i] == UNIT_PERCENT && i == hue))
			return false;
		if (commas && (s->none[i] || (rgb && unit[i] != unit[0]) ||
				(rgb == false && i > 0 && unit[i] !=
				UNIT_PERCENT)))
			return false;
	}
	if (commas && s->none[0])
		return false;
	if (rgb) {
		for (i = 0; i < 3; i++)
			s->v[i] = (relative ? s->v[i] : limit(s->v[i], 0,
					255)) / 255;
	} else if (s->space == SPACE_HSL || s->space == SPACE_HWB) {
		s->v[1] = fmax(s->v[1], 0);
		if (s->space == SPACE_HWB)
			s->v[2] = fmax(s->v[2], 0);
	} else {
		s->v[0] = limit(s->v[0], 0, scales[s->space][0]);
		if (hue >= 0)
			s->v[1] = fmax(s->v[1], 0);
	}
	return read_opacity(r, s, commas);
}

/** Read the color() function. */
static bool read_color(struct reader *r, struct shade *s)
{
	struct shade origin;
	bool relative = false;
	size_t i;

	if (take_word(r, "from")) {
		if (read_shade(r, &origin) == false)
			return false;
		relative = true;
	}
	for (i = 0; i < 10; i++)
		if (take_word(r, spaces[i].name))
			break;
	if (i == 10)
		return false;
	s->space = spaces[i].space;
	if (relative)
		read_origin(r, s, false, &origin);
	for (i = 0; i < 3; i++) {
		enum unit unit = read_part(r, 1, &s->v[i], &s->none[i]);

		if (unit == UNIT_NONE || unit == UNIT_TURN)
			return false;
	}
	return read_opacity(r, s, false);
}

/** Get the hue between two hues. */
static double mix_hue(double a, double b, double k, char way)
{
	double d = b - a;

	switch (way) {
	case 'l':
		if (d > 0 && d < 180)
			a += 360;
		else if (d > -180 && d <= 0)
			b += 360;
		break;
	case 'i':
		if (b < a)
			b += 360;
		break;
	case 'd':
		if (a < b)
			a += 360;
		break;
	default:
		if (d > 180)
			a += 360;
		else if (d < -180)
			b += 360;
		break;
	}
	return a + (b - a) * k;
}

/** Mix a colour into another one, k is the part of the second. */
static void mix(struct shade *a, struct shade *b, double k, char way)
{
	int i, hue = hue_of(a->space);
	double alpha;

	for (i = 0; i < 4; i++) {
		if (a->none[i])
			a->v[i] = b->v[i];
		else if (b->none[i])
			b->v[i] = a->v[i];
		a->none[i] &= b->none[i];
	}
	if (a->none[3])
		a->v[3] = b->v[3] = 1;
	alpha = a->v[3] * (1 - k) + b->v[3] * k;
	for (i = 0; i < 3; i++)
		a->v[i] = i == hue ? turn(mix_hue(turn(a->v[i]), turn(b->v[i]),
				k, way)) : alpha == 0 ? a->v[i] * (1 - k) +
				b->v[i] * k : (a->v[i] * a->v[3] * (1 - k) +
				b->v[i] * b->v[3] * k) / alpha;
	a->v[3] = alpha;
}

/** Read a percentage of color-mix(). */
static bool read_share(struct reader *r, double *share)
{
	const char *start = r->p;
	enum unit unit;

	r->part = NULL;
	unit = read_factor(r, 100, share);
	if (unit == UNIT_PERCENT && *share >= 0 && *share <= 100)
		return true;
	r->p = start;
	return false;
}

/** Read the color-mix() function. */
static bool read_mix(struct reader *r, struct shade *s)
{
	enum space space = SPACE_OKLAB;
	struct shade shade[MAX_MIX];
	double share[MAX_MIX], sum = 0, done = 0, current = 0, factor = 1;
	bool known[MAX_MIX];
	int i, count = 0, unknown = 0;
	size_t n;
	char way = 's';

	if (take_word(r, "in")) {
		for (n = 0; n < COUNT(spaces); n++)
			if (take_word(r, spaces[n].name))
				break;
		if (n == COUNT(spaces))
			return false;
		space = spaces[n].space;
		if (take_word(r, "longer"))
			way = 'l';
		else if (take_word(r, "increasing"))
			way = 'i';
		else if (take_word(r, "decreasing"))
			way = 'd';
		else if (take_word(r, "shorter"))
			way = 'S';
		if (way != 's' && (hue_of(space) < 0 || take_word(r, "hue") ==
				false))
			return false;
		if (take(r, ',') == false)
			return false;
	}
	do {
		if (count == MAX_MIX)
			return false;
		known[count] = read_share(r, &share[count]);
		if (read_shade(r, &shade[count]) == false)
			return false;
		if (known[count] == false)
			known[count] = read_share(r, &share[count]);
		if (known[count])
			sum += share[count];
		else
			unknown++;
		count++;
	} while (take(r, ','));
	if (take(r, ')') == false)
		return false;
	for (i = 0; i < count; i++)
		if (known[i] == false)
			share[i] = fmax(0, 100 - sum) / unknown;
	if (unknown > 0)
		sum = fmax(sum, 100);
	if (sum <= 0)
		return false;
	if (sum < 100)
		factor = sum / 100;
	for (i = 0; i < count; i++) {
		if (shade[i].current)
			current += share[i] / sum;
		convert(&shade[i], space);
		done += share[i];
		if (i == 0)
			*s = shade[0];
		else if (done > 0)
			mix(s, &shade[i], share[i] / done, way);
	}
	s->v[3] *= factor;
	s->legacy = false;
	s->current = current * factor >= 0.5;
	return true;
}

/** Get how bright a colour is. */
static double brightness(struct shade s)
{
	convert(&s, SPACE_XYZ);
	return s.v[1];
}

/** Set a colour from 8 bits for each part. */
static void set_bytes(struct shade *s, uint32_t colour)
{
	s->space = SPACE_SRGB;
	s->v[0] = (colour >> 16 & 255) / 255.;
	s->v[1] = (colour >> 8 & 255) / 255.;
	s->v[2] = (colour & 255) / 255.;
	s->v[3] = (colour >> 24) / 255.;
	s->legacy = true;
}

/** Read a colour with a hash. */
static bool read_hash(struct reader *r, struct shade *s)
{
	uint32_t v = 0xff000000, d[8];
	int n = 0;

	for (; r->p < r->end && is_name(*r->p); r->p++, n++) {
		char c = *r->p | 32;

		if (n == 8 || !((c >= 'a' && c <= 'f') || (*r->p >= '0' &&
				*r->p <= '9')))
			return false;
		d[n] = c >= 'a' ? c - 'a' + 10 : *r->p - '0';
	}
	if (n == 3 || n == 4)
		v = (n == 4 ? d[3] * 17 : 255u) << 24 | d[0] * 17 << 16 |
				d[1] * 17 << 8 | d[2] * 17;
	else if (n == 6 || n == 8)
		v = (n == 8 ? d[6] << 4 | d[7] : 255u) << 24 | d[0] << 20 |
				d[1] << 16 | d[2] << 12 | d[3] << 8 |
				d[4] << 4 | d[5];
	else
		return false;
	set_bytes(s, v);
	return true;
}

/** Read a colour of any kind. */
static bool read_shade(struct reader *r, struct shade *s)
{
	const char *const *part = r->part;
	double value[4];
	struct shade other;
	size_t length;
	uint32_t colour;
	bool ok = false;

	memset(s, 0, sizeof(*s));
	s->v[3] = 1;
	if (++r->depth > MAX_DEPTH)
		return false;
	memcpy(value, r->value, sizeof(value));
	r->part = NULL;
	if (take(r, '#')) {
		ok = read_hash(r, s);
	} else if (take_word(r, "currentcolor")) {
		s->current = ok = true;
	} else if (take_word(r, "transparent")) {
		s->legacy = ok = true;
		s->v[3] = 0;
	} else if (take_function(r, "rgb") || take_function(r, "rgba")) {
		s->legacy = true;
		ok = read_parts(r, s, true);
	} else if (take_function(r, "hsl") || take_function(r, "hsla")) {
		s->legacy = true;
		s->space = SPACE_HSL;
		ok = read_parts(r, s, false);
	} else if (take_function(r, "hwb")) {
		s->legacy = true;
		s->space = SPACE_HWB;
		ok = read_parts(r, s, false);
	} else if (take_function(r, "lab")) {
		s->space = SPACE_LAB;
		ok = read_parts(r, s, false);
	} else if (take_function(r, "oklab")) {
		s->space = SPACE_OKLAB;
		ok = read_parts(r, s, false);
	} else if (take_function(r, "lch")) {
		s->space = SPACE_LCH;
		ok = read_parts(r, s, false);
	} else if (take_function(r, "oklch")) {
		s->space = SPACE_OKLCH;
		ok = read_parts(r, s, false);
	} else if (take_function(r, "color")) {
		ok = read_color(r, s);
	} else if (take_function(r, "color-mix")) {
		ok = read_mix(r, s);
	} else if (take_function(r, "light-dark")) {
		ok = read_shade(r, s) && take(r, ',') &&
				read_shade(r, &other) && take(r, ')');
	} else if (take_function(r, "contrast-color")) {
		ok = read_shade(r, &other) && take(r, ')');
		if (ok)
			set_bytes(s, brightness(other) > 0.179 ? 0xff000000 :
					0xffffffff);
	} else {
		length = name_length(r);
		if (length > 0 && (r->p + length == r->end || r->p[length] !=
				'(') && r->find(r->pw, r->p, length,
				&colour)) {
			r->p += length;
			set_bytes(s, colour);
			ok = true;
		}
	}
	r->part = part;
	memcpy(r->value, value, sizeof(value));
	r->depth--;
	return ok;
}

/* exported function documented in parse/colour.h */
enum css_colour_result css__read_colour(const char *text, size_t length,
		css_colour_name_fn find, void *pw, uint32_t *colour)
{
	struct reader r = { .p = text, .end = text + length, .find = find,
			.pw = pw };
	struct shade s;
	uint32_t v = 0;
	bool legacy;
	int i;

	if (read_shade(&r, &s) == false || at_end(&r) == false)
		return COLOUR_WRONG;
	*colour = 0;
	if (s.current && s.v[3] >= 0.5)
		return COLOUR_CURRENT;
	legacy = s.legacy;
	if ((plain_space(s.space) == SPACE_LAB && s.v[0] >= 100) ||
			(plain_space(s.space) == SPACE_OKLAB && s.v[0] >= 1))
		s.v[1] = s.v[2] = 0;
	convert(&s, SPACE_SRGB);
	for (i = 0; i < 4; i++)
		v = v << 8 | (uint32_t) (limit(s.v[(i + 3) & 3], 0, 1) * 255 +
				0.5 + 1e-7);
	*colour = v;
	return legacy ? COLOUR_OLD : COLOUR_NEW;
}

/* exported function documented in libcss/properties.h */
uint32_t css_mix_colours(const char *space, uint32_t a, uint32_t b, double part)
{
	char s[128];
	uint32_t out = a;
	int n = snprintf(s, sizeof(s), "color-mix(in %s, #%06x%02x %.4f%%, "
			"#%06x%02x)", space, (unsigned) a & 0xffffff,
			(unsigned) a >> 24, (1 - part) * 100,
			(unsigned) b & 0xffffff, (unsigned) b >> 24);

	if (n > 0 && n < (int) sizeof(s))
		css__read_colour(s, n, NULL, NULL, &out);
	return out;
}
