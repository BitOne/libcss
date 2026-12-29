/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_select_container_h_
#define css_select_container_h_

#include "select/select.h"
#include "stylesheet.h"

/**
 * Test if the containers around an element match all \@container rules
 * around a style rule.
 *
 * \param state   Selection state with the element
 * \param rule    The style rule
 * \param pseudo  Pseudo element the rule is for
 * \return true if the rule applies
 */
bool css__container_applies(css_select_state *state, const css_rule *rule,
		css_pseudo_element pseudo);

/** What the container units of an element stand for */
typedef struct css_container_units {
	css_select_state *state;	/**< Selection state */
	css_pseudo_element pseudo;	/**< Pseudo element of the value */
	bool known;			/**< Whether the sizes are known */
	css_fixed width;		/**< Width of the container */
	css_fixed height;		/**< Height of the container */
} css_container_units;

/** Find the sizes that the container units of an element stand for. */
void css__container_sizes(css_container_units *units);

#endif
