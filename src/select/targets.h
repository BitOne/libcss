/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_select_targets_h_
#define css_select_targets_h_

#include <libcss/select.h>

struct css_name_index;

/** Make an index of the names before the last parts of selectors, or NULL. */
struct css_name_index *css__name_index_create(void);

/** Add the selectors of a style sheet, which has to stay until the end. */
void css__name_index_add(struct css_name_index *index,
		const css_stylesheet *sheet);

/** Free an index. It may be NULL. */
void css__name_index_destroy(struct css_name_index *index);

/**
 * Add the last parts of the selectors that have a name before these.
 *
 * \param index      the index
 * \param targets    gets the last parts
 * \param name       a class, an id or the name of an attribute
 * \param kind       which of these it is
 * \return false if any element can depend on the name
 */
bool css__name_index_find(const struct css_name_index *index,
		css_select_targets *targets, lwc_string *name,
		css_select_target kind);

/**
 * Add the last parts of the selectors that ask for an attribute before these.
 *
 * \param index    the index
 * \param targets  gets the last parts
 * \param name     name of the attribute
 * \param old      value before, or NULL
 * \param now      value now, or NULL
 * \return false if any element can depend on the change
 */
bool css__name_index_find_attribute(const struct css_name_index *index,
		css_select_targets *targets, lwc_string *name,
		const char *old, const char *now);

/**
 * Tell if a selector asks for a name of a sibling.
 *
 * \param index  the index
 * \param name   a class, an id or the name of an attribute
 * \param kind   which of these it is
 * \param old    value of the attribute before, or NULL
 * \param now    value of the attribute now, or NULL
 */
bool css__name_index_is_beside(const struct css_name_index *index,
		lwc_string *name, css_select_target kind, const char *old,
		const char *now);

/** Add the last parts of the selectors that depend on siblings before these.
 * Returns false if any element can depend on them. */
bool css__name_index_find_siblings(const struct css_name_index *index,
		css_select_targets *targets);

#endif
