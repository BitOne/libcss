/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 */

#include <stdlib.h>
#include <string.h>

#include "select/computed.h"
#include "select/matched.h"

/** Number of places for the styles of elements */
#define MATCHED 1024

/** Number of places for composed styles */
#define COMPOSED 2048

/** Styles of an element */
typedef struct matched {
	uint32_t hash;
	css_matched_key key;		/**< It holds references */
	css_select_results results;
	css_node_flags flags;
} matched;

/** Composed style */
typedef struct composition {
	css_computed_style *parent, *child, *composed;
} composition;

static matched *styles[MATCHED];
static composition composed_styles[COMPOSED];
static css_unit_ctx units;
static css_media media_used;
static bool used;

/** Hold a style that is not changed. */
static css_computed_style *hold(const css_computed_style *style)
{
	return css__computed_style_ref((css_computed_style *) style);
}

/** Add a word to a hash. */
static uint32_t mix(uint32_t hash, uint32_t word)
{
	hash = (hash ^ word) * 0x9e3779b1;
	return hash ^ hash >> 15;
}

/** Get the hash of an origin. */
static uint32_t hash_key(const css_matched_key *key)
{
	const css_matched_rule *r = key->rule, *end = r + key->n_rules;
	uint32_t hash = mix((uintptr_t) key->parent, (uintptr_t) key->name);

	hash = mix(hash, key->sides ^ key->own_layer);
	for (; r < end; r++)
		hash = mix(mix(hash, (uintptr_t) r->style), r->specificity ^
				r->pseudo << 28);
	return hash;
}

/** Tell if two origins are the same. */
static bool is_same(const css_matched_key *a, const css_matched_key *b)
{
	uint32_t i;

	if (a->ctx != b->ctx || a->parent != b->parent || a->name != b->name ||
			a->sides != b->sides ||
			a->own_layer != b->own_layer ||
			a->n_rules != b->n_rules)
		return false;
	for (i = 0; i < a->n_rules; i++)
		if (a->rule[i].style != b->rule[i].style ||
				a->rule[i].specificity !=
				b->rule[i].specificity ||
				a->rule[i].layer != b->rule[i].layer ||
				a->rule[i].origin != b->rule[i].origin ||
				a->rule[i].pseudo != b->rule[i].pseudo)
			return false;
	return true;
}

/** Free the styles of an element. */
static void drop(matched *m)
{
	int i;

	if (m == NULL)
		return;
	for (i = 0; i < CSS_PSEUDO_ELEMENT_COUNT; i++)
		if (m->results.styles[i] != NULL)
			css_computed_style_destroy(m->results.styles[i]);
	css_computed_style_destroy((css_computed_style *) m->key.parent);
	lwc_string_unref(m->key.name);
	free(m);
}

/** Free a composed style. */
static void drop_composition(composition *c)
{
	if (c->composed == NULL)
		return;
	css_computed_style_destroy(c->parent);
	css_computed_style_destroy(c->child);
	css_computed_style_destroy(c->composed);
	c->composed = NULL;
}

/* Function documented in matched.h */
void css__matched_forget(void)
{
	int i;

	if (used == false)
		return;
	used = false;
	for (i = 0; i < MATCHED; i++) {
		drop(styles[i]);
		styles[i] = NULL;
	}
	for (i = 0; i < COMPOSED; i++)
		drop_composition(&composed_styles[i]);
	if (units.root_style != NULL)
		css_computed_style_destroy(
				(css_computed_style *) units.root_style);
	memset(&units, 0, sizeof(units));
}

/* Function documented in libcss/select.h */
void css_select_forget(void)
{
	css__matched_forget();
}

/** Note the units that the styles are for. */
static void use_units(const css_unit_ctx *unit_ctx)
{
	if (used && memcmp(&units, unit_ctx, sizeof(units)) == 0)
		return;
	css__matched_forget();
	if (unit_ctx->root_style != NULL && unit_ctx->root_style->count == 0)
		return;
	units = *unit_ctx;
	hold(units.root_style);
	used = true;
}

/* Function documented in matched.h */
void css__matched_use(const css_unit_ctx *unit_ctx, const css_media *media)
{
	if (used && memcmp(&media_used, media, sizeof(*media)) != 0)
		css__matched_forget();
	use_units(unit_ctx);
	memcpy(&media_used, media, sizeof(*media));
}

/* Function documented in matched.h */
bool css__matched_find(const css_matched_key *key,
		css_select_results *results, css_node_flags *flags)
{
	uint32_t hash = hash_key(key);
	const matched *m = styles[hash % MATCHED];
	int i;

	if (m == NULL || m->hash != hash || is_same(&m->key, key) == false)
		return false;
	for (i = 0; i < CSS_PSEUDO_ELEMENT_COUNT; i++)
		results->styles[i] = css__computed_style_ref(
				m->results.styles[i]);
	*flags = m->flags;
	return true;
}

/* Function documented in matched.h */
void css__matched_keep(const css_matched_key *key,
		const css_select_results *results, css_node_flags flags)
{
	size_t size = key->n_rules * sizeof(*key->rule);
	uint32_t hash = hash_key(key);
	matched *m;
	int i;

	if (used == false)
		return;
	m = malloc(sizeof(*m) + size);
	if (m == NULL)
		return;
	m->hash = hash;
	m->key = *key;
	m->key.parent = hold(key->parent);
	m->key.name = lwc_string_ref(key->name);
	m->key.rule = memcpy(m + 1, key->rule, size);
	for (i = 0; i < CSS_PSEUDO_ELEMENT_COUNT; i++)
		m->results.styles[i] = css__computed_style_ref(
				results->styles[i]);
	m->flags = flags;
	drop(styles[hash % MATCHED]);
	styles[hash % MATCHED] = m;
}

/** Get the place of a composed style. */
static composition *find_place(const css_computed_style *parent,
		const css_computed_style *child)
{
	return &composed_styles[mix(mix(0, (uintptr_t) parent),
			(uintptr_t) child) % COMPOSED];
}

/* Function documented in matched.h */
css_computed_style *css__composed_find(const css_computed_style *parent,
		const css_computed_style *child, const css_unit_ctx *unit_ctx)
{
	composition *c = find_place(parent, child);

	use_units(unit_ctx);
	if (c->composed == NULL || c->parent != parent || c->child != child)
		return NULL;
	return css__computed_style_ref(c->composed);
}

/* Function documented in matched.h */
void css__composed_keep(const css_computed_style *parent,
		const css_computed_style *child, const css_unit_ctx *unit_ctx,
		const css_computed_style *composed)
{
	composition *c = find_place(parent, child);

	use_units(unit_ctx);
	if (used == false || parent->count == 0 || child->count == 0)
		return;
	drop_composition(c);
	c->parent = hold(parent);
	c->child = hold(child);
	c->composed = hold(composed);
}
