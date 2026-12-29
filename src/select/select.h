/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#ifndef css_select_select_h_
#define css_select_select_h_

#include <stdbool.h>
#include <stdint.h>

#include <libcss/select.h>

#include "stylesheet.h"
#include "select/calc.h"
#include "select/variables.h"

/**
 * Item in the reject cache (only class and id types are valid)
 */
typedef struct reject_item {
	lwc_string *value;
	css_selector_type type;
} reject_item;

typedef struct prop_state {
	uint32_t specificity;                 /* Specificity of property in result */
	unsigned int    set              : 1, /* Whether property is set in result */
	                origin           : 2, /* Origin of property in result */
	                important        : 1, /* Importance of property in result */
	                reference        : 16; /* Declaration with references, or 0 */
	enum flag_value explicit_default : 3; /* Property is set to inherit */
	unsigned int    layer            : 9; /* Place of its cascade layer */
} prop_state;

/**
 * Cascade layers whose declarations are left out, because one of them says
 * 'revert-layer'
 */
typedef uint16_t css_layer_limits[CSS_N_PROPERTIES][CSS_PSEUDO_ELEMENT_COUNT];


/**
 * Rule that matches an element, with its place in the cascade
 */
typedef struct css_matched_rule {
	const css_style *style;		/* Its declarations */
	const css_stylesheet *sheet;	/* Its sheet */
	uint32_t specificity;
	uint32_t layer;
	css_origin origin;
	css_pseudo_element pseudo;
} css_matched_rule;

typedef enum css_node_flags {
	CSS_NODE_FLAGS_NONE                 = 0,
	CSS_NODE_FLAGS_HAS_HINTS            = (1 <<  0),
	CSS_NODE_FLAGS_HAS_INLINE_STYLE     = (1 <<  1),
	CSS_NODE_FLAGS_PSEUDO_CLASS_ACTIVE  = (1 <<  2),
	CSS_NODE_FLAGS_PSEUDO_CLASS_FOCUS   = (1 <<  3),
	CSS_NODE_FLAGS_PSEUDO_CLASS_HOVER   = (1 <<  4),
	CSS_NODE_FLAGS_PSEUDO_CLASS_LINK    = (1 <<  5),
	CSS_NODE_FLAGS_PSEUDO_CLASS_VISITED = (1 <<  6),
	CSS_NODE_FLAGS_TAINT_PSEUDO_CLASS   = (1 <<  7),
	CSS_NODE_FLAGS_TAINT_ATTRIBUTE      = (1 <<  8),
	CSS_NODE_FLAGS_TAINT_SIBLING        = (1 <<  9),
	CSS_NODE_FLAGS_USES_VARIABLES       = (1 << 10),
	CSS_NODE_FLAGS__PSEUDO_CLASSES_MASK =
			(CSS_NODE_FLAGS_PSEUDO_CLASS_ACTIVE |
			 CSS_NODE_FLAGS_PSEUDO_CLASS_FOCUS  |
			 CSS_NODE_FLAGS_PSEUDO_CLASS_HOVER  |
			 CSS_NODE_FLAGS_PSEUDO_CLASS_LINK   |
			 CSS_NODE_FLAGS_PSEUDO_CLASS_VISITED),
} css_node_flags;

struct css_node_data {
	css_select_results partial;
	css_bloom *bloom;		/* Own one, or of the parent until the
					 * data is set on the node */
	css_bloom own_bloom[CSS_BLOOM_SIZE];
	css_node_flags flags;
	css_variables *parent_variables;	/* Variables of the parent, if
						 * the styles depend on them */
};

/**
 * Declaration of a custom property that applies to the node
 */
typedef struct css_custom_declaration {
	css_variable variable;		/* Name and value, not referenced */
	prop_state rank;		/* Place in the cascade */
	uint32_t order;			/* Order of appearance */
	css_pseudo_element pseudo;	/* Pseudo element it is for */
} css_custom_declaration;

/**
 * Declaration with references that applies to the node
 */
typedef struct css_reference_declaration {
	css_stylesheet *sheet;		/* Sheet it comes from */
	lwc_string *property;		/* Name of the property */
	lwc_string *value;		/* Value with the references */
	css_pseudo_element pseudo;	/* Pseudo element it is for */
} css_reference_declaration;

struct revert_data {
	prop_state props[CSS_N_PROPERTIES][CSS_PSEUDO_ELEMENT_COUNT];
	css_computed_style *style[CSS_PSEUDO_ELEMENT_COUNT];
};

/**
 * Selection state
 */
typedef struct css_select_state {
	void *node;			/* Node we're selecting for */
	const css_media *media;		/* Currently active media spec */
	const css_unit_ctx *unit_ctx;	/* Unit conversion context. */
	css_select_results *results;	/* Result set to populate */

	/** UA and user styles for handling revert property value. */
	struct revert_data *revert; /* Length: CSS_ORIGIN_AUTHOR */

	css_pseudo_element current_pseudo;	/* Current pseudo element */
	css_computed_style *computed;	/* Computed style to populate */

	css_select_handler *handler;	/* Handler functions */
	void *pw;			/* Client data for handlers */

	const css_stylesheet *sheet;	/* Current sheet being processed */

	css_origin current_origin;	/* Origin of current sheet */
	uint32_t current_specificity;	/* Specificity of the current rule, and
					 * in the low byte how near the root of
					 * its scope is, 0 without scope */
	uint32_t current_layer;		/* Place of the layer of the rule */
	const css_tree *tree;		/* Tree of the current sheet */
	void *host;			/* Its element, seen by :host only */
	uint32_t tree_layer;		/* Place of the first layer of it */
	uint32_t own_layer;		/* The same for the element's tree */
	bool uses_layers;		/* Some sheet has layers */
	bool reverts_layer;		/* Some value is 'revert-layer' */
	css_layer_limits *limits;	/* First layer left out for each
					 * property, 0 for none, or NULL */

	css_qname element;		/* Element we're selecting for */
	lwc_string *id;			/* Node id, if any */
	lwc_string **classes;		/* Node classes, if any */
	uint32_t n_classes;		/* Number of classes */

	reject_item reject_cache[128];	/* Reject cache (filled from end) */
	reject_item *next_reject;	/* Next free slot in reject cache */

	struct css_node_data *node_data;	/* Data we'll store on node */

	css_variables *parent_variables;	/* Variables of the parent */
	void *anchor;			/* Element of the :has() being matched */
	bool asking;			/* Only one :has() is asked for */
	void *scope_root;		/* Root of the scope being matched */
	void *owner;			/* Element around the current sheet */
	const css_computed_style *parent_style;	/* Composed, or NULL */
	css_calculator *calc;		/* For the styles that are made */

	css_custom_declaration *custom;	/* Custom properties found */
	uint32_t n_custom;		/* Number of custom properties */
	css_reference_declaration *references;	/* Declarations found that have
						 * references */
	uint32_t n_references;		/* Number of these declarations */
	uint16_t reference;		/* Declaration being cascaded, or 0 */
	uint16_t resolving;		/* Declaration being resolved, or 0 */
	unsigned int logical;		/* Axes with logical declarations */
	unsigned int sides;		/* Way of the text, see find_sides() */

	css_matched_rule *matched;	/* Rules to use later, if collecting */
	uint32_t matched_size;		/* Number of places for them */
	uint32_t n_matched;		/* Number of these rules */
	bool collecting;		/* Rules are not used at once */
	bool unsteady;			/* The styles depend on more than the
					 * rules and the parent */

	/** Set to 0 by clear_props() before the first declaration */
	prop_state props[CSS_N_PROPERTIES][CSS_PSEUDO_ELEMENT_COUNT];

	css_matched_rule matched_first[48];	/* Places for the first ones */
} css_select_state;

static inline void advance_bytecode(css_style *style, uint32_t n_bytes)
{
	style->used -= (n_bytes / sizeof(css_code_t));
	style->bytecode = style->bytecode + (n_bytes / sizeof(css_code_t));
}

/** Cascade the declarations of a style, for the element of the state. */
css_error css__select_cascade(const css_style *style,
		css_select_state *state);

bool css__outranks_existing(uint16_t op, bool important,
		css_select_state *state, enum flag_value explicit_default);

#endif

