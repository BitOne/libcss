/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 */

#ifndef css_select_variables_h_
#define css_select_variables_h_

#include <stdbool.h>
#include <stdint.h>

#include <libwapcaplet/libwapcaplet.h>

#include <libcss/errors.h>

struct css_stylesheet;
struct css_style;

/** A custom property and its value */
typedef struct css_variable {
	lwc_string *name;	/**< Name, with the two dashes */
	lwc_string *value;	/**< Value, without var() references */
} css_variable;

/**
 * The custom properties of an element, inherited ones included.
 *
 * Equal sets are shared, so two sets are equal if their addresses are equal.
 */
typedef struct css_variables {
	struct css_variables *next;	/**< Next set in the same bin */
	uint32_t refs;			/**< Number of references */
	uint32_t hash;			/**< Hash of the content */
	uint32_t count;			/**< Number of custom properties */
	uint32_t local;			/**< Number of those that children do
					 * not inherit */
	css_variable item[];		/**< Properties in order of name address */
} css_variables;

/** What a value contains */
typedef enum css_value_kind {
	CSS_VALUE_PLAIN,	/**< No references */
	CSS_VALUE_REFERENCES,	/**< Has var() or env() */
	CSS_VALUE_CONTAINER_UNITS, /**< Has units like cqw, no references */
	CSS_VALUE_INVALID	/**< Can not be a declaration value */
} css_value_kind;

css_variables *css__variables_ref(css_variables *vars);
void css__variables_unref(css_variables *vars);

/** Drop the recent answers of css__variables_create(). */
void css__variables_forget(void);
lwc_string *css__variables_find(const css_variables *vars, lwc_string *name);
css_error css__variables_create(css_variables *parent,
		const css_variable *declared, uint32_t n_declared,
		css_variables **result);

lwc_string *css__variables_substitute(lwc_string *text,
		const css_variables *vars);

bool css__value_from_declaration(const char *raw, size_t raw_len,
		const char **value, size_t *value_len, bool *important);

/** Tell if a function with this name is replaced by a value of the element. */
bool css__is_reference_name(lwc_string *name);

/** Tell if a function with this name gives a colour made of other colours. */
bool css__is_colour_function(const char *name, size_t len);

/** Tell if a number with a unit has one that belongs to containers. */
bool css__has_container_unit(const char *value, size_t len);

/**
 * Test if a value with container units is right for a property.
 *
 * \param sheet     Sheet with the settings for parsing
 * \param property  Name of the property
 * \param value     The value
 * \param len       Length of the value
 * \return true if it is right
 */
bool css__container_value_check(struct css_stylesheet *sheet,
		lwc_string *property, const char *value, size_t len);

css_value_kind css__value_check(const char *value, size_t len);
bool css__value_has_word(const char *value, size_t len, const char *word);

struct css_container_units;
struct css_select_state;

/** A custom property that has a type */
typedef struct css_registered {
	lwc_string *name;		/**< Name, with the two dashes */
	lwc_string *syntax;		/**< Types, or NULL for all values */
	lwc_string *initial;		/**< Initial value, or NULL */
	struct css_stylesheet *sheet;	/**< Sheet of its rule */
	bool inherits;			/**< Whether children get the value */
	uint32_t layer;			/**< Place of the layer of its rule */
} css_registered;

/** The custom properties of a document that have a type */
typedef struct css_registry {
	css_registered *item;
	uint32_t count;
} css_registry;

/** Choose the types that the next functions use, NULL for none. */
void css__registry_use(const css_registry *registry,
		struct css_select_state *state,
		struct css_stylesheet *sheet);

/** Add a type, or replace the one of the same name. Takes no references. */
css_error css__registry_add(css_registry *registry,
		const css_registered *item);

/** Compute the initial values, and leave out types that are not valid. */
void css__registry_finish(css_registry *registry,
		struct css_select_state *state);

/** Free what is in a registry. */
void css__registry_clear(css_registry *registry);

/**
 * Check the types of a custom property and a value for it.
 *
 * \param sheet       Sheet with the settings for parsing, or NULL without value
 * \param syntax      The types
 * \param syntax_len  Length of the types
 * \param value       Value that must not depend on an element, or NULL
 * \param value_len   Length of the value
 * \return CSS_OK, CSS_INVALID for wrong types, CSS_BADPARM for a wrong value
 */
css_error css__typed_check(struct css_stylesheet *sheet, const char *syntax,
		size_t syntax_len, const char *value, size_t value_len);

css_error css__declaration_resolve(struct css_stylesheet *sheet,
		lwc_string *property, lwc_string *value,
		const css_variables *vars,
		struct css_container_units *units,
		const struct css_style **style);
void css__declaration_cache_destroy(struct css_stylesheet *sheet);
bool css__supports_condition(struct css_stylesheet *sheet,
		const char *text, size_t len);

#endif
