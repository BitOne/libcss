/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_select_matched_h_
#define css_select_matched_h_

#include <libcss/select.h>
#include <libcss/unit.h>

#include "stylesheet.h"
#include "select/select.h"

/**
 * What the styles of an element come from, if it has no style attribute and
 * no hints. The same origin gives the same styles.
 */
typedef struct css_matched_key {
	const css_select_ctx *ctx;
	const css_computed_style *parent;	/**< Composed style */
	lwc_string *name;			/**< Name of the element */
	uint32_t sides;				/**< Way of the text */
	uint32_t own_layer;			/**< Place of its tree */
	const css_matched_rule *rule;		/**< In the order of use */
	uint32_t n_rules;
} css_matched_key;

/**
 * Get ready to find styles. Forgets all if the units or the media changed.
 */
void css__matched_use(const css_unit_ctx *unit_ctx, const css_media *media);

/**
 * Find the styles of an earlier element with the same origin.
 *
 * \param results  Updated to the styles with references, before composition
 * \param flags    Updated to flags for the node
 * \return whether there was one
 */
bool css__matched_find(const css_matched_key *key,
		css_select_results *results, css_node_flags *flags);

/**
 * Remember the styles of an element for others with the same origin.
 */
void css__matched_keep(const css_matched_key *key,
		const css_select_results *results, css_node_flags flags);

/**
 * Find the composition of a style with that of its parent.
 *
 * \return the composed style with a reference, or NULL
 */
css_computed_style *css__composed_find(const css_computed_style *parent,
		const css_computed_style *child, const css_unit_ctx *unit_ctx);

/**
 * Remember the composition of a style with that of its parent.
 */
void css__composed_keep(const css_computed_style *parent,
		const css_computed_style *child, const css_unit_ctx *unit_ctx,
		const css_computed_style *composed);

/**
 * Forget all styles, since a rule goes away or changes.
 */
void css__matched_forget(void);

#endif
