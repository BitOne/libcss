/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#ifndef libcss_select_h_
#define libcss_select_h_

#ifdef __cplusplus
extern "C"
{
#endif

#include <libcss/errors.h>
#include <libcss/functypes.h>
#include <libcss/hint.h>
#include <libcss/types.h>
#include <libcss/computed.h>
#include <libcss/unit.h>

typedef enum css_pseudo_element {
	CSS_PSEUDO_ELEMENT_NONE         = 0,
	CSS_PSEUDO_ELEMENT_FIRST_LINE   = 1,
	CSS_PSEUDO_ELEMENT_FIRST_LETTER = 2,
	CSS_PSEUDO_ELEMENT_BEFORE       = 3,
	CSS_PSEUDO_ELEMENT_AFTER        = 4,

	CSS_PSEUDO_ELEMENT_MARKER       = 5,
	CSS_PSEUDO_ELEMENT_PLACEHOLDER  = 6,

	CSS_PSEUDO_ELEMENT_COUNT	= 7	/**< Number of pseudo elements */
} css_pseudo_element;

/**
 * Style selection result set
 */
typedef struct css_select_results {
	/**
	 * Array of pointers to computed styles,
	 * indexed by css_pseudo_element. If there
	 * was no styling for a given pseudo element,
	 * then no computed style will be created and
	 * the corresponding pointer will be set to NULL
	 */
	css_computed_style *styles[CSS_PSEUDO_ELEMENT_COUNT];
} css_select_results;

/** Most trees whose rules can apply to an element */
#define CSS_MAX_TREES 4

/** How an element belongs to a tree whose rules can apply to it */
typedef enum css_tree_relation {
	CSS_TREE_OWN,		/**< The element is in the tree */
	CSS_TREE_HOST,		/**< The tree is the shadow of the element */
	CSS_TREE_SLOTTED,	/**< A slot of the tree shows the element */
	CSS_TREE_PART		/**< The element is a part of an element of
				 * the tree */
} css_tree_relation;

/** A tree whose rules can apply to an element */
typedef struct css_tree {
	const void *root;	/**< Shadow root, or NULL for the document */
	void *host;		/**< Element of the shadow root, or NULL */
	void *through;		/**< The slot, or the element of the tree that
				 * the part belongs to, or NULL */
	css_tree_relation relation;
} css_tree;

typedef enum css_select_handler_version {
	CSS_SELECT_HANDLER_VERSION_1 = 1
} css_select_handler_version;

typedef struct css_select_handler {
	/** ABI version of this structure */
	uint32_t handler_version;

	css_error (*node_name)(void *pw, void *node,
			css_qname *qname);
	css_error (*node_classes)(void *pw, void *node,
			lwc_string ***classes,
			uint32_t *n_classes);
	css_error (*node_id)(void *pw, void *node,
			lwc_string **id);

	css_error (*named_ancestor_node)(void *pw, void *node,
			const css_qname *qname, void **ancestor);
	css_error (*named_parent_node)(void *pw, void *node,
			const css_qname *qname, void **parent);
	css_error (*named_sibling_node)(void *pw, void *node,
			const css_qname *qname, void **sibling);
	/**
	 * Get the previous sibling with a name, to look if its style can be
	 * used again. Unlike for named_generic_sibling_node, the style of the
	 * node does not depend on the answer.
	 */
	css_error (*similar_sibling_node)(void *pw, void *node,
			const css_qname *qname, void **sibling);
	css_error (*named_generic_sibling_node)(void *pw, void *node,
			const css_qname *qname, void **sibling);

	css_error (*parent_node)(void *pw, void *node, void **parent);
	css_error (*sibling_node)(void *pw, void *node, void **sibling);

	css_error (*node_has_name)(void *pw, void *node,
			const css_qname *qname, bool *match);
	css_error (*node_has_class)(void *pw, void *node,
			lwc_string *name, bool *match);
	css_error (*node_has_id)(void *pw, void *node,
			lwc_string *name, bool *match);
	css_error (*node_has_attribute)(void *pw, void *node,
			const css_qname *qname, bool *match);
	css_error (*node_has_attribute_equal)(void *pw, void *node,
			const css_qname *qname, lwc_string *value,
			css_attribute_letters letters, bool *match);
	css_error (*node_has_attribute_dashmatch)(void *pw, void *node,
			const css_qname *qname, lwc_string *value,
			css_attribute_letters letters, bool *match);
	css_error (*node_has_attribute_includes)(void *pw, void *node,
			const css_qname *qname, lwc_string *value,
			css_attribute_letters letters, bool *match);
	css_error (*node_has_attribute_prefix)(void *pw, void *node,
			const css_qname *qname, lwc_string *value,
			css_attribute_letters letters, bool *match);
	css_error (*node_has_attribute_suffix)(void *pw, void *node,
			const css_qname *qname, lwc_string *value,
			css_attribute_letters letters, bool *match);
	css_error (*node_has_attribute_substring)(void *pw, void *node,
			const css_qname *qname, lwc_string *value,
			css_attribute_letters letters, bool *match);

	css_error (*node_is_root)(void *pw, void *node, bool *match);
	/**
	 * Tell if a node has no element before or after it, or none with the
	 * same name.
	 */
	css_error (*node_is_end)(void *pw, void *node, bool same_name,
			bool after, bool *match);
	css_error (*node_count_siblings)(void *pw, void *node,
			bool same_name, bool after, int32_t *count);
	css_error (*node_is_empty)(void *pw, void *node, bool *match);

	css_error (*node_is_link)(void *pw, void *node, bool *match);
	css_error (*node_is_visited)(void *pw, void *node, bool *match);
	css_error (*node_is_hover)(void *pw, void *node, bool *match);
	css_error (*node_is_active)(void *pw, void *node, bool *match);
	css_error (*node_is_focus)(void *pw, void *node, bool *match);

	css_error (*node_is_enabled)(void *pw, void *node, bool *match);
	css_error (*node_is_disabled)(void *pw, void *node, bool *match);
	css_error (*node_is_checked)(void *pw, void *node, bool *match);

	css_error (*node_is_target)(void *pw, void *node, bool *match);
	css_error (*node_is_lang)(void *pw, void *node,
			lwc_string *lang, bool *match);

	/**
	 * Test a pseudo class that libcss knows by name only.
	 *
	 * \param pw	  Client data
	 * \param node	  The element
	 * \param name	  Name of the pseudo class, in any case
	 * \param value  Argument with commas between the words, or NULL
	 * \param match  Updated to true if the element is in this state
	 * \return CSS_OK on success, or appropriate error otherwise
	 */
	css_error (*node_has_state)(void *pw, void *node, lwc_string *name,
			lwc_string *value, bool *match);

	/** Get the first child that is an element, or NULL */
	css_error (*node_first_child)(void *pw, void *node, void **child);
	/** Get the next sibling that is an element, or NULL */
	css_error (*node_next_sibling)(void *pw, void *node, void **sibling);

	/**
	 * Note that styles depend on what is inside and after an element.
	 * This can be NULL.
	 *
	 * \param pw      Client data
	 * \param node    The element
	 * \param list    The argument of :has(), for css_select_has(). It is
	 *                valid as long as the sheets of the context are.
	 *                NULL if the answer can not be asked again.
	 * \param beside  Whether it looks at what is after the element
	 * \param match   The answer
	 */
	void (*node_asks_has)(void *pw, void *node, const void *list,
			bool beside, bool match);

	/**
	 * Get what \@container rules can ask about an element.
	 *
	 * \param pw	  Client data
	 * \param node	  The element
	 * \param style	  Updated to its style, or NULL if it has none
	 * \param width	  Updated to the width of its content in pixels
	 * \param height  Updated to the height of its content in pixels
	 * \return CSS_OK on success, or appropriate error otherwise
	 */
	css_error (*node_container)(void *pw, void *node,
			const css_computed_style **style, css_fixed *width,
			css_fixed *height);

	/**
	 * Get the parent in the tree that is shown, where a shadow root takes
	 * the place of the children of its element.
	 */
	css_error (*node_shown_parent)(void *pw, void *node, void **parent);

	/**
	 * Get the trees whose rules can apply to an element.
	 *
	 * \param pw	  Client data
	 * \param node	  The element
	 * \param trees   Updated to the trees, the outermost first
	 * \param count   Updated to their number, at most CSS_MAX_TREES
	 * \param alone   Updated to true if the style can't be shared
	 * \return CSS_OK on success, or appropriate error otherwise
	 */
	css_error (*node_trees)(void *pw, void *node, css_tree *trees,
			uint32_t *count, bool *alone);

	/**
	 * Tell if an element is a part with one of some names.
	 *
	 * \param pw	  Client data
	 * \param node	  The element
	 * \param host	  The element that the part belongs to for the rule
	 * \param names   The names with commas between them. All must match.
	 * \param match  Updated to true if it is
	 * \return CSS_OK on success, or appropriate error otherwise
	 */
	css_error (*node_is_part)(void *pw, void *node, void *host,
			lwc_string *names, bool *match);

	/**
	 * Get the value of an attribute, with a reference, or NULL.
	 */
	css_error (*node_attribute)(void *pw, void *node, lwc_string *name,
			lwc_string **value);

	css_error (*node_presentational_hint)(void *pw, void *node,
			uint32_t *nhints, css_hint **hints);

	css_error (*ua_default_for_property)(void *pw, uint32_t property,
			css_hint *hint);

	/**
	 * Set libcss_node_data on a DOM node.
	 *
	 * Replaces any existing libcss_node_data.  If node is deleted, cloned,
	 * or its ancestors are modified, call css_libcss_node_data_handler for
	 * any non-NULL libcss_node_data.
	 *
	 * \param pw			Client data
	 * \param node			DOM node to set data for
	 * \param libcss_node_data	Data to set on node, or NULL
	 * \return CSS_OK on success, or appropriate error otherwise
	 */
	css_error (*set_libcss_node_data)(void *pw, void *node,
			void *libcss_node_data);
	/**
	 * Get libcss_node_data from a DOM node.
	 *
	 * \param pw			Client data
	 * \param node			DOM node to get data from
	 * \param libcss_node_data	Updated to node data, else set to NULL.
	 * \return CSS_OK on success, or appropriate error otherwise
	 */
	css_error (*get_libcss_node_data)(void *pw, void *node,
			void **libcss_node_data);
} css_select_handler;

/**
 * Font face selection result set
 */
typedef struct css_select_font_faces_results {
	/**
	 * Array of pointers to computed font faces.
	 */
	css_font_face **font_faces;
	uint32_t n_font_faces;
} css_select_font_faces_results;

typedef enum {
	CSS_NODE_DELETED,
	CSS_NODE_MODIFIED,
	CSS_NODE_ANCESTORS_MODIFIED,
	CSS_NODE_CLONED
} css_node_data_action;

/**
 * Handle libcss_node_data on DOM changes/deletion.
 *
 * When a DOM node is deleted, if it has libcss_node_data, call with
 * action CSS_NODE_DELETED, to ensure the libcss_node_data is not leaked.
 * Does not call handler->set_libcss_node_data.
 *
 * When a DOM node is modified, if the node has libcss_node_data,
 * call with CSS_NODE_MODIFIED.  This will result in a call to
 * handler->set_libcss_node_data for the node.
 *
 * When a DOM node's ancestors are modified, if the node has libcss_node_data,
 * call with CSS_NODE_ANCESTORS_MODIFIED.  This will result in a call to
 * handler->set_libcss_node_data for the node.
 *
 * When a DOM node with libcss_node_data is cloned, and its ancestors are
 * also clones, call with CSS_NODE_CLONED.  This will result in a call to
 * handler->set_libcss_node_data for the clone node.
 *
 * \param handler		Selection handler vtable
 * \param action		Type of node action.
 * \param pw			Client data
 * \param node			DOM node to get data from
 * \param clone_node		Clone node, or NULL
 * \param libcss_node_data	Node data (non-NULL)
 * \return CSS_OK on success, or appropriate error otherwise
 */
css_error css_libcss_node_data_handler(css_select_handler *handler,
		css_node_data_action action, void *pw, void *node,
		void *clone_node, void *libcss_node_data);

css_error css_select_ctx_create(css_select_ctx **result);
css_error css_select_ctx_destroy(css_select_ctx *ctx);

css_error css_select_ctx_append_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet,
		css_origin origin, const char *media);
/**
 * Add an author style sheet that is in a shadow root.
 *
 * \param ctx	  The context to add to
 * \param sheet  The style sheet
 * \param media  Media of the style sheet
 * \param root	  The shadow root, as in css_tree
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_ctx_append_tree_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet, const char *media,
		const void *root);

/**
 * Remove the sheets of a tree from a selection context.
 *
 * \param ctx   The context
 * \param root  Root of the tree
 */
void css_select_ctx_remove_tree(css_select_ctx *ctx, const void *root);

/**
 * Tell which element is around the style element of the last sheet.
 *
 * It is the root of \@scope rules that do not name one.
 *
 * \param ctx    The selection context
 * \param owner  The element, or NULL if there is none
 */
void css_select_ctx_set_owner(css_select_ctx *ctx, void *owner);
css_error css_select_ctx_insert_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet, uint32_t index,
		css_origin origin, const char *media);
css_error css_select_ctx_remove_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet);

/**
 * Get a custom property that has a type.
 *
 * \param ctx     Selection context
 * \param index   Number of the property, from 0
 * \param name    Updated to its name. The caller gets no reference.
 * \param syntax  Updated to its types, or NULL if it takes all values
 * \return false if there is none with this number
 */
bool css_select_ctx_typed_property(const css_select_ctx *ctx, uint32_t index,
		lwc_string **name, lwc_string **syntax);

css_error css_select_ctx_count_sheets(css_select_ctx *ctx, uint32_t *count);
css_error css_select_ctx_get_sheet(css_select_ctx *ctx, uint32_t index,
		const css_stylesheet **sheet);

css_error css_select_default_style(css_select_ctx *ctx,
		css_select_handler *handler, void *pw,
		css_computed_style **style);
/**
 * Ask again if an element matches a :has() given to node_asks_has.
 *
 * \param ctx      Selection context
 * \param node     The element
 * \param list     The argument of :has()
 * \param media    Media specification
 * \param handler  Callbacks
 * \param pw       Client data
 * \param match    Updated to the answer
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_has(css_select_ctx *ctx, void *node, const void *list,
		const css_media *media, css_select_handler *handler, void *pw,
		bool *match);

css_error css_select_style(css_select_ctx *ctx, void *node,
		const css_unit_ctx *unit_ctx,
		const css_media *media, const css_stylesheet *inline_style,
		const css_computed_style *parent_style,
		css_select_handler *handler, void *pw,
		css_select_results **result);
css_error css_select_results_destroy(css_select_results *results);

/**
 * Make a copy of selection results that shares the styles.
 *
 * \param results  The results to copy
 * \return The copy, or NULL if there is no memory
 */
css_select_results *css_select_results_copy(css_select_results *results);

/** Receiver of the blocks of a \@keyframes rule: the places separated by
 * commas and the declarations, or NULL if there are none */
typedef css_error (*css_keyframe_fn)(void *pw, const char *places,
		const char *declarations);

/**
 * Get the \@keyframes rule that applies for a name.
 *
 * \param ctx       Selection context
 * \param media     Currently active media spec
 * \param unit_ctx  Current unit conversion context
 * \param name      Name of the animation
 * \param length    Length of the name
 * \param cb        Receiver of the blocks in order
 * \param pw        Data for the receiver
 * \return CSS_OK on success, CSS_INVALID if there is no such rule,
 *         appropriate error otherwise
 */
css_error css_select_keyframes(css_select_ctx *ctx, const css_media *media,
		const css_unit_ctx *unit_ctx, const char *name, size_t length,
		css_keyframe_fn cb, void *pw);

/** Receiver of a block of \@font-feature-values: the families with line ends
 * between them, the kind of the features, the declarations, and the place of
 * the cascade layer, which is larger for a layer that wins */
typedef void (*css_feature_values_fn)(void *pw, const char *families,
		const char *kind, const char *declarations, uint32_t layer);

/**
 * Get the \@font-feature-values rules that apply, in order.
 *
 * \param ctx       Selection context
 * \param media     Currently active media spec
 * \param unit_ctx  Current unit conversion context
 * \param cb        Receiver of the blocks
 * \param pw        Data for the receiver
 */
void css_select_feature_values(css_select_ctx *ctx, const css_media *media,
		const css_unit_ctx *unit_ctx, css_feature_values_fn cb,
		void *pw);

/**
 * Forget remembered styles. For use when lengths change in a way that the
 * unit context does not show, such as by a new font.
 */
void css_select_forget(void);

/** Receiver of the name of a property */
typedef void (*css_declared_fn)(void *pw, const char *name);

/** Names of the elements whose style can depend on a change */
typedef struct css_select_targets css_select_targets;

/**
 * Tell that an element around a node got another name.
 *
 * \param libcss_node_data  what the client keeps for the node
 * \param name              the class
 */
void css_select_node_data_add_name(void *libcss_node_data, lwc_string *name);

/** Kinds of names in css_select_targets */
typedef enum css_select_target {
	CSS_TARGET_ROOT,	/**< The root element, without a name */
	CSS_TARGET_CLASS,
	CSS_TARGET_ID,
	CSS_TARGET_ELEMENT,
	CSS_TARGET_ATTRIBUTE
} css_select_target;

/** What can change where an element has a name */
typedef enum css_select_relation {
	CSS_TARGET_ITSELF,	/**< The element */
	CSS_TARGET_CHILDREN,	/**< Its children */
	CSS_TARGET_INSIDE	/**< All that is in it */
} css_select_relation;

/** Make an empty set of names. Returns NULL if there is no memory. */
css_select_targets *css_select_targets_create(void);

/** Free a set of names. It may be NULL. */
void css_select_targets_destroy(css_select_targets *targets);

/**
 * Add the elements that the selectors of a style sheet can match.
 *
 * \param targets  the set, valid as long as the sheet
 * \param sheet    the sheet
 * \return false if the sheet can change any element
 */
bool css_select_targets_add_sheet(css_select_targets *targets,
		const css_stylesheet *sheet);

/**
 * Add the elements that depend on a name of an element around them.
 *
 * \param targets    the set, valid as long as the sheets of the context
 * \param ctx        selection context
 * \param name       a class, or the name of an attribute
 * \param attribute  which of the two it is
 * \return false if any element can depend on it
 */
bool css_select_targets_add_name(css_select_targets *targets,
		css_select_ctx *ctx, lwc_string *name, css_select_target kind);

/**
 * Add the elements that depend on an attribute of an element around them.
 *
 * \param targets  the set
 * \param ctx      selection context with the style sheets
 * \param name     name of the attribute
 * \param old      value before, or NULL
 * \param now      value now, or NULL
 * \return false if any element can depend on the change
 */
bool css_select_targets_add_attribute(css_select_targets *targets,
		css_select_ctx *ctx, lwc_string *name, const char *old,
		const char *now);

/**
 * Tell if a name of an element can change the styles of its siblings.
 *
 * \param ctx   selection context with the style sheets
 * \param name  a class or an id
 * \param kind  which of the two it is
 */
bool css_select_name_is_beside(css_select_ctx *ctx, lwc_string *name,
		css_select_target kind);

/**
 * Tell if an attribute of an element can change the styles of its siblings.
 *
 * \param ctx   selection context with the style sheets
 * \param name  name of the attribute
 * \param old   value before, or NULL
 * \param now   value now, or NULL
 */
bool css_select_attribute_is_beside(css_select_ctx *ctx, lwc_string *name,
		const char *old, const char *now);

/** Add the elements that depend on the siblings of an element around them.
 * Returns false if any element can depend on these. */
bool css_select_targets_add_siblings(css_select_targets *targets,
		css_select_ctx *ctx);

/** Tell if the set leaves out any elements. */
bool css_select_targets_are_known(const css_select_targets *targets);

/** Tell if there is no element in the set. */
bool css_select_targets_are_empty(const css_select_targets *targets);

/** Tell if there are names of a kind in the set. */
bool css_select_targets_ask(const css_select_targets *targets,
		css_select_target kind, css_select_relation relation);

/** Tell if a style sheet in the set has \@keyframes rules. */
bool css_select_targets_have_keyframes(const css_select_targets *targets);

/**
 * Tell if a name is in the set.
 *
 * \param targets           the set
 * \param kind              kind of name
 * \param relation          what can change
 * \param name              the name
 * \param libcss_node_data  what the client keeps for the element with the name,
 *                          to look at the names around it, or NULL
 */
bool css_select_targets_have(const css_select_targets *targets,
		css_select_target kind, css_select_relation relation,
		lwc_string *name, const void *libcss_node_data);

/** Give the names of the attributes in the set, in small letters. */
void css_select_targets_attributes(const css_select_targets *targets,
		css_select_relation relation, css_declared_fn found, void *pw);

/**
 * Get the longhands that an inline style declares.
 *
 * \param ctx           Selection context
 * \param inline_style  The inline style
 * \param cb            Receiver of the names. A name may come twice.
 * \param pw            Data for the receiver
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_declared(css_select_ctx *ctx,
		const css_stylesheet *inline_style, css_declared_fn cb,
		void *pw);

css_error css_select_font_faces(css_select_ctx *ctx,
		const css_media *media,
		const css_unit_ctx *unit_ctx,
		lwc_string *font_family,
		css_select_font_faces_results **result);
css_error css_select_font_faces_results_destroy(
		css_select_font_faces_results *results);

#ifdef __cplusplus
}
#endif

#endif
