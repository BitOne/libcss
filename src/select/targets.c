/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

/** \file
 * Find the elements whose style can depend on a change.
 *
 * The last part of a selector names a class, an id, an element or an attribute
 * of the elements it can match. A new style sheet can only change the styles of
 * elements with one of these names. When an element gets another class, only
 * the selectors that have this class before their last part can change what is
 * inside the element, and again only elements with the names in the last part.
 *
 * If the last part has no name, the names come from a part before it, and all in
 * the elements with one of these names can change.
 *
 * The answer may hold too many elements, but never too few.
 */

#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <libcss/select.h>

#include "stylesheet.h"
#include "select/bloom.h"
#include "select/hash.h"
#include "select/select.h"
#include "select/targets.h"
#include "utils/utils.h"

/** Kinds of names. */
enum {
	NAME_ALL = 1, NAME_ROOT, NAME_CLASS, NAME_ID, NAME_ELEMENT,
	NAME_ATTRIBUTE, NAME_KINDS
};

/** Added to a kind if all in the element can change, not the element. */
#define INSIDE 8

/** Added to a kind if the children of the element can change. */
#define CHILD 16

/** Number of filters for a name from which these are given up. */
#define MANY_FILTERS 16

/** Names that have to be around an element. */
struct filter {
	css_bloom bloom[CSS_BLOOM_SIZE];
	uint32_t next; /**< number of the next one for the name, or 0 */
};

struct target {
	const lwc_string *name; /**< without case, NULL if the kind has none */
	uint32_t kind; /**< 0 for a free place */
	uint32_t filters; /**< number of the first filter, or 0 for none */
};

struct css_select_targets {
	struct target *places; /**< hash table */
	uint32_t size; /**< number of places, a power of two */
	uint32_t count; /**< number of used places */
	uint32_t kinds; /**< a bit for each kind in the table */
	struct filter *filters; /**< all filters, counted from 1 */
	uint32_t filter_count;
	bool keyframes; /**< a sheet has \@keyframes rules */
	bool failed; /**< there was no memory */
};

/** A name before the last part of some selectors. */
struct mention {
	struct mention *next; /**< in the same place of the table */
	const lwc_string *name; /**< without case */
	uint32_t kind; /**< NAME_CLASS, NAME_ID or NAME_ATTRIBUTE */
	uint32_t test; /**< type of the detail for an attribute, else 0 */
	lwc_string *value; /**< what the test compares with, or NULL */
	bool beside; /**< siblings of the element can depend on it */
	css_select_targets targets; /**< last parts of these selectors */
};

#define INDEX_SIZE 512

struct css_name_index {
	struct mention *places[INDEX_SIZE];
	css_select_targets siblings; /**< last parts of selectors that depend
				      * on siblings before the last part */
	bool failed; /**< it does not tell all */
};

/** What to do with the names of a selector. */
struct visit {
	struct css_name_index *index;
	const css_selector *whole; /**< the selector with its last part */
	bool has; /**< it is in the list of a :has() */
	bool beside; /**< siblings can depend on all names in it */
};

/** Get the form of a name that is the same for all cases, or NULL. */
static const lwc_string *plain(lwc_string *name)
{
	if (name->insensitive == NULL &&
			lwc__intern_caseless_string(name) != lwc_error_ok)
		return NULL;
	return name->insensitive;
}

/** Find the place of a name in a table that has free places. */
static struct target *find_place(const css_select_targets *t,
		const lwc_string *name, uint32_t kind)
{
	uint32_t i = (name != NULL ? lwc_string_hash_value(
			(lwc_string *)name) : 0) * 7 + kind;

	for (;; i++) {
		struct target *place = &t->places[i & (t->size - 1)];

		if (place->kind == 0 || (place->kind == kind &&
				place->name == name))
			return place;
	}
}

/** Make a table larger. */
static bool grow(css_select_targets *t)
{
	css_select_targets larger = *t;
	uint32_t i;

	larger.size = t->size == 0 ? 2 : t->size * 2;
	larger.places = calloc(larger.size, sizeof(*larger.places));
	if (larger.places == NULL)
		return false;
	for (i = 0; i < t->size; i++)
		if (t->places[i].kind != 0)
			*find_place(&larger, t->places[i].name,
					t->places[i].kind) = t->places[i];
	free(t->places);
	*t = larger;
	return true;
}

/** Add a filter to a place that has some or is new. */
static void add_filter(css_select_targets *t, struct target *place, bool new,
		const css_bloom *bloom)
{
	struct filter *all;
	uint32_t i, count = 0;

	if (new == false && place->filters == 0)
		return;
	for (i = place->filters; i != 0; i = t->filters[i - 1].next) {
		if (css_bloom_in_bloom(t->filters[i - 1].bloom, bloom))
			return;
		count++;
	}
	if (count >= MANY_FILTERS) {
		place->filters = 0;
		return;
	}
	if ((t->filter_count & (t->filter_count - 1)) == 0) {
		all = realloc(t->filters, (t->filter_count == 0 ? 1 :
				t->filter_count * 2) * sizeof(*all));
		if (all == NULL) {
			t->failed = true;
			return;
		}
		t->filters = all;
	}
	memcpy(t->filters[t->filter_count].bloom, bloom,
			sizeof(t->filters->bloom));
	t->filters[t->filter_count].next = place->filters;
	place->filters = ++t->filter_count;
}

/**
 * Add a name to a table.
 *
 * \param t      the table
 * \param name   the name, NULL if the kind has none
 * \param kind   kind of name
 * \param bloom  names that have to be around the element, or NULL
 */
static void add(css_select_targets *t, const lwc_string *name, uint32_t kind,
		const css_bloom *bloom)
{
	struct target *place;
	bool new;

	if (kind == (NAME_ROOT | INSIDE) || kind == (NAME_ROOT | CHILD))
		kind = NAME_ALL;
	if (name == NULL && kind > NAME_ROOT)
		t->failed = true;
	if (t->failed || (t->count * 2 >= t->size && grow(t) == false)) {
		t->failed = true;
		return;
	}
	place = find_place(t, name, kind);
	new = place->kind == 0;
	if (new) {
		place->name = name;
		place->kind = kind;
		t->count++;
		t->kinds |= 1u << kind;
	}
	if (bloom == NULL)
		place->filters = 0;
	else
		add_filter(t, place, new, bloom);
}

/** Add all names of a table to another one. */
static void add_all(css_select_targets *t, const css_select_targets *from)
{
	uint32_t i, j;

	t->failed |= from->failed;
	for (i = 0; i < from->size; i++) {
		const struct target *place = &from->places[i];

		if (place->kind != 0 && place->filters == 0)
			add(t, place->name, place->kind, NULL);
		for (j = place->filters; j != 0; j = from->filters[j - 1].next)
			add(t, place->name, place->kind,
					from->filters[j - 1].bloom);
	}
}

/** Tell if a detail tests an attribute. */
static bool is_attribute(const css_selector_detail *d)
{
	return d->type >= CSS_SELECTOR_ATTRIBUTE &&
			d->type <= CSS_SELECTOR_ATTRIBUTE_SUBSTRING;
}

/** Tell if a name is a certain text. */
static bool is_text(lwc_string *name, const char *text)
{
	return lwc_string_length(name) == strlen(text) && memcmp(
			lwc_string_data(name), text, strlen(text)) == 0;
}

/** Get the kind of name that a detail asks for, 0 if it does not help. Smaller
 * numbers leave out more elements. */
static uint32_t kind_of(const css_selector_detail *d)
{
	if (d->negate)
		return 0;
	switch (d->type) {
	case CSS_SELECTOR_ID:
		return NAME_ID;
	case CSS_SELECTOR_CLASS:
		return NAME_CLASS;
	case CSS_SELECTOR_PSEUDO_CLASS:
		return is_text(d->qname.name, "root") ? NAME_ROOT : 0;
	case CSS_SELECTOR_ELEMENT:
		return is_text(d->qname.name, "*") ? 0 : NAME_ELEMENT;
	default:
		return is_attribute(d) ? NAME_ATTRIBUTE : 0;
	}
}

/** Tell if the last part of a selector has a name, or all in a list of it. */
static bool is_named(const css_selector *s)
{
	const css_selector_detail *d = &s->data;
	uint32_t i;

	for (;; d++) {
		if (kind_of(d) != 0)
			return true;
		if (d->type == CSS_SELECTOR_MATCHES && d->negate == 0 &&
				d->value_type ==
				CSS_SELECTOR_DETAIL_VALUE_LIST) {
			for (i = 0; i < d->value.list->count; i++)
				if (is_named(d->value.list->items[i]) == false)
					break;
			if (i == d->value.list->count)
				return true;
		}
		if (d->next == 0)
			return false;
	}
}

/**
 * Add a name of one part of a selector, or all of a list in it.
 *
 * \param t       the table
 * \param s       the selector from this part on
 * \param inside  INSIDE if the last part is in this one, CHILD if it is a
 *                child of it, else 0
 * \return false if the part has no name
 */
static bool add_part(css_select_targets *t, const css_selector *s,
		uint32_t inside)
{
	static const uint8_t rank[NAME_KINDS] = {
		[NAME_ROOT] = 6, [NAME_ID] = 5, [NAME_CLASS] = 4, [NAME_ATTRIBUTE] = 2,
		[NAME_ELEMENT] = 1
	};
	const css_selector_detail *d = &s->data, *best = NULL, *list = NULL;
	uint32_t kind, best_kind = 0, i;
	css_bloom bloom[CSS_BLOOM_SIZE];

	for (;; d++) {
		kind = kind_of(d);
		if (rank[kind] > rank[best_kind]) {
			best = d;
			best_kind = kind;
		}
		if (d->type == CSS_SELECTOR_MATCHES && d->negate == 0 &&
				d->value_type == CSS_SELECTOR_DETAIL_VALUE_LIST)
			list = d;
		if (d->next == 0)
			break;
	}
	if (list != NULL && rank[best_kind] < rank[NAME_CLASS]) {
		for (i = 0; i < list->value.list->count; i++)
			if (is_named(list->value.list->items[i]) == false)
				break;
		if (i == list->value.list->count) {
			while (i-- > 0)
				add_part(t, list->value.list->items[i],
						inside);
			return true;
		}
	}
	if (best == NULL)
		return false;
	css__chain_bloom_generate(s, bloom);
	add(t, best_kind == NAME_ROOT ? NULL : plain(best->qname.name),
			best_kind | inside, bloom);
	return true;
}

/** Add the elements that a selector can match. */
static void add_last(css_select_targets *t, const css_selector *s)
{
	uint32_t inside = 0, step;

	while (add_part(t, s, inside) == false) {
		do {
			step = s->data.comb == CSS_COMBINATOR_ANCESTOR ?
					INSIDE : s->data.comb ==
					CSS_COMBINATOR_PARENT ? CHILD : 0;
			s = s->combinator;
		} while (s != NULL && step == 0);
		if (s == NULL) {
			add(t, NULL, NAME_ALL, NULL);
			return;
		}
		inside = inside == 0 ? step : INSIDE;
	}
}

/** Tell if two parts of texts are the same. */
static bool same_part(const char *a, const char *b, size_t n, bool fold)
{
	return fold ? strncasecmp(a, b, n) == 0 : memcmp(a, b, n) == 0;
}

/** Tell if a value of an attribute is what a selector asks for. */
static bool fits(const struct mention *m, const char *text, bool fold)
{
	const char *want;
	size_t length, n, at;

	if (text == NULL || m->test == CSS_SELECTOR_ATTRIBUTE)
		return text != NULL;
	want = lwc_string_data(m->value);
	n = lwc_string_length(m->value);
	length = strlen(text);
	if (length < n)
		return false;
	switch (m->test) {
	case CSS_SELECTOR_ATTRIBUTE_EQUAL:
		return length == n && same_part(text, want, n, fold);
	case CSS_SELECTOR_ATTRIBUTE_DASHMATCH:
		return same_part(text, want, n, fold) && (length == n ||
				text[n] == '-');
	case CSS_SELECTOR_ATTRIBUTE_PREFIX:
		return same_part(text, want, n, fold);
	case CSS_SELECTOR_ATTRIBUTE_SUFFIX:
		return same_part(text + length - n, want, n, fold);
	default:
		for (at = 0; at + n <= length; at++)
			if (same_part(text + at, want, n, fold))
				return true;
		return false;
	}
}

/** Tell if a new value of an attribute can change the answer of a selector. */
static bool differs(const struct mention *m, const char *old, const char *now)
{
	return m->test == CSS_SELECTOR_ATTRIBUTE_INCLUDES ||
			fits(m, old, false) != fits(m, now, false) ||
			fits(m, old, true) != fits(m, now, true);
}

/** Note a name that is before the last part of a selector. A selector of NULL
 * stands for all elements. Beside tells if siblings can depend on it. */
static void note(struct css_name_index *index, const css_selector_detail *d,
		uint32_t kind, const css_selector *whole, bool beside)
{
	const lwc_string *key = plain(d->qname.name);
	uint32_t test = kind == NAME_ATTRIBUTE ? d->type : 0;
	lwc_string *value = kind == NAME_ATTRIBUTE &&
			d->type != CSS_SELECTOR_ATTRIBUTE ? d->value.string :
			NULL;
	struct mention *m, **place;

	if (key == NULL) {
		index->failed = true;
		return;
	}
	place = &index->places[lwc_string_hash_value((lwc_string *)key) %
			INDEX_SIZE];
	for (m = *place; m != NULL; m = m->next)
		if (m->name == key && m->kind == kind && m->test == test &&
				m->value == value)
			break;
	if (m == NULL) {
		m = calloc(1, sizeof(*m));
		if (m == NULL) {
			index->failed = true;
			return;
		}
		m->name = key;
		m->kind = kind;
		m->test = test;
		m->value = value;
		m->next = *place;
		*place = m;
	}
	m->beside |= beside;
	if (whole == NULL)
		add(&m->targets, NULL, NAME_ALL, NULL);
	else
		add_last(&m->targets, whole);
}

/** Tell if a detail depends on the place of an element among its siblings. */
static bool is_structural(const css_selector_detail *d)
{
	static const char *const starts[] = {
		"first-", "last-", "only-", "nth-"
	};
	const char *name = lwc_string_data(d->qname.name);
	uint32_t i;

	for (i = 0; d->type == CSS_SELECTOR_PSEUDO_CLASS &&
			i < sizeof(starts) / sizeof(*starts); i++)
		if (strncmp(name, starts[i], strlen(starts[i])) == 0)
			return true;
	return false;
}

/** Note that a selector depends on siblings before its last part. */
static void note_siblings(const struct visit *v)
{
	if (v->has)
		return;
	if (v->whole == NULL)
		add(&v->index->siblings, NULL, NAME_ALL, NULL);
	else
		add_last(&v->index->siblings, v->whole);
}

/**
 * Note the names in a selector.
 *
 * \param v     the index and the whole selector, NULL if any element can depend
 * \param s     the selector or one in a list of it
 * \param last  it is in the last part, which only the element itself matches
 */
static void visit(const struct visit *v, const css_selector *s, bool last)
{
	const struct visit any = {
		.index = v->index, .has = true, .beside = true
	};
	struct visit inner = *v;
	bool beside = v->beside;
	const css_selector_detail *d;
	uint32_t i;

	for (; s != NULL; s = s->combinator, last = false) {
		if (last == false && (s->data.comb == CSS_COMBINATOR_SIBLING ||
				s->data.comb ==
				CSS_COMBINATOR_GENERIC_SIBLING))
			note_siblings(v);
		for (d = &s->data;; d++) {
			if (last == false && is_structural(d))
				note_siblings(v);
			if (d->value_type == CSS_SELECTOR_DETAIL_VALUE_LIST &&
					d->value.list != NULL) {
				bool has = d->type == CSS_SELECTOR_HAS;
				bool of = is_structural(d);

				inner.beside = beside || of;
				for (i = 0; i < d->value.list->count; i++)
					visit(has ? &any : &inner,
						d->value.list->items[i],
						last && has == false &&
						of == false);
			} else if (last == false && d->type ==
					CSS_SELECTOR_CLASS) {
				note(v->index, d, NAME_CLASS, v->whole,
						beside);
			} else if (last == false && d->type ==
					CSS_SELECTOR_ID) {
				note(v->index, d, NAME_ID, v->whole, beside);
			} else if (last == false && is_attribute(d)) {
				note(v->index, d, NAME_ATTRIBUTE, v->whole,
						beside);
			}
			if (d->next == 0)
				break;
		}
		beside |= s->data.comb == CSS_COMBINATOR_SIBLING ||
				s->data.comb == CSS_COMBINATOR_GENERIC_SIBLING;
	}
}

/** Note the names in the limits of a scope. */
static void visit_scope(struct css_name_index *index,
		const css_selector_list *list)
{
	const struct visit any = {
		.index = index, .whole = NULL, .beside = true
	};
	uint32_t i;

	for (i = 0; list != NULL && i < list->count; i++)
		visit(&any, list->items[i], false);
}

/** Note the names in the selectors of a list of rules. */
static void visit_rules(struct css_name_index *index, const css_rule *rule)
{
	uint32_t i;

	for (; rule != NULL; rule = rule->next) {
		if (rule->type == CSS_RULE_MEDIA) {
			const css_rule_media *m = (const css_rule_media *)rule;

			if (m->scope != NULL) {
				visit_scope(index, m->scope->start);
				visit_scope(index, m->scope->end);
			}
			visit_rules(index, m->first_child);
		} else if (rule->type == CSS_RULE_SELECTOR) {
			const css_rule_selector *r =
					(const css_rule_selector *)rule;

			for (i = 0; i < rule->items; i++) {
				struct visit v = {
					.index = index,
					.whole = r->selectors[i]
				};

				visit(&v, r->selectors[i], true);
			}
		}
	}
}

/** Add the last parts of the selectors in a list of rules. Returns false if
 * there is a rule that can change more than the elements that match. */
static bool add_rules(css_select_targets *t, const css_rule *rule)
{
	uint32_t i;

	for (; rule != NULL; rule = rule->next) {
		if (rule->type == CSS_RULE_MEDIA) {
			const css_rule_media *m = (const css_rule_media *)rule;

			if (m->layers != NULL || m->container != NULL ||
					m->scope != NULL ||
					add_rules(t, m->first_child) == false)
				return false;
		} else if (rule->type == CSS_RULE_SELECTOR) {
			for (i = 0; i < rule->items; i++)
				add_last(t, ((const css_rule_selector *)
						rule)->selectors[i]);
		} else if (rule->type == CSS_RULE_KEYFRAMES) {
			t->keyframes = true;
		} else if (rule->type != CSS_RULE_CHARSET &&
				rule->type != CSS_RULE_FONT_FACE &&
				rule->type != CSS_RULE_PAGE) {
			return false;
		}
	}
	return true;
}

/* exported function documented in libcss/select.h */
css_select_targets *css_select_targets_create(void)
{
	return calloc(1, sizeof(css_select_targets));
}

/* exported function documented in libcss/select.h */
void css_select_targets_destroy(css_select_targets *targets)
{
	if (targets == NULL)
		return;
	free(targets->places);
	free(targets->filters);
	free(targets);
}

/* exported function documented in libcss/select.h */
bool css_select_targets_add_sheet(css_select_targets *targets,
		const css_stylesheet *sheet)
{
	return sheet->uses_layers == false && sheet->uses_revert == false &&
			sheet->uses_properties == false &&
			sheet->uses_scopes == false &&
			add_rules(targets, sheet->rule_list) &&
			css_select_targets_are_known(targets);
}

/* exported function documented in libcss/select.h */
bool css_select_targets_are_known(const css_select_targets *targets)
{
	return targets->failed == false &&
			(targets->kinds & (1u << NAME_ALL)) == 0;
}

/* exported function documented in libcss/select.h */
bool css_select_targets_are_empty(const css_select_targets *targets)
{
	return targets->count == 0;
}

/* exported function documented in select/targets.h */
struct css_name_index *css__name_index_create(void)
{
	return calloc(1, sizeof(struct css_name_index));
}

/* exported function documented in select/targets.h */
void css__name_index_add(struct css_name_index *index,
		const css_stylesheet *sheet)
{
	visit_rules(index, sheet->rule_list);
}

/* exported function documented in select/targets.h */
void css__name_index_destroy(struct css_name_index *index)
{
	struct mention *m, *next;
	uint32_t i;

	for (i = 0; index != NULL && i < INDEX_SIZE; i++) {
		for (m = index->places[i]; m != NULL; m = next) {
			next = m->next;
			free(m->targets.places);
			free(m->targets.filters);
			free(m);
		}
	}
	if (index != NULL) {
		free(index->siblings.places);
		free(index->siblings.filters);
	}
	free(index);
}

/* exported function documented in select/targets.h */
bool css__name_index_find(const struct css_name_index *index,
		css_select_targets *targets, lwc_string *name,
		css_select_target kind)
{
	const lwc_string *key = plain(name);
	const struct mention *m;

	if (key == NULL || index->failed)
		return false;
	for (m = index->places[lwc_string_hash_value((lwc_string *)key) %
			INDEX_SIZE]; m != NULL; m = m->next)
		if (m->name == key && m->kind == NAME_ROOT + (uint32_t)kind)
			add_all(targets, &m->targets);
	return css_select_targets_are_known(targets);
}

/* exported function documented in select/targets.h */
bool css__name_index_find_attribute(const struct css_name_index *index,
		css_select_targets *targets, lwc_string *name,
		const char *old, const char *now)
{
	const lwc_string *key = plain(name);
	const struct mention *m;

	if (key == NULL || index->failed)
		return false;
	for (m = index->places[lwc_string_hash_value((lwc_string *)key) %
			INDEX_SIZE]; m != NULL; m = m->next)
		if (m->name == key && m->kind == NAME_ATTRIBUTE &&
				differs(m, old, now))
			add_all(targets, &m->targets);
	return css_select_targets_are_known(targets);
}

/* exported function documented in select/targets.h */
bool css__name_index_is_beside(const struct css_name_index *index,
		lwc_string *name, css_select_target kind, const char *old,
		const char *now)
{
	const lwc_string *key = plain(name);
	const struct mention *m;

	if (key == NULL || index->failed)
		return true;
	for (m = index->places[lwc_string_hash_value((lwc_string *)key) %
			INDEX_SIZE]; m != NULL; m = m->next)
		if (m->beside && m->name == key &&
				m->kind == NAME_ROOT + (uint32_t)kind &&
				(kind != CSS_TARGET_ATTRIBUTE ||
				differs(m, old, now)))
			return true;
	return false;
}

/* exported function documented in select/targets.h */
bool css__name_index_find_siblings(const struct css_name_index *index,
		css_select_targets *targets)
{
	if (index->failed)
		return false;
	add_all(targets, &index->siblings);
	return css_select_targets_are_known(targets);
}

/** Get the kind of a name with its relation to the elements that change. */
static uint32_t full_kind(css_select_target kind, css_select_relation relation)
{
	return (NAME_ROOT + kind) | (relation == CSS_TARGET_INSIDE ? INSIDE :
			relation == CSS_TARGET_CHILDREN ? CHILD : 0);
}

/* exported function documented in libcss/select.h */
bool css_select_targets_ask(const css_select_targets *targets,
		css_select_target kind, css_select_relation relation)
{
	return (targets->kinds & (1u << full_kind(kind, relation))) != 0;
}

/* exported function documented in libcss/select.h */
bool css_select_targets_have(const css_select_targets *targets,
		css_select_target kind, css_select_relation relation,
		lwc_string *name, const void *libcss_node_data)
{
	const struct css_node_data *data = libcss_node_data;
	const lwc_string *key = plain(name);
	const struct target *place;
	uint32_t i;

	if (key == NULL)
		return true;
	if (targets->size == 0)
		return false;
	place = find_place(targets, key, full_kind(kind, relation));
	if (place->kind == 0)
		return false;
	if (place->filters == 0 || data == NULL || data->bloom == NULL)
		return true;
	for (i = place->filters; i != 0; i = targets->filters[i - 1].next)
		if (css_bloom_in_bloom(targets->filters[i - 1].bloom,
				data->bloom))
			return true;
	return false;
}

/* exported function documented in libcss/select.h */
void css_select_targets_attributes(const css_select_targets *targets,
		css_select_relation relation, css_declared_fn found, void *pw)
{
	uint32_t i;

	for (i = 0; i < targets->size; i++)
		if (targets->places[i].kind == full_kind(CSS_TARGET_ATTRIBUTE,
				relation))
			found(pw, lwc_string_data(
					(lwc_string *)targets->places[i].name));
}

/* exported function documented in libcss/select.h */
bool css_select_targets_have_keyframes(const css_select_targets *targets)
{
	return targets->keyframes;
}
