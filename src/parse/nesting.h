/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_parse_nesting_h_
#define css_parse_nesting_h_

#include <stdbool.h>
#include <stddef.h>

/** Text that grows */
typedef struct css_nested_text {
	char *data;			/**< The text, not terminated */
	size_t used;			/**< Bytes used */
	size_t size;			/**< Bytes allocated */
	bool failed;			/**< No memory, or too much text */
} css_nested_text;

/**
 * Add text to a text.
 *
 * \param out   The text
 * \param data  What to add
 * \param len   Length of what to add
 */
void css__nested_put(css_nested_text *out, const char *data, size_t len);

/**
 * Write a nested rule as a rule that stands alone.
 *
 * \param text        The nested rule
 * \param len         Length of the rule
 * \param parent      Selectors of the rule around it
 * \param parent_len  Length of the selectors
 * \param out         Text to add the rule to
 * \return false if it is not a rule that can be nested
 */
bool css__nested_rule(const char *text, size_t len, const char *parent,
		size_t parent_len, css_nested_text *out);

/**
 * Write the selectors of a rule in a scope for the rules in it.
 *
 * \param text  The selectors
 * \param len   Length of the selectors
 * \param out   Text to add them to
 * \return false if they can stay as they are
 */
bool css__nested_scope(const char *text, size_t len, css_nested_text *out);

#endif
