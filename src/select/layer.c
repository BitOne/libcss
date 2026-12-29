/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 */

/** \file
 * Order of the cascade layers of a document.
 *
 * Layers with the same name are one layer, also in different sheets. Their
 * order is that of their first appearance. What is in a layer but not in one
 * of the layers inside of it comes after these.
 */

#include <stdlib.h>
#include <string.h>

#include "select/layer.h"
#include "select/mq.h"

/** Mark of the number of a layer, before it is replaced by its place */
#define FOUND 0x10000

/** A cascade layer */
struct css_layer {
	const char *name;		/**< Its own name, or NULL */
	size_t len;			/**< Length of the name */
	uint32_t parent;		/**< Layer around it */
	uint32_t order;			/**< Its place */
};

/** Find a layer by name, or add it. A layer without a name is always new. */
static uint32_t get_layer(css_layer_scan *scan, uint32_t parent,
		const char *name, size_t len)
{
	struct css_layer *grown;
	uint32_t i;

	for (i = 1; i < scan->count && len > 0; i++)
		if (scan->layers[i].parent == parent &&
				scan->layers[i].len == len &&
				memcmp(scan->layers[i].name, name, len) == 0)
			return i;
	if ((scan->count & (scan->count - 1)) == 0) {
		grown = realloc(scan->layers, (scan->count == 0 ? 1 :
				scan->count * 2) * sizeof(*grown));
		if (grown == NULL) {
			scan->error = CSS_NOMEM;
			return parent;
		}
		scan->layers = grown;
	}
	scan->layers[scan->count].name = name;
	scan->layers[scan->count].len = len;
	scan->layers[scan->count].parent = parent;
	scan->layers[scan->count].order = 0;
	return scan->count++;
}

/** Find the layers of a list of names. Returns the last one. */
static uint32_t get_layers(css_layer_scan *scan, uint32_t parent,
		lwc_string *names)
{
	const char *s = lwc_string_data(names);
	const char *e = s + lwc_string_length(names), *end;
	uint32_t layer = parent;

	if (s == e)
		return get_layer(scan, parent, NULL, 0);
	for (; s < e; s = end + 1) {
		for (end = s; end < e && *end != '.' && *end != ','; end++)
			;
		layer = get_layer(scan, layer, s, end - s);
		if (end < e && *end == ',')
			layer = parent;
	}
	return layer;
}

/**
 * Walk over rules and the sheets they import.
 *
 * \param scan   The state
 * \param rule   First rule
 * \param layer  Layer around the rules
 * \param depth  Number of groups and imports around the rules
 */
static void find_layers(css_layer_scan *scan, css_rule *rule, uint32_t layer,
		int depth)
{
	css_rule_media *group;
	css_rule_import *import;
	uint32_t inner;

	if (depth > 64)
		return;
	for (; rule != NULL; rule = rule->next) {
		if (rule->type == CSS_RULE_MEDIA) {
			group = (css_rule_media *) rule;
			if (group->media != NULL && mq__list_match(
					group->media, scan->unit_ctx,
					scan->media, scan->str) == false)
				continue;
			inner = group->layers == NULL ? layer :
					get_layers(scan, layer, group->layers);
			group->order = inner | FOUND;
			find_layers(scan, group->first_child, inner,
					depth + 1);
		} else if (rule->type == CSS_RULE_IMPORT) {
			import = (css_rule_import *) rule;
			if (import->sheet == NULL || mq__list_match(
					import->media, scan->unit_ctx,
					scan->media, scan->str) == false)
				continue;
			inner = import->layer == NULL ? layer :
					get_layers(scan, layer, import->layer);
			import->sheet->order = inner | FOUND;
			find_layers(scan, import->sheet->rule_list, inner,
					depth + 1);
		}
	}
}

/** Give the layers inside of a layer their place, and then the layer. */
static void order_layer(css_layer_scan *scan, uint32_t layer)
{
	uint32_t i;

	for (i = layer + 1; i < scan->count; i++)
		if (scan->layers[i].parent == layer)
			order_layer(scan, i);
	scan->layers[layer].order = layer == 0 ? CSS_NO_LAYER : scan->next;
	if (scan->next < CSS_NO_LAYER - 1)
		scan->next++;
}

/** Get the place of a layer from its number. */
static uint32_t get_place(const css_layer_scan *scan, uint32_t order)
{
	return (order & FOUND) != 0 ? scan->layers[order & ~FOUND].order :
			order;
}

/** Replace the numbers of the layers in rules by their places. */
static void note_layers(css_layer_scan *scan, css_rule *rule, int depth)
{
	css_rule_media *group;
	css_rule_import *import;

	if (depth > 64)
		return;
	for (; rule != NULL; rule = rule->next) {
		if (rule->type == CSS_RULE_MEDIA) {
			group = (css_rule_media *) rule;
			if ((group->order & FOUND) == 0)
				continue;
			group->order = get_place(scan, group->order);
			note_layers(scan, group->first_child, depth + 1);
		} else if (rule->type == CSS_RULE_IMPORT) {
			import = (css_rule_import *) rule;
			if (import->sheet == NULL || (import->sheet->order &
					FOUND) == 0)
				continue;
			import->sheet->order = get_place(scan,
					import->sheet->order);
			note_layers(scan, import->sheet->rule_list, depth + 1);
		}
	}
}

/* Exported function documented in layer.h */
void css__layers_find(css_layer_scan *scan, css_stylesheet *sheet)
{
	if (scan->count == 0)
		get_layer(scan, 0, NULL, 0);
	if (scan->error == CSS_OK)
		find_layers(scan, sheet->rule_list, 0, 0);
}

/* Exported function documented in layer.h */
void css__layers_order(css_layer_scan *scan)
{
	scan->next = 1;
	order_layer(scan, 0);
}

/* Exported function documented in layer.h */
void css__layers_note(css_layer_scan *scan, css_stylesheet *sheet)
{
	note_layers(scan, sheet->rule_list, 0);
}

/* Exported function documented in layer.h */
void css__layers_done(css_layer_scan *scan)
{
	free(scan->layers);
	scan->layers = NULL;
}
