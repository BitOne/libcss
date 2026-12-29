/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_parse_colour_h_
#define css_parse_colour_h_

#include <stdbool.h>
#include <stdint.h>

/** What a colour function gives */
enum css_colour_result {
	COLOUR_WRONG,	/**< the text is not a colour */
	COLOUR_OLD,	/**< a colour that scripts see as rgb() */
	COLOUR_NEW,	/**< a colour that scripts see as it is written */
	COLOUR_CURRENT	/**< the colour of the text, or nearly so */
};

/** Finds a colour by its name. Returns whether there is one. */
typedef bool (*css_colour_name_fn)(void *pw, const char *name, size_t length,
		uint32_t *colour);

/**
 * Read a colour.
 *
 * \param text    The colour
 * \param length  Length of the text in bytes
 * \param find    Function that knows the named colours
 * \param pw      Context for the function
 * \param colour  Updated to the colour, with the opacity in the high byte
 * \return what kind of colour it is
 */
enum css_colour_result css__read_colour(const char *text, size_t length,
		css_colour_name_fn find, void *pw, uint32_t *colour);

#endif
