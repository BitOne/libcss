/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_css__parse_properties_value_text_h_
#define css_css__parse_properties_value_text_h_

#include <stdbool.h>
#include <stddef.h>

#include <libcss/errors.h>
#include <libcss/properties.h>

#include <parserutils/utils/vector.h>

#include "stylesheet.h"
#include "parse/language.h"

/** Text that grows */
struct text {
	char *data;
	size_t length;
	size_t size;
	bool failed; /**< there was no memory */
};

/**
 * Add characters to the end of a text.
 *
 * \param t       Text to change
 * \param s       Characters to add
 * \param length  Number of characters
 */
void css__text_add(struct text *t, const char *s, size_t length);

/**
 * Check a value that is kept as text, and write it in its usual form.
 *
 * \param prop  Property the value is for
 * \param from  Updated to the end of the value
 * \param end   End of the text
 * \param out   Text to add the value to
 * \return true if the value is valid
 *
 * The value ends at the end of the text or at a slash.
 */
bool css__value_text(enum css_properties_e prop, const char **from,
		const char *end, struct text *out);

/**
 * Add a property that is kept as text to a style.
 *
 * \param c       Parsing context
 * \param result  Style to add to
 * \param prop    The property
 * \param value   Its value in the usual form, NULL for the initial one
 */
css_error css__style_append_text(css_language *c, css_style *result,
		enum css_properties_e prop, const char *value);

/**
 * Parse a value that is kept as text.
 *
 * \param prop    Property the value is for
 * \param vector  Vector of tokens to process
 * \param ctx     Updated to the end of the value
 * \param result  Updated to the value in its usual form
 * \return CSS_OK, CSS_INVALID or CSS_NOMEM
 */
css_error css__parse_value_text(enum css_properties_e prop,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **result);

/**
 * Read an identifier.
 *
 * \param from  Updated to the end of the identifier
 * \param end   End of the text
 * \param word  Updated to the identifier, in small letters if it is a keyword
 *              of these properties, cut at 63 bytes
 * \return true if there was one
 */
bool css__text_word(const char **from, const char *end, char word[64]);

/** Skip spaces. Returns whether the end is reached. */
bool css__text_end(const char **from, const char *end);

#endif
