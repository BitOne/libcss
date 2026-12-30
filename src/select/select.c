/*
 * This file is part of LibCSS
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 John-Mark Bell <jmb@netsurf-browser.org>
 */

#include <assert.h>
#include <string.h>
#include <strings.h>

#include <libwapcaplet/libwapcaplet.h>

#include <libcss/select.h>

#include "bytecode/bytecode.h"
#include "bytecode/opcodes.h"
#include "stylesheet.h"
#include "select/arena.h"
#include "select/calc.h"
#include "select/computed.h"
#include "select/dispatch.h"
#include "select/hash.h"
#include "select/container.h"
#include "select/layer.h"
#include "select/mq.h"
#include "select/propset.h"
#include "select/font_face.h"
#include "select/matched.h"
#include "select/targets.h"
#include "select/select.h"
#include "select/strings.h"
#include "select/unit.h"
#include "parse/animation.h"
#include "utils/parserutilserror.h"
#include "utils/utils.h"

/* Define this to enable verbose messages when matching selector chains */
#undef DEBUG_CHAIN_MATCHING

/* Define this to enable verbose messages when attempting to share styles */
#undef DEBUG_STYLE_SHARING

/**
 * Container for stylesheet selection info
 */
typedef struct css_select_sheet {
	const css_stylesheet *sheet;	/**< Stylesheet */
	css_origin origin;		/**< Stylesheet origin */
	css_mq_query *media;		/**< Applicable media */
	const void *root;		/**< Shadow root around it, or NULL */
	void *owner;			/**< Element around its style element */
} css_select_sheet;

/**
 * CSS selection context
 */
struct css_select_ctx {
	uint32_t n_sheets;		/**< Number of sheets */

	css_select_sheet *sheets;	/**< Array of sheets */

	void *pw;	/**< Client's private selection context */

	bool uses_revert;  /**< A sheet used revert property value */
	bool uses_layers;  /**< A sheet has cascade layers */
	bool uses_properties;	/**< A sheet has \@property rules */
	bool registry_ready;	/**< The registry is filled */
	css_registry registry;	/**< Custom properties with a type */
	css_media registry_media; /**< Media the registry is for */
	css_media layer_media;	/**< Media the order of the layers is for */

	css_select_strings str;

	struct css_name_index *names; /**< Names before the last parts of the
				 * selectors, or NULL */

	css_calculator *calc; /**< A calculator to hand off to computed styles */

	/* Interned default style */
	css_computed_style *default_style;
};

/**
 * Container for selected font faces
 */
typedef struct css_select_font_faces_list {
	const css_font_face **font_faces;
	uint32_t *layers;		/**< Place of the layer of each */
	size_t count;
} css_select_font_faces_list;

/**
 * Font face selection state
 */
typedef struct css_select_font_faces_state {
	lwc_string *font_family;
	const css_media *media;
	const css_unit_ctx *unit_ctx;

	css_select_font_faces_list ua_font_faces;
	css_select_font_faces_list user_font_faces;
	css_select_font_faces_list author_font_faces;
} css_select_font_faces_state;

/**
 * CSS rule source
 */
typedef struct css_select_rule_source {
	enum {
		CSS_SELECT_RULE_SRC_ELEMENT,
		CSS_SELECT_RULE_SRC_CLASS,
		CSS_SELECT_RULE_SRC_ID,
		CSS_SELECT_RULE_SRC_UNIVERSAL
	} source;
	uint32_t class;
} css_select_rule_source;


/** Number of siblings to look at for a style that can be used again */
#define MANY_CANDIDATES 8

/** The context whose order of layers is noted in the sheets */
static const css_select_ctx *layer_owner;

static css_error set_hint(css_select_state *state, css_hint *hint);
static void *grow_list(void *list, uint32_t count, size_t size);
static css_error set_initial(css_select_state *state,
		uint32_t prop, css_pseudo_element pseudo,
		void *parent);

static css_error select_from_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet, css_origin origin,
		css_select_state *state);
static css_error match_selectors_in_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet, css_select_state *state);
static css_error match_selector_chain(css_select_ctx *ctx,
		const css_selector *selector, css_select_state *state);
static css_error match_named_combinator(css_select_ctx *ctx,
		css_combinator type, const css_selector *selector,
		css_select_state *state, void *node, void **next_node);
static css_error match_universal_combinator(css_select_ctx *ctx,
		css_combinator type, const css_selector *selector,
		css_select_state *state, void *node, bool may_optimise,
		bool *rejected_by_cache, void **next_node);
static css_error match_details(css_select_ctx *ctx, void *node,
		const css_selector_detail *detail, css_select_state *state,
		bool *match, css_pseudo_element *pseudo_element);
static css_error match_list(css_select_ctx *ctx, void *node,
		const css_selector_list *list, css_select_state *state,
		bool *match);
static css_error match_has(css_select_ctx *ctx, void *node,
		const css_selector_list *list, css_select_state *state,
		bool *match);
static css_error match_nth_of(css_select_ctx *ctx, void *node,
		const css_selector_detail *detail, css_select_state *state,
		bool *match);
static css_error match_detail(css_select_ctx *ctx, void *node,
		const css_selector_detail *detail, css_select_state *state,
		bool *match, css_pseudo_element *pseudo_element);
static inline void add_node_flags(const void *node,
		const css_select_state *state, css_node_flags flags);
static css_error outer_node(const css_select_state *state, void **node);
static void *tree_way(const css_select_state *state);
static css_error cascade_style(const css_style *style, css_select_state *state);
static css_error use_collected(css_select_ctx *ctx, css_select_state *state);
static css_error fill_registry(css_select_ctx *ctx, css_select_state *state);
/** Way of a text from left to right with lines from top to bottom */
#define CSS_PLAIN_SIDES (2 * CSS_WRITING_MODE_HORIZONTAL_TB)

static bool is_rtl(css_select_state *state, const css_computed_style *parent);
static unsigned int find_sides(css_select_state *state,
		const css_computed_style *parent);
static css_error select_style(css_select_ctx *ctx, void *node,
		const css_unit_ctx *unit_ctx,
		const css_media *media, const css_stylesheet *inline_style,
		const css_computed_style *parent_style,
		css_select_handler *handler, void *pw, unsigned int sides,
		css_layer_limits *limits, css_select_results **result);
static bool outranks(const prop_state *existing, css_origin origin,
		bool important, uint32_t specificity, uint32_t layer);

static css_error select_font_faces_from_sheet(
		const css_stylesheet *sheet,
		css_origin origin,
		css_select_font_faces_state *state,
		const css_select_strings *str);

#ifdef DEBUG_CHAIN_MATCHING
static void dump_chain(const css_selector *selector);
#endif


static css_bloom *css__get_empty_bloom(void)
{
	static css_bloom empty_bloom[CSS_BLOOM_SIZE];
	return empty_bloom;
}

/** Get a filter that lets everything through. */
static css_bloom *full_bloom(void)
{
	static css_bloom bloom[CSS_BLOOM_SIZE];

	if (bloom[0] == 0)
		memset(bloom, 0xff, sizeof(bloom));
	return bloom;
}


static css_error css__create_node_data(struct css_node_data **node_data)
{
	struct css_node_data *nd;

	nd = calloc(1, sizeof(struct css_node_data));
	if (nd == NULL) {
		return CSS_NOMEM;
	}

	*node_data = nd;

	return CSS_OK;
}

static void css__destroy_node_data(struct css_node_data *node_data)
{
	int i;

	assert(node_data != NULL);

	for (i = 0; i < CSS_PSEUDO_ELEMENT_COUNT; i++) {
		if (node_data->partial.styles[i] != NULL) {
			css_computed_style_destroy(
					node_data->partial.styles[i]);
		}
	}

	css__variables_unref(node_data->parent_variables);

	free(node_data);
}


/* Exported function documented in public select.h header. */
css_error css_libcss_node_data_handler(css_select_handler *handler,
		css_node_data_action action, void *pw, void *node,
		void *clone_node, void *libcss_node_data)
{
	struct css_node_data *node_data = libcss_node_data;
	css_error error;

	UNUSED(clone_node);

	if (handler == NULL || libcss_node_data == NULL ||
	    handler->handler_version != CSS_SELECT_HANDLER_VERSION_1) {
		return CSS_BADPARM;
	}

	switch (action) {
	case CSS_NODE_DELETED:
		css__destroy_node_data(node_data);
		break;

	case CSS_NODE_MODIFIED:
	case CSS_NODE_ANCESTORS_MODIFIED:
		if (node == NULL) {
			return CSS_BADPARM;
		}

		css__destroy_node_data(node_data);

		/* Don't bother rebuilding node_data, it can be done
		 * when the node is selected for.  Just ensure the
		 * client drops its reference to the libcss_node_data. */
		error = handler->set_libcss_node_data(pw, node, NULL);
		if (error != CSS_OK) {
			return error;
		}
		break;

	case CSS_NODE_CLONED:
		/* TODO: is it worth cloning libcss data?  We only store
		 *       data on the nodes as an optimisation, which is
		 *       unlikely to be valid for most cloning cases.
		 */
		break;

	default:
		return CSS_BADPARM;
	}

	return CSS_OK;
}

/**
 * Create a selection context
 *
 * \param result  Pointer to location to receive created context
 * \return CSS_OK on success, appropriate error otherwise.
 */
css_error css_select_ctx_create(css_select_ctx **result)
{
	css_select_ctx *c;
	css_error error;

	if (result == NULL)
		return CSS_BADPARM;

	c = calloc(1, sizeof(css_select_ctx));
	if (c == NULL)
		return CSS_NOMEM;

	error = css_calculator_create(&c->calc);
	if (error != CSS_OK) {
		free(c);
		return error;
	}

	error = css_select_strings_intern(&c->str);
	if (error != CSS_OK) {
		css_calculator_unref(c->calc);
		free(c);
		return error;
	}

	*result = c;

	return CSS_OK;
}

/**
 * Destroy a selection context
 *
 * \param ctx  The context to destroy
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_ctx_destroy(css_select_ctx *ctx)
{
	if (ctx == NULL)
		return CSS_BADPARM;

	if (layer_owner == ctx)
		layer_owner = NULL;
	css__variables_forget();
	css__matched_forget();
	css__name_index_destroy(ctx->names);
	css_select_strings_unref(&ctx->str);

	if (ctx->default_style != NULL)
		css_computed_style_destroy(ctx->default_style);

	if (ctx->sheets != NULL) {
		for (uint32_t index = 0; index < ctx->n_sheets; index++) {
			css__mq_query_destroy(ctx->sheets[index].media);
		}
		free(ctx->sheets);
	}

	css__registry_clear(&ctx->registry);
	css_calculator_unref(ctx->calc);

	free(ctx);

	return CSS_OK;
}

/**
 * Append a stylesheet to a selection context
 *
 * \param ctx     The context to append to
 * \param sheet   The sheet to append
 * \param origin  Origin of the sheet
 * \param media   Media string for the stylesheet
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_ctx_append_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet, css_origin origin,
		const char *media)
{
	if (ctx == NULL || sheet == NULL)
		return CSS_BADPARM;

	return css_select_ctx_insert_sheet(ctx, sheet, ctx->n_sheets,
			origin, media);
}

/* exported function documented in libcss/select.h */
css_error css_select_ctx_append_tree_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet, const char *media,
		const void *root)
{
	css_error error = css_select_ctx_append_sheet(ctx, sheet,
			CSS_ORIGIN_AUTHOR, media);

	if (error == CSS_OK)
		ctx->sheets[ctx->n_sheets - 1].root = root;
	return error;
}

/* Exported function documented in public select.h file. */
void css_select_ctx_set_owner(css_select_ctx *ctx, void *owner)
{
	if (ctx != NULL && ctx->n_sheets > 0)
		ctx->sheets[ctx->n_sheets - 1].owner = owner;
}

/**
 * Insert a stylesheet into a selection context
 *
 * \param ctx    The context to insert into
 * \param sheet  Sheet to insert
 * \param index  Index in context to insert sheet
 * \param origin  Origin of the sheet
 * \param media   Media string for the stylesheet
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_ctx_insert_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet, uint32_t index,
		css_origin origin, const char *media)
{
	css_select_sheet *temp;
	css_mq_query *mq;
	css_error error;

	if (ctx == NULL || sheet == NULL)
		return CSS_BADPARM;

	/* Inline styles cannot be inserted into a selection context */
	if (sheet->inline_style)
		return CSS_INVALID;

	/* Index must be in the range [0, n_sheets]
	 * The latter being equivalent to append */
	if (index > ctx->n_sheets)
		return CSS_INVALID;

	temp = realloc(ctx->sheets,
			(ctx->n_sheets + 1) * sizeof(css_select_sheet));
	if (temp == NULL)
		return CSS_NOMEM;

	ctx->sheets = temp;

	if (index < ctx->n_sheets) {
		memmove(&ctx->sheets[index + 1], &ctx->sheets[index],
			(ctx->n_sheets - index) * sizeof(css_select_sheet));
	}

	if (media == NULL || strcasecmp(media, "all") == 0 ||
			strcasecmp(media, "screen") == 0) {
		mq = calloc(1, sizeof(*mq));
		if (mq == NULL) {
			return CSS_NOMEM;
		}
		mq->type = media == NULL || strlen(media) == 3 ?
				CSS_MEDIA_ALL : CSS_MEDIA_SCREEN;
		error = CSS_OK;
	} else {
		error = css_parse_media_query(sheet->propstrings,
				(const uint8_t *)media, strlen(media), &mq);
	}
	if (error == CSS_NOMEM) {
		return error;
	} else if (error != CSS_OK) {
		/* Fall back to default media: "all". */
		mq = calloc(1, sizeof(*mq));
		if (mq == NULL) {
			return CSS_NOMEM;
		}
		mq->type = CSS_MEDIA_ALL;
	}

	ctx->sheets[index].sheet = sheet;
	ctx->sheets[index].origin = origin;
	ctx->sheets[index].media = mq;
	ctx->sheets[index].root = NULL;
	ctx->sheets[index].owner = NULL;

	ctx->uses_revert |= sheet->uses_revert;
	ctx->uses_layers |= sheet->uses_layers;
	ctx->uses_properties |= sheet->uses_properties;
	ctx->registry_ready = false;
	layer_owner = NULL;
	css__matched_forget();
	css__name_index_destroy(ctx->names);
	ctx->names = NULL;

	ctx->n_sheets++;

	return CSS_OK;
}

/* Exported function documented in public select.h file. */
void css_select_ctx_remove_tree(css_select_ctx *ctx, const void *root)
{
	uint32_t i, kept = 0;

	for (i = 0; i < ctx->n_sheets; i++) {
		if (ctx->sheets[i].root == root)
			css__mq_query_destroy(ctx->sheets[i].media);
		else
			ctx->sheets[kept++] = ctx->sheets[i];
	}
	if (kept == ctx->n_sheets)
		return;
	ctx->n_sheets = kept;
	ctx->registry_ready = false;
	layer_owner = NULL;
	css__matched_forget();
	css__name_index_destroy(ctx->names);
	ctx->names = NULL;
}

/**
 * Remove a sheet from a selection context
 *
 * \param ctx    The context to remove from
 * \param sheet  Sheet to remove
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_ctx_remove_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet)
{
	uint32_t index;

	if (ctx == NULL || sheet == NULL)
		return CSS_BADPARM;

	for (index = 0; index < ctx->n_sheets; index++) {
		if (ctx->sheets[index].sheet == sheet)
			break;
	}

	if (index == ctx->n_sheets)
		return CSS_INVALID;

	css__mq_query_destroy(ctx->sheets[index].media);
	layer_owner = NULL;
	css__matched_forget();
	css__name_index_destroy(ctx->names);
	ctx->names = NULL;

	ctx->n_sheets--;

	memmove(&ctx->sheets[index], &ctx->sheets[index + 1],
			(ctx->n_sheets - index) * sizeof(css_select_sheet));

	return CSS_OK;

}

/** Make the index of the names in the selectors, if there is none. */
static bool need_names(css_select_ctx *ctx)
{
	uint32_t i;

	if (ctx->names != NULL)
		return true;
	ctx->names = css__name_index_create();
	for (i = 0; ctx->names != NULL && i < ctx->n_sheets; i++)
		css__name_index_add(ctx->names, ctx->sheets[i].sheet);
	return ctx->names != NULL;
}

/* exported function documented in libcss/select.h */
bool css_select_targets_add_name(css_select_targets *targets,
		css_select_ctx *ctx, lwc_string *name, css_select_target kind)
{
	return need_names(ctx) && css__name_index_find(ctx->names, targets,
			name, kind);
}

/* exported function documented in libcss/select.h */
bool css_select_targets_add_attribute(css_select_targets *targets,
		css_select_ctx *ctx, lwc_string *name, const char *old,
		const char *now)
{
	return need_names(ctx) && css__name_index_find_attribute(ctx->names,
			targets, name, old, now);
}

/* exported function documented in libcss/select.h */
bool css_select_name_is_beside(css_select_ctx *ctx, lwc_string *name,
		css_select_target kind)
{
	return need_names(ctx) == false || css__name_index_is_beside(
			ctx->names, name, kind, NULL, NULL);
}

/* exported function documented in libcss/select.h */
bool css_select_attribute_is_beside(css_select_ctx *ctx, lwc_string *name,
		const char *old, const char *now)
{
	return need_names(ctx) == false || css__name_index_is_beside(
			ctx->names, name, CSS_TARGET_ATTRIBUTE, old, now);
}

/* exported function documented in libcss/select.h */
bool css_select_targets_add_siblings(css_select_targets *targets,
		css_select_ctx *ctx)
{
	return need_names(ctx) && css__name_index_find_siblings(ctx->names,
			targets);
}

/* Exported function documented in libcss/select.h */
bool css_select_ctx_typed_property(const css_select_ctx *ctx, uint32_t index,
		lwc_string **name, lwc_string **syntax)
{
	if (ctx == NULL || index >= ctx->registry.count)
		return false;
	*name = ctx->registry.item[index].name;
	*syntax = ctx->registry.item[index].syntax;
	return true;
}

/**
 * Count the number of top-level sheets in a selection context
 *
 * \param ctx    Context to consider
 * \param count  Pointer to location to receive count of sheets
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_ctx_count_sheets(css_select_ctx *ctx, uint32_t *count)
{
	if (ctx == NULL || count == NULL)
		return CSS_BADPARM;

	*count = ctx->n_sheets;

	return CSS_OK;
}

/**
 * Retrieve a sheet from a selection context
 *
 * \param ctx    Context to look in
 * \param index  Index in context to look
 * \param sheet  Pointer to location to receive sheet
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_ctx_get_sheet(css_select_ctx *ctx, uint32_t index,
		const css_stylesheet **sheet)
{
	if (ctx == NULL || sheet == NULL)
		return CSS_BADPARM;

	if (index > ctx->n_sheets)
		return CSS_INVALID;

	*sheet = ctx->sheets[index].sheet;

	return CSS_OK;
}


/**
 * Create a default style on the selection context
 *
 * \param ctx		Context to create default style in
 * \param handler	Dispatch table of handler functions
 * \param pw		Client-specific private data for handler functions
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error css__select_ctx_create_default_style(css_select_ctx *ctx,
		css_select_handler *handler, void *pw)
{
	css_computed_style *style;
	css_error error;

	/* Need to construct the default style */
	error = css__computed_style_create(&style, ctx->calc);
	if (error != CSS_OK)
		return error;

	error = css__computed_style_initialise(style, handler, pw);
	if (error != CSS_OK) {
		css_computed_style_destroy(style);
		return error;
	}

	/* Neither create nor initialise intern the style, so intern it now */
	error = css__arena_intern_style(&style);
	if (error != CSS_OK)
		return error;

	/* Store it on the ctx */
	ctx->default_style = style;

	return CSS_OK;
}


/**
 * Get a default style, e.g. for an implied element's anonymous box
 *
 * \param ctx		Selection context (used to avoid recreating default)
 * \param handler	Dispatch table of handler functions
 * \param pw		Client-specific private data for handler functions
 * \param style		Pointer to location to receive default style
 * \return CSS_OK on success, appropriate error otherwise.
 */
css_error css_select_default_style(css_select_ctx *ctx,
		css_select_handler *handler, void *pw,
		css_computed_style **style)
{
	css_error error;

	if (ctx == NULL || style == NULL || handler == NULL ||
			handler->handler_version !=
					CSS_SELECT_HANDLER_VERSION_1)
		return CSS_BADPARM;

	/* Ensure the ctx has a default style */
	if (ctx->default_style == NULL) {
		error = css__select_ctx_create_default_style(ctx, handler, pw);
		if (error != CSS_OK) {
			return error;
		}
	}

	/* Pass a ref back to the client */
	*style = css__computed_style_ref(ctx->default_style);
	return CSS_OK;
}


/** Add the hash of a string without regard to upper and lower case. */
static bool add_to_bloom(css_bloom *bloom, lwc_string *string)
{
	lwc_hash hash;

	if (string == NULL)
		return true;
	if (lwc_string_caseless_hash_value(string, &hash) != lwc_error_ok)
		return false;
	css_bloom_add_hash(bloom, hash);
	return true;
}

/* exported function documented in libcss/select.h */
void css_select_node_data_add_name(void *libcss_node_data, lwc_string *name)
{
	struct css_node_data *node_data = libcss_node_data;

	if (add_to_bloom(node_data->own_bloom, name) == false)
		memset(node_data->own_bloom, 0xff,
				sizeof(node_data->own_bloom));
}

/**
 * Get a bloom filter for the parent node
 *
 * If the parent has lost its filter in a change of the document, it gets a new
 * one from its name, its id, its classes and the filter of its own parent.
 *
 * \param parent        Parent node to get bloom filter for, or NULL
 * \param handler       Dispatch table of handler functions
 * \param pw            Client-specific private data for handler functions
 * \param parent_bloom  Updated to parent bloom to use. The parent's node data
 *                      owns it.
 * \return CSS_OK on success, or appropriate error otherwise.
 */
static css_error css__get_parent_bloom(void *parent,
		css_select_handler *handler, void *pw,
		css_bloom **parent_bloom)
{
	struct css_node_data *node_data = NULL;
	css_bloom *outer;
	css_qname name = { NULL, NULL };
	lwc_string *id = NULL, **classes = NULL;
	uint32_t i, n_classes = 0;
	void *above = NULL;
	css_error error;
	bool ok;

	*parent_bloom = css__get_empty_bloom();
	if (parent == NULL)
		return CSS_OK;
	error = handler->get_libcss_node_data(pw, parent,
			(void **) (void *) &node_data);
	if (error != CSS_OK)
		return error;
	if (node_data != NULL && node_data->bloom != NULL) {
		*parent_bloom = node_data->bloom;
		return CSS_OK;
	}
	*parent_bloom = full_bloom();
	if (node_data != NULL)
		return CSS_OK;

	error = handler->parent_node(pw, parent, &above);
	if (error == CSS_OK)
		error = css__get_parent_bloom(above, handler, pw, &outer);
	if (error == CSS_OK)
		error = css__create_node_data(&node_data);
	if (error != CSS_OK)
		return error;
	error = handler->node_name(pw, parent, &name);
	if (error == CSS_OK)
		error = handler->node_id(pw, parent, &id);
	if (error == CSS_OK)
		error = handler->node_classes(pw, parent, &classes,
				&n_classes);
	ok = error == CSS_OK && add_to_bloom(node_data->own_bloom, name.name)
			&& add_to_bloom(node_data->own_bloom, id);
	for (i = 0; i < n_classes; i++) {
		ok = ok && add_to_bloom(node_data->own_bloom, classes[i]);
		lwc_string_unref(classes[i]);
	}
	if (id != NULL)
		lwc_string_unref(id);
	if (name.ns != NULL)
		lwc_string_unref(name.ns);
	if (name.name != NULL)
		lwc_string_unref(name.name);
	if (ok) {
		css_bloom_merge(outer, node_data->own_bloom);
		node_data->bloom = node_data->own_bloom;
		error = handler->set_libcss_node_data(pw, parent, node_data);
	}
	if (ok == false || error != CSS_OK) {
		css__destroy_node_data(node_data);
		return error;
	}
	*parent_bloom = node_data->bloom;

	return CSS_OK;
}

static css_error css__create_node_bloom(
		css_bloom **node_bloom, css_select_state *state)
{
	css_error error;
	css_bloom *bloom = state->node_data->own_bloom;
	lwc_hash hash;

	*node_bloom = NULL;

	/* Add node name to bloom */
	if (lwc_string_caseless_hash_value(state->element.name,
			&hash) != lwc_error_ok) {
		error = CSS_NOMEM;
		goto cleanup;
	}
	css_bloom_add_hash(bloom, hash);

	/* Add id name to bloom */
	if (state->id != NULL) {
		if (lwc_string_caseless_hash_value(state->id,
				&hash) != lwc_error_ok) {
			error = CSS_NOMEM;
			goto cleanup;
		}
		css_bloom_add_hash(bloom, hash);
	}

	/* Add class names to bloom */
	if (state->classes != NULL) {
		for (uint32_t i = 0; i < state->n_classes; i++) {
			lwc_string *s = state->classes[i];
			if (lwc_string_caseless_hash_value(s,
					&hash) != lwc_error_ok) {
				error = CSS_NOMEM;
				goto cleanup;
			}
			css_bloom_add_hash(bloom, hash);
		}
	}

	/* Merge parent bloom into node bloom */
	css_bloom_merge(state->node_data->bloom, bloom);
	*node_bloom = bloom;

	return CSS_OK;

cleanup:
	return error;
}

/**
 * Set a node's data
 *
 * \param node     Node to set node data for
 * \param state    Selection state for node
 * \param handler  Dispatch table of handler functions
 * \param pw       Client-specific private data for handler functions
 * \return CSS_OK on success, appropriate error otherwise.
 */
static css_error css__set_node_data(void *node, css_select_state *state,
		css_select_handler *handler, void *pw)
{
	int i;
	css_error error;
	css_bloom *bloom;
	css_select_results *results;

	struct css_node_data *node_data = state->node_data;

	/* Set node bloom filter */
	error = css__create_node_bloom(&bloom, state);
	if (error != CSS_OK) {
		return error;
	}
	node_data->bloom = bloom;

	/* Set selection results */
	results = state->results;
	for (i = 0; i < CSS_PSEUDO_ELEMENT_COUNT; i++) {
		node_data->partial.styles[i] =
				css__computed_style_ref(results->styles[i]);
	}

	error = handler->set_libcss_node_data(pw, node, node_data);
	if (error != CSS_OK) {
		css__destroy_node_data(node_data);
		state->node_data = NULL;
		return error;
	}

	state->node_data = NULL;

	return CSS_OK;
}


/** The releationship of a share candidate node to the selection node. */
enum share_candidate_type {
	CANDIDATE_SIBLING,
	CANDIDATE_COUSIN,
};


/**
 * Get node_data for candidate node if we can reuse its style.
 *
 * \param[in]  state                 The selection state for current node.
 * \param[in]  share_candidate_node  The node to test id and classes of.
 * \param[in]  type                  The candidate's relation to selection node.
 * \param[out] sharable_node_data    Returns node_data or NULL.
 * \return CSS_OK on success, appropriate error otherwise.
 */
static css_error css_select_style__get_sharable_node_data_for_candidate(
		css_select_state *state,
		void *share_candidate_node,
		enum share_candidate_type type,
		struct css_node_data **sharable_node_data)
{
	css_error error;
	lwc_string *share_candidate_id;
	uint32_t share_candidate_n_classes;
	lwc_string **share_candidate_classes;
	struct css_node_data *node_data;

	UNUSED(type);

	*sharable_node_data = NULL;

	/* We get the candidate node data first, as if it has none, we can't
	 * share its data anyway.
	 * Hideous casting to avoid warnings on all platforms we build for. */
	error = state->handler->get_libcss_node_data(state->pw,
			share_candidate_node, (void **) (void *) &node_data);
	if (error != CSS_OK || node_data == NULL) {
#ifdef DEBUG_STYLE_SHARING
		printf("      \t%s\tno share: no candidate node data\n",
				lwc_string_data(state->element.name));
#endif
		return error;
	}

	if ((node_data->flags & CSS_NODE_FLAGS_USES_VARIABLES) &&
			node_data->parent_variables !=
					state->parent_variables) {
		return CSS_OK;
	}

	/* If one node has hints and other doesn't then can't share */
	if ((node_data->flags & CSS_NODE_FLAGS_HAS_HINTS) !=
			(state->node_data->flags & CSS_NODE_FLAGS_HAS_HINTS)) {
#ifdef DEBUG_STYLE_SHARING
		printf("      \t%s\tno share: have hints mismatch\n",
				lwc_string_data(state->element.name));
#endif
		return CSS_OK;
	}

	/* If the node and candidate node had different pseudo classes, we
	 * can't share. */
	if ((node_data->flags & CSS_NODE_FLAGS__PSEUDO_CLASSES_MASK) !=
			(state->node_data->flags &
					CSS_NODE_FLAGS__PSEUDO_CLASSES_MASK)) {
#ifdef DEBUG_STYLE_SHARING
		printf("      \t%s\tno share: different pseudo classes\n",
				lwc_string_data(state->element.name));
#endif
		return CSS_OK;

	}

	/* If the node was affected by attribute or pseudo class rules,
	 * or had an inline style, it's not a candidate for sharing */
	if (node_data->flags & (
			CSS_NODE_FLAGS_TAINT_PSEUDO_CLASS |
			CSS_NODE_FLAGS_TAINT_ATTRIBUTE |
			CSS_NODE_FLAGS_TAINT_SIBLING |
			CSS_NODE_FLAGS_HAS_INLINE_STYLE)) {
#ifdef DEBUG_STYLE_SHARING
		printf("      \t%s\tno share: candidate flags: %s%s%s%s\n",
				lwc_string_data(state->element.name),
				(node_data->flags &
					CSS_NODE_FLAGS_TAINT_PSEUDO_CLASS) ?
						"PSEUDOCLASS" : "",
				(node_data->flags &
					CSS_NODE_FLAGS_TAINT_ATTRIBUTE) ?
						" ATTRIBUTE" : "",
				(node_data->flags &
					CSS_NODE_FLAGS_TAINT_SIBLING) ?
						" SIBLING" : "",
				(node_data->flags &
					CSS_NODE_FLAGS_HAS_INLINE_STYLE) ?
						" INLINE_STYLE" : "");
#endif
		return CSS_OK;
	}

	/* Check candidate ID doesn't prevent sharing */
	error = state->handler->node_id(state->pw,
			share_candidate_node,
			&share_candidate_id);
	if (error != CSS_OK) {
		return error;

	} else if (share_candidate_id != NULL) {
		lwc_string_unref(share_candidate_id);
#ifdef DEBUG_STYLE_SHARING
		printf("      \t%s\tno share: candidate id\n",
				lwc_string_data(state->element.name));
#endif
		return CSS_OK;
	}

	/* Check candidate classes don't prevent sharing */
	error = state->handler->node_classes(state->pw,
			share_candidate_node,
			&share_candidate_classes,
			&share_candidate_n_classes);
	if (error != CSS_OK) {
		return error;
	}

	if (state->n_classes != share_candidate_n_classes) {
#ifdef DEBUG_STYLE_SHARING
		printf("      \t%s\tno share: class count mismatch\n",
				lwc_string_data(state->element.name));
#endif
		goto cleanup;
	}

	/* TODO: no need to care about the order, but it's simpler to
	 *       have an ordered match, and authors are more likely to be
	 *       consistent than  not. */
	for (uint32_t i = 0; i < share_candidate_n_classes; i++) {
		bool match;
		if (lwc_string_caseless_isequal(
				state->classes[i],
				share_candidate_classes[i],
				&match) == lwc_error_ok &&
				match == false) {
#ifdef DEBUG_STYLE_SHARING
			printf("      \t%s\tno share: class mismatch\n",
					lwc_string_data(state->element.name));
#endif
			goto cleanup;
		}
	}

	if (node_data->flags & CSS_NODE_FLAGS_HAS_HINTS) {
		/* TODO: check hints match.  For now, just prevent sharing */
#ifdef DEBUG_STYLE_SHARING
		printf("      \t%s\tno share: hints\n",
				lwc_string_data(state->element.name));
#endif
		goto cleanup;
	}

	*sharable_node_data = node_data;

cleanup:
	if (share_candidate_classes != NULL) {
		for (uint32_t i = 0; i < share_candidate_n_classes; i++) {
			lwc_string_unref(share_candidate_classes[i]);
		}
	}

	return CSS_OK;
}


/**
 * Get previous named cousin node.
 *
 * \param[in]  state       The selection state for current node.
 * \param[in]  node        The node to get the cousin of.
 * \param[out] cousin_out  Returns a cousin node or NULL.
 * \return CSS_OK on success or appropriate error otherwise.
 */
static css_error css_select_style__get_named_cousin(
		css_select_state *state, void *node,
		void **cousin_out)
{
	/* TODO:
	 *
	 * Consider cousin nodes; Go to parent's previous sibling's last child.
	 * The parent and the parent's sibling must be "similar".
	 */
	UNUSED(state);
	UNUSED(node);

	*cousin_out = NULL;

	return CSS_OK;
}


/**
 * Get node_data for any node that we can reuse the style for.
 *
 * This is an optimisation to needing to perform selection for a node,
 * by sharing the style for a previous node.
 *
 * \param[in]  node                Node we're selecting for.
 * \param[in]  state               The current selection state.
 * \param[out] sharable_node_data  Returns node_data or NULL.
 * \return CSS_OK on success or appropriate error otherwise.
 */
static css_error css_select_style__get_sharable_node_data(
		void *node, css_select_state *state,
		struct css_node_data **sharable_node_data)
{
	css_error error;
	enum share_candidate_type type = CANDIDATE_SIBLING;
	int tries;

	*sharable_node_data = NULL;

	/* TODO: move this test to caller? */
	if (state->id != NULL) {
		/* If the node has an ID can't share another node's style. */
		/* TODO: Consider whether this ID exists in the ID hash tables.
		 *       (If not, the ID cannot affect the node's style.)
		 *
		 *       Call css__selector_hash_find_by_id, for each sheet,
		 *       and if we get a non-NULL "matched" then return.
		 *
		 *       Check overhead is worth cost. */
#ifdef DEBUG_STYLE_SHARING
printf("      \t%s\tno share: node id (%s)\n", lwc_string_data(state->element.name), lwc_string_data(state->id));
#endif
		return CSS_OK;
	}
	if (state->node_data->flags & CSS_NODE_FLAGS_HAS_INLINE_STYLE) {
#ifdef DEBUG_STYLE_SHARING
printf("      \t%s\tno share: inline style\n");
#endif
		return CSS_OK;
	}

	for (tries = 0; tries < MANY_CANDIDATES; tries++) {
		void *share_candidate_node;

		/* Get previous sibling with same element name */
		error = state->handler->similar_sibling_node(state->pw,
				node, &state->element, &share_candidate_node);
		if (error != CSS_OK) {
			return error;
		} else {
			if (share_candidate_node == NULL) {
				error = css_select_style__get_named_cousin(
						state, node,
						&share_candidate_node);
				if (error != CSS_OK) {
					return error;
				} else {
					if (share_candidate_node == NULL) {
						break;
					}
				}
				type = CANDIDATE_COUSIN;
			}
		}

		/* Check whether we can share the candidate node's
		 * style.  We already know the element names match,
		 * check that candidate node's ID and class won't
		 * prevent sharing. */
		error = css_select_style__get_sharable_node_data_for_candidate(
				state, share_candidate_node,
				type, sharable_node_data);
		if (error != CSS_OK) {
			return error;
		}

		if (*sharable_node_data != NULL) {
			/* Found style date we can share */
			break;
		}

		/* Can't share with this; look for another */
		node = share_candidate_node;
	}

	return CSS_OK;
}


/**
 * Finalise a selection state, releasing any resources it owns
 *
 * \param[in] state  The selection state to finalise.
 */
static void css_select__finalise_selection_state(
		css_select_state *state)
{
	if (state->results != NULL) {
		css_select_results_destroy(state->results);
	}

	if (state->node_data != NULL) {
		/* Until it is set on the node, the data has the bloom filter
		 * of the parent, which owns it */
		state->node_data->bloom = NULL;
		css__destroy_node_data(state->node_data);
	}

	if (state->classes != NULL) {
		for (uint32_t i = 0; i < state->n_classes; i++) {
			lwc_string_unref(state->classes[i]);
		}
	}

	lwc_string_unref(state->id);
	lwc_string_unref(state->element.ns);
	lwc_string_unref(state->element.name);

	free(state->custom);
	free(state->references);
	if (state->matched != state->matched_first)
		free(state->matched);

	if (state->revert != NULL) {
		for (size_t i = 0; i < CSS_ORIGIN_AUTHOR; i++) {
			for (size_t j = 0; j < CSS_PSEUDO_ELEMENT_COUNT; j++) {
				if (state->revert[i].style[j] == NULL) {
					continue;
				}
				css_computed_style_destroy(
						state->revert[i].style[j]);
			}
		}
		free(state->revert);
	}
}


/**
 * Initialise a selection state.
 *
 * \param[in]  state         The selection state to initialise
 * \param[in]  node          The node we are selecting for.
 * \param[in]  parent        The node's parent node, or NULL.
 * \param[in]  media         The media specification we're selecting for.
 * \param[in]  unit_ctx      Unit conversion context.
 * \param[in]  handler       The client selection callback table.
 * \param[in]  pw            The client private data, passed out to callbacks.
 * \return CSS_OK or appropriate error otherwise.
 */
static css_error css_select__initialise_selection_state(
		css_select_state *state,
		void *node,
		void *parent,
		const css_media *media,
		const css_unit_ctx *unit_ctx,
		css_select_handler *handler,
		void *pw)
{
	css_error error;
	bool match;

	/* Set up the selection state */
	memset(state, 0, offsetof(css_select_state, props));
	state->node = node;
	state->media = media;
	state->unit_ctx = unit_ctx;
	state->handler = handler;
	state->pw = pw;
	state->matched = state->matched_first;
	state->matched_size = N_ELEMENTS(state->matched_first);
	state->next_reject = state->reject_cache +
			(N_ELEMENTS(state->reject_cache) - 1);

	/* Allocate the result set */
	state->results = calloc(1, sizeof(css_select_results));
	if (state->results == NULL) {
		return CSS_NOMEM;
	}

	error = css__create_node_data(&state->node_data);
	if (error != CSS_OK) {
		goto failed;
	}

	error = css__get_parent_bloom(parent, handler, pw,
			&state->node_data->bloom);
	if (error != CSS_OK) {
		goto failed;
	}

	/* Get node's name */
	error = handler->node_name(pw, node, &state->element);
	if (error != CSS_OK){
		goto failed;
	}

	/* Get node's ID, if any */
	error = handler->node_id(pw, node, &state->id);
	if (error != CSS_OK){
		goto failed;
	}

	/* Get node's classes, if any */
	error = handler->node_classes(pw, node,
			&state->classes, &state->n_classes);
	if (error != CSS_OK){
		goto failed;
	}

	/* Node pseudo classes */
	error = handler->node_is_link(pw, node, &match);
	if (error != CSS_OK){
		goto failed;
	} else if (match) {
		state->node_data->flags |= CSS_NODE_FLAGS_PSEUDO_CLASS_LINK;
	}

	error = handler->node_is_visited(pw, node, &match);
	if (error != CSS_OK){
		goto failed;
	} else if (match) {
		state->node_data->flags |= CSS_NODE_FLAGS_PSEUDO_CLASS_VISITED;
	}

	error = handler->node_is_hover(pw, node, &match);
	if (error != CSS_OK){
		goto failed;
	} else if (match) {
		state->node_data->flags |= CSS_NODE_FLAGS_PSEUDO_CLASS_HOVER;
	}

	error = handler->node_is_active(pw, node, &match);
	if (error != CSS_OK){
		goto failed;
	} else if (match) {
		state->node_data->flags |= CSS_NODE_FLAGS_PSEUDO_CLASS_ACTIVE;
	}

	error = handler->node_is_focus(pw, node, &match);
	if (error != CSS_OK){
		goto failed;
	} else if (match) {
		state->node_data->flags |= CSS_NODE_FLAGS_PSEUDO_CLASS_FOCUS;
	}

	return CSS_OK;

failed:
	css_select__finalise_selection_state(state);
	return error;
}

static css_error css__select_revert_property_to_origin(
		css_select_state *select_state,
		prop_state *prop_state,
		css_origin origin,
		enum css_pseudo_element pseudo,
		enum css_properties_e property)
{
	css_error error;

	if (select_state->results->styles[pseudo] == NULL) {
		return CSS_OK;
	}

	if (select_state->revert[origin].style[pseudo] == NULL) {
		return prop_dispatch[property].initial(select_state);
	}

	error = prop_dispatch[property].copy(
			select_state->revert[origin].style[pseudo],
			select_state->results->styles[pseudo]);
	if (error != CSS_OK) {
		return error;
	}

	*prop_state = select_state->revert[origin].props[property][pseudo];
	return CSS_OK;
}

static css_error css__select_revert_property(
		css_select_state *select_state,
		prop_state *prop_state,
		enum css_pseudo_element pseudo,
		enum css_properties_e property)
{
	css_error error;

	if (select_state->revert == NULL) {
		prop_state->explicit_default = FLAG_VALUE_UNSET;
		return CSS_OK;
	}

	switch (prop_state->origin) {
	case CSS_ORIGIN_AUTHOR:
		error = css__select_revert_property_to_origin(
				select_state, prop_state, CSS_ORIGIN_USER,
				pseudo, property);
		if (error != CSS_OK) {
			return error;
		}
		if (prop_state->explicit_default != FLAG_VALUE_REVERT) {
			break;
		}
		/* Fall-through */
	case CSS_ORIGIN_USER:
		error = css__select_revert_property_to_origin(
				select_state, prop_state, CSS_ORIGIN_UA,
				pseudo, property);
		if (error != CSS_OK) {
			return error;
		}
		if (prop_state->explicit_default != FLAG_VALUE_REVERT) {
			break;
		}
		/* Fall-through */
	case CSS_ORIGIN_UA:
		prop_state->explicit_default = FLAG_VALUE_UNSET;
		break;
	}

	return CSS_OK;
}

/**
 * Remember that the styles of a node depend on the variables of its parent.
 *
 * \param state  Selection state of the node
 */
static void note_variables(css_select_state *state)
{
	state->node_data->flags |= CSS_NODE_FLAGS_USES_VARIABLES;
	state->node_data->parent_variables =
			css__variables_ref(state->parent_variables);
}

/** Order custom properties by pseudo element, name and appearance */
static int compare_custom(const void *a, const void *b)
{
	const css_custom_declaration *x = a, *y = b;

	if (x->pseudo != y->pseudo)
		return x->pseudo < y->pseudo ? -1 : 1;
	if (x->variable.name != y->variable.name)
		return (uintptr_t) x->variable.name <
				(uintptr_t) y->variable.name ? -1 : 1;
	return x->order < y->order ? -1 : 1;
}

/** Test if a name is the one of a custom property or of a property of SVG */
static bool is_custom_name(lwc_string *name)
{
	const char *s = lwc_string_data(name);

	return strncmp(s, "animation-", 10) != 0 &&
			strncmp(s, "transition-", 11) != 0;
}

/**
 * Make the variables of a node or of one of its pseudo elements.
 *
 * \param state   Selection state, with the custom properties in order
 * \param pseudo  The pseudo element
 * \param parent  Variables to inherit, or NULL
 * \param result  Updated to the variables with a reference, or to NULL if
 *                nothing is declared
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error make_variables(css_select_state *state,
		css_pseudo_element pseudo, css_variables *parent,
		css_variables **result)
{
	css_custom_declaration *c = state->custom;
	css_custom_declaration *end = c + state->n_custom;
	css_variable *declared;
	uint32_t n = 0;
	css_error error = CSS_OK;

	*result = NULL;
	while (c < end && c->pseudo != pseudo)
		c++;
	if (c == end)
		return parent == NULL || parent->local == 0 ? CSS_OK :
				css__variables_create(parent, NULL, 0, result);

	declared = malloc((end - c) * sizeof(*declared));
	if (declared == NULL)
		return CSS_NOMEM;

	while (c < end && c->pseudo == pseudo) {
		css_custom_declaration *best = c++;

		if (is_custom_name(best->variable.name) == false)
			continue;
		for (; c < end && c->pseudo == pseudo && c->variable.name ==
				best->variable.name; c++) {
			if (outranks(&best->rank, c->rank.origin,
					c->rank.important,
					c->rank.specificity,
					c->rank.layer))
				best = c;
		}
		declared[n++] = best->variable;
	}

	if (n > 0)
		error = css__variables_create(parent, declared, n, result);
	free(declared);

	return error;
}

/**
 * Make the set of animation properties of a node or a pseudo element.
 *
 * \param state   Selection state, with the declarations in order
 * \param pseudo  The pseudo element
 * \param vars    Variables of the node
 * \param parent  Set of the parent, or NULL
 * \param result  Updated to the set with a reference, or to NULL if all
 *                values are initial
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error make_own(css_select_state *state, css_pseudo_element pseudo,
		const css_variables *vars, const css_variables *parent,
		css_variables **result)
{
	css_custom_declaration *c = state->custom, *best;
	css_custom_declaration *end = c + state->n_custom;
	css_variable declared[32];
	uint32_t i, n = 0;
	css_error error = CSS_OK;

	*result = NULL;
	while (c < end && n < 32) {
		best = c++;
		if (best->pseudo != pseudo ||
				is_custom_name(best->variable.name))
			continue;
		for (; c < end && c->pseudo == pseudo && c->variable.name ==
				best->variable.name; c++) {
			if (outranks(&best->rank, c->rank.origin,
					c->rank.important,
					c->rank.specificity,
					c->rank.layer))
				best = c;
		}
		declared[n].name = best->variable.name;
		declared[n].value = css__animation_compute(best->variable.name,
				best->variable.value, vars, parent);
		n += declared[n].value != NULL;
	}
	if (n > 0)
		error = css__variables_create(NULL, declared, n, result);
	for (i = 0; i < n; i++)
		lwc_string_unref(declared[i].value);

	return error;
}

/** Test if animation properties or variables need the style of the parent */
static bool needs_parent(const css_select_state *state)
{
	const css_custom_declaration *c;
	uint32_t i;

	if (state->n_references > 0)
		return true;
	for (i = 0; i < state->n_custom; i++) {
		c = &state->custom[i];
		if (is_custom_name(c->variable.name) ||
				lwc_string_data(c->variable.value)[0] == '-')
			return true;
	}
	return false;
}

/** Test if animation properties are inherited */
static bool inherits_animation(const css_select_state *state)
{
	const css_custom_declaration *c;
	uint32_t i;

	for (i = 0; i < state->n_custom; i++) {
		c = &state->custom[i];
		if (is_custom_name(c->variable.name) == false &&
				strcasecmp(lwc_string_data(c->variable.value),
				"inherit") == 0)
			return true;
	}
	return false;
}

/**
 * Take the look of the browser away from controls whose background or border a
 * page sets. The appearance they compute to is not changed for scripts.
 */
static void use_plain_look(css_select_state *state)
{
	static const uint16_t props[] = { CSS_PROP_BACKGROUND_COLOR,
			CSS_PROP_BACKGROUND_IMAGE, CSS_PROP_BACKGROUND_IMAGES,
			CSS_PROP_BACKGROUND_ATTACHMENT,
			CSS_PROP_BACKGROUND_POSITION,
			CSS_PROP_BACKGROUND_CLIP, CSS_PROP_BACKGROUND_ORIGIN,
			CSS_PROP_BACKGROUND_SIZE, CSS_PROP_BACKGROUND_POSITIONS,
			CSS_PROP_BORDER_TOP_LEFT_RADIUS,
			CSS_PROP_BORDER_TOP_RIGHT_RADIUS,
			CSS_PROP_BORDER_BOTTOM_LEFT_RADIUS,
			CSS_PROP_BORDER_BOTTOM_RIGHT_RADIUS,
			CSS_PROP_BORDER_TOP_COLOR, CSS_PROP_BORDER_RIGHT_COLOR,
			CSS_PROP_BORDER_BOTTOM_COLOR,
			CSS_PROP_BORDER_LEFT_COLOR, CSS_PROP_BORDER_TOP_STYLE,
			CSS_PROP_BORDER_RIGHT_STYLE,
			CSS_PROP_BORDER_BOTTOM_STYLE,
			CSS_PROP_BORDER_LEFT_STYLE, CSS_PROP_BORDER_TOP_WIDTH,
			CSS_PROP_BORDER_RIGHT_WIDTH,
			CSS_PROP_BORDER_BOTTOM_WIDTH,
			CSS_PROP_BORDER_LEFT_WIDTH,
			CSS_PROP_BORDER_IMAGE_SOURCE,
			CSS_PROP_BORDER_IMAGE_SLICE,
			CSS_PROP_BORDER_IMAGE_WIDTH,
			CSS_PROP_BORDER_IMAGE_OUTSET,
			CSS_PROP_BORDER_IMAGE_REPEAT };
	static const char *const names[] = { "progress", "meter", "input",
			"button", "select", "textarea" };
	const char *name = lwc_string_data(state->element.name);
	const prop_state *prop;
	lwc_string *plain, *look;
	size_t i;

	for (i = 0; i < sizeof(names) / sizeof(*names); i++)
		if (strcasecmp(name, names[i]) == 0)
			break;
	if (i == sizeof(names) / sizeof(*names))
		return;
	prop = &state->props[CSS_PROP_APPEARANCE][CSS_PSEUDO_ELEMENT_NONE];
	look = state->results->styles[CSS_PSEUDO_ELEMENT_NONE]->i.appearance;
	if (prop->set == false || look == NULL ||
			strcasecmp(lwc_string_data(look), "none") == 0)
		return;
	for (i = 0; i < sizeof(props) / sizeof(*props); i++) {
		prop = &state->props[props[i]][CSS_PSEUDO_ELEMENT_NONE];
		if (prop->set && prop->origin == CSS_ORIGIN_AUTHOR &&
				prop->explicit_default != FLAG_VALUE_REVERT)
			break;
	}
	if (i == sizeof(props) / sizeof(*props) ||
			lwc_intern_string("plain", 5, &plain) != lwc_error_ok)
		return;
	set_appearance(state->results->styles[CSS_PSEUDO_ELEMENT_NONE],
			1, plain);
	lwc_string_unref(plain);
}

/** Test if a property is color, which others can use. */
static bool is_colour_name(lwc_string *name)
{
	return lwc_string_length(name) == 5 && strncasecmp(
			lwc_string_data(name), "color", 5) == 0;
}

/**
 * Give the node its variables and its values that refer to variables.
 *
 * \param state  Selection state, after the cascade
 * \param own    Animation properties of the parent, or NULL
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error resolve_references(css_select_state *state,
		css_variables *own)
{
	css_variables *vars, *base = state->parent_variables;
	const css_style *style;
	css_container_units units = { .state = state };
	css_error error;
	uint32_t i, j;

	if (state->n_custom > 1)
		qsort(state->custom, state->n_custom, sizeof(*state->custom),
				compare_custom);

	for (j = CSS_PSEUDO_ELEMENT_NONE; j < CSS_PSEUDO_ELEMENT_COUNT; j++) {
		if (state->results->styles[j] == NULL)
			continue;

		state->current_pseudo = j;
		state->computed = state->results->styles[j];
		error = make_variables(state, j, base, &vars);
		if (error != CSS_OK)
			return error;
		state->results->styles[j]->variables = vars;
		if (vars == NULL)
			vars = base;
		if (j == CSS_PSEUDO_ELEMENT_NONE)
			base = vars;
		if (state->n_custom > 0) {
			error = make_own(state, j, vars, own,
					&state->results->styles[j]->own);
			if (error != CSS_OK)
				return error;
		}
		if (j == CSS_PSEUDO_ELEMENT_NONE)
			own = state->results->styles[j]->own;

		units.pseudo = j;
		units.known = false;
		for (i = 0; i < 2 * state->n_references; i++) {
			uint32_t at = i % state->n_references;
			css_reference_declaration *r = &state->references[at];

			if (r->pseudo != j || is_colour_name(r->property) !=
					(i < state->n_references))
				continue;
			error = css__declaration_resolve(r->sheet, r->property,
					r->value, vars, &units, &style);
			if (error != CSS_OK)
				return error;
			if (style == NULL)
				continue;
			state->resolving = at + 1;
			error = cascade_style(style, state);
			state->resolving = 0;
			if (error != CSS_OK)
				return error;
		}
	}

	return CSS_OK;
}

/**
 * Apply another inline style to an element or to a pseudo element that exists.
 *
 * \param state   Selection state
 * \param pseudo  The pseudo element
 * \param sheet   The inline style, or NULL
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error select_more(css_select_state *state,
		css_pseudo_element pseudo, const css_stylesheet *sheet)
{
	css_rule_selector *rule;

	if (sheet == NULL || state->results->styles[pseudo] == NULL ||
			sheet->rule_list == NULL ||
			sheet->rule_list->type != CSS_RULE_SELECTOR)
		return CSS_OK;
	rule = (css_rule_selector *) sheet->rule_list;
	if (rule->style == NULL)
		return CSS_OK;
	state->current_pseudo = pseudo;
	state->computed = state->results->styles[pseudo];
	state->current_origin = CSS_ORIGIN_AUTHOR;
	state->current_specificity = UINT32_MAX;
	state->current_layer = state->own_layer + CSS_NO_LAYER;

	return cascade_style(rule->style, state);
}

/**
 * Select a style for the given node
 *
 * \param ctx             Selection context to use
 * \param node            Node to select style for
 * \param unit_ctx        Context for length unit conversions.
 * \param media           Currently active media specification
 * \param inline_style    Corresponding inline style for node, or NULL
 * \param parent_style    Composed style of the parent, or NULL for the root
 * \param handler         Dispatch table of handler functions
 * \param pw              Client-specific private data for handler functions
 * \param result          Pointer to location to receive result set
 * \return CSS_OK on success, appropriate error otherwise.
 *
 * In computing the style, only the custom properties of the parent node's
 * style are used. Therefore, the resultant computed style is not ready for
 * immediate use, as some properties may be marked as inherited.
 * Use css_computed_style_compose() to obtain a fully computed style.
 *
 * This two-step approach to style computation is designed to allow
 * the client to store the partially computed style and efficiently
 * update the fully computed style for a node when layout changes.
 */
css_error css_select_style(css_select_ctx *ctx, void *node,
		const css_unit_ctx *unit_ctx,
		const css_media *media, const css_stylesheet *inline_style,
		const css_computed_style *parent_style,
		css_select_handler *handler, void *pw,
		css_select_results **result)
{
	return select_style(ctx, node, unit_ctx, media, inline_style,
			parent_style, handler, pw, CSS_PLAIN_SIDES, NULL, result);
}

/**
 * Give the cascade layers their order, if that is not done yet.
 *
 * \param ctx       Selection context with layers
 * \param unit_ctx  Context for length unit conversions
 * \param media     Currently active media
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error order_layers(css_select_ctx *ctx,
		const css_unit_ctx *unit_ctx, const css_media *media)
{
	css_layer_scan scan = { unit_ctx, media, &ctx->str, NULL, 0, 0,
			CSS_OK };
	int step;
	uint32_t i;

	if (layer_owner == ctx && ctx->layer_media.type == media->type &&
			ctx->layer_media.width == media->width &&
			ctx->layer_media.height == media->height)
		return CSS_OK;

	for (step = 0; step < 2 && scan.error == CSS_OK; step++) {
		for (i = 0; i < ctx->n_sheets; i++) {
			const css_select_sheet *s = &ctx->sheets[i];

			if (s->origin != CSS_ORIGIN_AUTHOR ||
					s->sheet->disabled ||
					mq__list_match(s->media, unit_ctx,
					media, &ctx->str) == false)
				continue;
			(step == 0 ? css__layers_find : css__layers_note)(
					&scan, (css_stylesheet *) s->sheet);
		}
		if (step == 0 && scan.error == CSS_OK && scan.count > 0)
			css__layers_order(&scan);
	}
	css__layers_done(&scan);
	ctx->layer_media = *media;
	layer_owner = ctx;

	return scan.error;
}

/**
 * Find the properties whose winner says 'revert-layer', and leave out the
 * layer of that winner.
 *
 * \param state   Selection state, after the cascade
 * \param limits  The layers left out so far, or NULL
 * \return New layers to leave out, or NULL if there are none
 */
static css_layer_limits *get_limits(css_select_state *state,
		css_layer_limits *limits)
{
	css_layer_limits *found = NULL;
	const prop_state *prop;
	uint32_t i, j;

	for (i = 0; i < CSS_N_PROPERTIES; i++) {
		for (j = 0; j < CSS_PSEUDO_ELEMENT_COUNT; j++) {
			prop = &state->props[i][j];
			if (prop->explicit_default != FLAG_VALUE_REVERT_LAYER)
				continue;
			if (found == NULL)
				found = calloc(1, sizeof(*found));
			if (found == NULL)
				return NULL;
			if (limits != NULL && (void *) found != (void *) limits)
				memcpy(found, limits, sizeof(*found));
			limits = found;
			(*found)[i][j] = prop->specificity == UINT32_MAX ?
					state->own_layer + CSS_NO_LAYER + 1 :
					prop->layer;
			if ((*found)[i][j] == 0)
				(*found)[i][j] = 1;
		}
	}
	return found;
}

/**
 * Get ready for the rules of a sheet.
 *
 * \param state    Selection state
 * \param sheet    The sheet
 * \param plain    What to use for sheets that apply in all trees
 * \param trees    Trees whose rules can apply to the element
 * \param n_trees  Their number
 * \return false if the rules of the sheet can't apply to the element
 */
static bool use_tree(css_select_state *state, const css_select_sheet *sheet,
		const css_tree *plain, const css_tree *trees, uint32_t n_trees)
{
	const css_tree *tree = plain;
	uint32_t i = 0;

	if (sheet->origin == CSS_ORIGIN_AUTHOR) {
		while (i < n_trees && trees[i].root != sheet->root)
			i++;
		if (i == n_trees)
			return false;
		tree = &trees[i];
	}
	if (state->tree != tree)
		state->next_reject = state->reject_cache +
				(N_ELEMENTS(state->reject_cache) - 1);
	state->tree = tree;
	state->host = tree->host;
	state->tree_layer = n_trees == 1 && tree->relation == CSS_TREE_OWN ?
			state->own_layer : (CSS_MAX_TREES - 1 - i) *
			CSS_TREE_LAYERS;
	state->current_layer = state->tree_layer + CSS_NO_LAYER;
	return true;
}

/** Select a style, with the logical sides for a way of the text. */
/** Forget the declarations of another element. */
static void clear_props(css_select_state *state)
{
	memset(state->props, 0, sizeof(state->props));
}

static css_error select_style(css_select_ctx *ctx, void *node,
		const css_unit_ctx *unit_ctx,
		const css_media *media, const css_stylesheet *inline_style,
		const css_computed_style *parent_style,
		css_select_handler *handler, void *pw, unsigned int sides,
		css_layer_limits *limits, css_select_results **result)
{
	css_origin origin = CSS_ORIGIN_UA;
	uint32_t i, j, nhints = 0;
	css_error error;
	css_select_state state;
	css_hint *hints = NULL;
	void *parent = NULL;
	struct css_node_data *share;
	css_layer_limits *more_limits;
	css_tree trees[CSS_MAX_TREES] = { { .root = NULL } };
	const css_tree plain = { .root = NULL };
	uint32_t n_trees = 1;
	bool alone = false;
	css_matched_key key;
	css_node_flags flags;

	if (ctx == NULL || node == NULL || result == NULL || handler == NULL ||
	    handler->handler_version != CSS_SELECT_HANDLER_VERSION_1)
		return CSS_BADPARM;

	error = handler->parent_node(pw, node, &parent);
	if (error != CSS_OK)
		return error;

	error = css_select__initialise_selection_state(
			&state, node, parent, media, unit_ctx, handler, pw);
	if (error != CSS_OK)
		return error;
	if (parent_style != NULL) {
		state.parent_variables = parent_style->variables;
		if (parent == NULL)
			parent = node;
	}
	state.sides = sides;
	state.limits = limits;
	state.uses_layers = ctx->uses_layers;
	state.current_layer = CSS_NO_LAYER;
	if (handler->node_trees != NULL) {
		error = handler->node_trees(pw, node, trees, &n_trees, &alone);
		if (error != CSS_OK)
			goto cleanup;
		if (alone)
			state.node_data->flags |= CSS_NODE_FLAGS_TAINT_ATTRIBUTE;
		for (i = 0; i < n_trees; i++)
			if (trees[i].relation == CSS_TREE_OWN)
				state.own_layer = (CSS_MAX_TREES - 1 - i) *
						CSS_TREE_LAYERS;
	}
	if (ctx->uses_layers) {
		error = order_layers(ctx, unit_ctx, media);
		if (error != CSS_OK)
			goto cleanup;
	}

	state.parent_style = parent_style;
	state.calc = ctx->calc;
	if (ctx->uses_properties)
		error = fill_registry(ctx, &state);
	if (error != CSS_OK)
		goto cleanup;
	css__registry_use(&ctx->registry, &state, ctx->n_sheets > 0 ?
			(css_stylesheet *) ctx->sheets[0].sheet : NULL);

	/* Fetch presentational hints */
	error = handler->node_presentational_hint(pw, node, &nhints, &hints);
	if (error != CSS_OK)
		goto cleanup;
	if (nhints > 0) {
		state.node_data->flags |= CSS_NODE_FLAGS_HAS_HINTS;
	}

	if (inline_style != NULL) {
		state.node_data->flags |= CSS_NODE_FLAGS_HAS_INLINE_STYLE;
	}

	/* Check if we can share another node's style */
	share = NULL;
	if (alone == false)
		error = css_select_style__get_sharable_node_data(node, &state,
				&share);
	if (error != CSS_OK) {
		goto cleanup;
	} else if (share != NULL) {
		css_computed_style **styles = share->partial.styles;
		for (i = 0; i < CSS_PSEUDO_ELEMENT_COUNT; i++) {
			state.results->styles[i] =
					css__computed_style_ref(styles[i]);
		}
		if (share->flags & CSS_NODE_FLAGS_USES_VARIABLES)
			note_variables(&state);
#ifdef DEBUG_STYLE_SHARING
		printf("style:\t%s\tSHARED!\n",
				lwc_string_data(state.element.name));
#endif
		goto complete;
	}
#ifdef DEBUG_STYLE_SHARING
	printf("style:\t%s\tSELECTED\n", lwc_string_data(state.element.name));
#endif

	/* Not sharing; need to select. */
	if (ctx->uses_revert ||
			(inline_style != NULL && inline_style->uses_revert)) {
		/* Need to track UA and USER origin styles for revert. */
		state.revert = calloc(CSS_ORIGIN_AUTHOR, sizeof(*state.revert));
		if (state.revert == NULL) {
			error = CSS_NOMEM;
			goto cleanup;
		}
	}

	/* The same rules give the same styles below the same parent */
	state.collecting = parent_style != NULL && parent_style->count > 0 &&
			inline_style == NULL && nhints == 0 &&
			limits == NULL && ctx->uses_revert == false;
	if (state.collecting)
		css__matched_use(unit_ctx, media);
	else
		clear_props(&state);

	/* Base element style is guaranteed to exist
	 */
	if (state.collecting == false)
		error = css__computed_style_create(&state.results->styles[
				CSS_PSEUDO_ELEMENT_NONE], ctx->calc);
	if (error != CSS_OK) {
		goto cleanup;
	}

	/* Apply any hints */
	if (nhints > 0) {
		/* Ensure that the appropriate computed style exists */
		struct css_computed_style *computed_style =
				state.results->styles[CSS_PSEUDO_ELEMENT_NONE];
		state.computed = computed_style;

		for (i = 0; i < nhints; i++) {
			error = set_hint(&state, &hints[i]);
			if (error != CSS_OK)
				goto cleanup;
		}
	}

	/* Iterate through the top-level stylesheets, selecting styles
	 * from those which apply to our current media requirements and
	 * are not disabled */
	if (ctx->n_sheets > 0) {
		origin = ctx->sheets[0].origin;
	}
	for (i = 0; i < ctx->n_sheets; i++) {
		const css_select_sheet s = ctx->sheets[i];

		if (state.revert != NULL && s.origin != origin) {
			for (j = 0; j < CSS_PSEUDO_ELEMENT_COUNT; j++) {
				if (state.results->styles[j] == NULL) {
					continue;
				}
				error = css__computed_style_clone(
						state.results->styles[j],
						&state.revert[origin].style[j]);
				if (error != CSS_OK) {
					goto cleanup;
				}
				memcpy(state.revert[origin].props,
				       state.props, sizeof(state.props));
			}
			origin = s.origin;
		}

		if (use_tree(&state, &s, &plain, trees, n_trees) &&
				mq__list_match(s.media, unit_ctx, media,
				&ctx->str) && s.sheet->disabled == false) {
			state.owner = s.owner;
			error = select_from_sheet(ctx, s.sheet,
					s.origin, &state);
			if (error != CSS_OK)
				goto cleanup;
		}
	}

	if (state.collecting) {
		key = (css_matched_key) {
			.ctx = ctx,
			.parent = parent_style,
			.name = state.element.name,
			.sides = sides,
			.own_layer = state.own_layer,
			.rule = state.matched,
			.n_rules = state.n_matched
		};
		if (css__matched_find(&key, state.results, &flags)) {
			state.node_data->flags |= flags;
			if (flags & CSS_NODE_FLAGS_USES_VARIABLES)
				note_variables(&state);
			goto complete;
		}
		clear_props(&state);
		error = css__computed_style_create(&state.results->styles[
				CSS_PSEUDO_ELEMENT_NONE], ctx->calc);
		if (error == CSS_OK)
			error = use_collected(ctx, &state);
		if (error != CSS_OK)
			goto cleanup;
	}

	/* Consider any inline style for the node */
	if (inline_style != NULL) {
		css_rule_selector *sel =
				(css_rule_selector *) inline_style->rule_list;

		/* Sanity check style */
		if (inline_style->rule_count != 1 ||
			inline_style->rule_list->type != CSS_RULE_SELECTOR ||
				inline_style->rule_list->items != 0) {
			error = CSS_INVALID;
			goto cleanup;
		}

		/* No bytecode if input was empty or wholly invalid */
		if (sel->style != NULL) {
			/* Inline style applies to base element only */
			state.current_pseudo = CSS_PSEUDO_ELEMENT_NONE;
			state.computed = state.results->styles[
					CSS_PSEUDO_ELEMENT_NONE];

			/* The inline style outranks every author rule of the
			 * same importance (CSS Cascade 4 6.4.4). */
			state.current_origin = CSS_ORIGIN_AUTHOR;
			state.current_specificity = UINT32_MAX;
			state.current_layer = state.own_layer +
					CSS_NO_LAYER;

			error = cascade_style(sel->style, &state);
			if (error != CSS_OK)
				goto cleanup;
		}
	}

	if (inline_style != NULL) {
		error = select_more(&state, CSS_PSEUDO_ELEMENT_NONE,
				inline_style->more[0]);
		if (error == CSS_OK)
			error = select_more(&state, CSS_PSEUDO_ELEMENT_BEFORE,
					inline_style->more[1]);
		if (error == CSS_OK)
			error = select_more(&state, CSS_PSEUDO_ELEMENT_AFTER,
					inline_style->more[2]);
		if (error != CSS_OK)
			goto cleanup;
	}

	if (state.n_custom > 0 || state.n_references > 0 ||
			(state.parent_variables != NULL &&
			state.parent_variables->local > 0)) {
		if (needs_parent(&state) || (state.parent_variables != NULL &&
				state.parent_variables->local > 0))
			note_variables(&state);
		if (inherits_animation(&state))
			state.node_data->flags |=
					CSS_NODE_FLAGS_TAINT_ATTRIBUTE;
		error = resolve_references(&state, parent_style != NULL ?
				parent_style->own : NULL);
		if (error != CSS_OK)
			goto cleanup;
	}

	if (state.logical != 0 && sides == CSS_PLAIN_SIDES)
		sides = find_sides(&state, parent_style);
	if (state.sides != sides && (state.logical > 1 ||
			sides >> 1 != CSS_WRITING_MODE_HORIZONTAL_TB)) {
		css_select__finalise_selection_state(&state);
		return select_style(ctx, node, unit_ctx, media, inline_style,
				parent_style, handler, pw, sides, limits,
				result);
	}

	if (state.reverts_layer) {
		more_limits = get_limits(&state, limits);
		if (more_limits != NULL) {
			css_select__finalise_selection_state(&state);
			error = select_style(ctx, node, unit_ctx, media,
					inline_style, parent_style, handler,
					pw, sides, more_limits, result);
			free(more_limits);
			return error;
		}
	}

	use_plain_look(&state);

	/* Fix up any remaining unset properties. */

	/* Base element */
	state.current_pseudo = CSS_PSEUDO_ELEMENT_NONE;
	state.computed = state.results->styles[CSS_PSEUDO_ELEMENT_NONE];
	for (i = 0; i < CSS_N_PROPERTIES; i++) {
		prop_state *prop = &state.props[i][CSS_PSEUDO_ELEMENT_NONE];

		if (prop->explicit_default == FLAG_VALUE_REVERT) {
			error = css__select_revert_property(&state, prop,
					CSS_PSEUDO_ELEMENT_NONE, i);
			if (error != CSS_OK) {
				goto cleanup;
			}
		}

		if (prop->explicit_default == FLAG_VALUE_UNSET) {
			if (prop_dispatch[i].inherited == true) {
				prop->explicit_default = FLAG_VALUE_INHERIT;
			} else {
				prop->explicit_default = FLAG_VALUE_INITIAL;
			}
		}

		/* If the property is still unset or it's set to inherit
		 * and we're the root element, then set it to its initial
		 * value. */
		if (prop->explicit_default == FLAG_VALUE_INITIAL ||
				prop->set == false ||
				(parent == NULL &&
				prop->explicit_default == FLAG_VALUE_INHERIT)) {
			error = set_initial(&state, i,
					CSS_PSEUDO_ELEMENT_NONE, parent);
			if (error != CSS_OK)
				goto cleanup;
		}
	}

	/* Pseudo elements, if any */
	for (j = CSS_PSEUDO_ELEMENT_NONE + 1; j < CSS_PSEUDO_ELEMENT_COUNT; j++) {
		state.current_pseudo = j;
		state.computed = state.results->styles[j];

		/* Skip non-existent pseudo elements */
		if (state.computed == NULL)
			continue;

		for (i = 0; i < CSS_N_PROPERTIES; i++) {
			prop_state *prop = &state.props[i][j];

			if (prop->explicit_default == FLAG_VALUE_REVERT) {
				error = css__select_revert_property(&state,
						prop, j, i);
				if (error != CSS_OK) {
					goto cleanup;
				}
			}

			if (prop->explicit_default == FLAG_VALUE_UNSET) {
				if (prop_dispatch[i].inherited == true) {
					prop->explicit_default = FLAG_VALUE_INHERIT;
				} else {
					prop->explicit_default = FLAG_VALUE_INITIAL;
				}
			}

			/* If the property is still unset then set it
			 * to its initial value. */
			if (prop->explicit_default == FLAG_VALUE_INITIAL ||
					prop->set == false) {
				error = set_initial(&state, i, j, parent);
				if (error != CSS_OK)
					goto cleanup;
			}
		}
	}

	/* If this is the root element, then we must ensure that all
	 * length values are absolute, display and float are correctly
	 * computed, and the default border-{top,right,bottom,left}-color
	 * is set to the computed value of color. */
	if (parent == NULL) {
		/* Only compute absolute values for the base element */
		error = css__compute_absolute_values(NULL,
				state.results->styles[CSS_PSEUDO_ELEMENT_NONE],
				unit_ctx);
		if (error != CSS_OK)
			goto cleanup;
	}

	/* Intern the partial computed styles */
	for (j = CSS_PSEUDO_ELEMENT_NONE; j < CSS_PSEUDO_ELEMENT_COUNT; j++) {
		/* Skip non-existent pseudo elements */
		if (state.results->styles[j] == NULL)
			continue;

		error = css__arena_intern_style(&state.results->styles[j]);
		if (error != CSS_OK) {
			goto cleanup;
		}
	}

	if (state.collecting && state.unsteady == false)
		css__matched_keep(&key, state.results, state.node_data->flags &
				(CSS_NODE_FLAGS_USES_VARIABLES |
				CSS_NODE_FLAGS_TAINT_ATTRIBUTE));

complete:
	error = css__set_node_data(node, &state, handler, pw);
	if (error != CSS_OK) {
		goto cleanup;
	}

	/* Steal the results from the selection state, so they don't get
	 * freed when the selection state is finalised */
	*result = state.results;
	state.results = NULL;

	error = CSS_OK;

cleanup:
	for (i = 0; i < nhints; i++) {
		if (hints[i].prop == CSS_PROP_TRANSFORM_ORIGIN)
			lwc_string_unref(hints[i].data.string);
		if (hints[i].prop != CSS_HINT_TEXT)
			continue;
		lwc_string_unref(hints[i].data.text.name);
		lwc_string_unref(hints[i].data.text.value);
	}
	css_select__finalise_selection_state(&state);

	return error;
}

/**
 * Destroy a selection result set
 *
 * \param results  Result set to destroy
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_results_destroy(css_select_results *results)
{
	uint32_t i;

	if (results == NULL)
		return CSS_BADPARM;

	for (i = 0; i < CSS_PSEUDO_ELEMENT_COUNT; i++) {
		if (results->styles[i] != NULL)
			css_computed_style_destroy(results->styles[i]);
	}

	free(results);

	return CSS_OK;
}

/* Exported function documented in libcss/select.h */
css_select_results *css_select_results_copy(css_select_results *results)
{
	css_select_results *copy = malloc(sizeof(*copy));
	uint32_t i;

	if (copy == NULL)
		return NULL;

	for (i = 0; i < CSS_PSEUDO_ELEMENT_COUNT; i++)
		copy->styles[i] = css__computed_style_ref(results->styles[i]);

	return copy;
}

/** Names of the properties, in the order of css_properties_e */
static const char *const property_names[CSS_N_PROPERTIES] = {
	"azimuth", "background-attachment", "background-color",
	"background-image", "background-position", "background-repeat",
	"border-collapse", "border-spacing", "border-top-color",
	"border-right-color", "border-bottom-color", "border-left-color",
	"border-top-style", "border-right-style", "border-bottom-style",
	"border-left-style", "border-top-width", "border-right-width",
	"border-bottom-width", "border-left-width", "bottom", "caption-side",
	"clear", "clip", "color", "content", "counter-increment",
	"counter-reset", "cue-after", "cue-before", "cursor", "direction",
	"display", "elevation", "empty-cells", "float", "font-family",
	"font-size", "font-style", "font-variant", "font-weight", "height",
	"left", "letter-spacing", "line-height", "list-style-image",
	"list-style-position", "list-style-type", "margin-top",
	"margin-right", "margin-bottom", "margin-left", "max-height",
	"max-width", "min-height", "min-width", "orphans", "outline-color",
	"outline-style", "outline-width", "overflow-x", "padding-top",
	"padding-right", "padding-bottom", "padding-left", "page-break-after",
	"page-break-before", "page-break-inside", "pause-after",
	"pause-before", "pitch-range", "pitch", "play-during", "position",
	"quotes", "richness", "right", "speak-header", "speak-numeral",
	"speak-punctuation", "speak", "speech-rate", "stress", "table-layout",
	"text-align", "text-decoration-line", "text-indent", "text-transform",
	"top", "unicode-bidi", "vertical-align", "visibility", "voice-family",
	"volume", "white-space-collapse", "widows", "width", "word-spacing", "z-index",
	"opacity", "break-after", "break-before", "break-inside",
	"column-count", "column-fill", "column-gap", "column-rule-color",
	"column-rule-style", "column-rule-width", "column-span",
	"column-width", "writing-mode", "overflow-y", "box-sizing",
	"align-content", "align-items", "align-self", "flex-basis",
	"flex-direction", "flex-grow", "flex-shrink", "flex-wrap",
	"justify-content", "order", "fill-opacity", "stroke-opacity",
	"row-gap", "text-shadow", "background-size", "background-origin",
	"background-clip", "border-top-left-radius",
	"border-top-right-radius", "border-bottom-right-radius",
	"border-bottom-left-radius", "box-shadow", "background-image",
	"background-position", "background-repeat", "grid-template-columns",
	"grid-template-rows", "grid-template-areas", "grid-auto-columns",
	"grid-auto-rows", "grid-auto-flow", "grid-column-start",
	"grid-column-end", "grid-row-start", "grid-row-end", "transform",
	"transform-origin", "translate", "rotate", "scale", "justify-items",
	"justify-self", "aspect-ratio", "object-fit", "object-position",
	"text-overflow", "overflow-wrap", "word-break", "pointer-events",
	"mix-blend-mode", "isolation", "appearance", "-webkit-line-clamp",
	"clip-path", "filter", "-webkit-text-fill-color", "mask-image",
	"mask-position", "mask-size", "mask-repeat",
	"container-type",
	"container-name",
	"counter-set", "text-align-last", "text-justify", "tab-size",
	"line-break", "hyphens", "hyphenate-character", "text-wrap-style",
	"-libcss-text-indent-lines", "text-decoration-style",
	"text-decoration-color", "text-decoration-thickness",
	"text-decoration-skip-ink", "text-underline-offset",
	"text-underline-position", "text-emphasis-style",
	"text-emphasis-color", "text-emphasis-position", "text-wrap-mode",
	"text-decoration-inset",
	"contain", "contain-intrinsic-width",
	"contain-intrinsic-height",
	"resize",
	"user-select",
	"image-orientation",
	"caret-color",
	"scrollbar-width",
	"scrollbar-gutter",
	"transform-box",
	"transform-style",
	"backface-visibility",
	"perspective-origin",
	"perspective",
	"scroll-padding-left",
	"scroll-padding-bottom",
	"scroll-padding-right",
	"scroll-padding-top",
	"scroll-margin-left",
	"scroll-margin-bottom",
	"scroll-margin-right",
	"scroll-margin-top",
	"scroll-behavior",
	"font-synthesis-position",
	"font-synthesis-small-caps",
	"font-synthesis-style",
	"font-synthesis-weight",
	"font-palette",
	"font-language-override",
	"font-size-adjust",
	"font-stretch",
	"font-variant-emoji",
	"font-variant-position",
	"font-variant-east-asian",
	"font-variant-numeric",
	"font-variant-alternates",
	"font-variant-caps",
	"font-variant-ligatures",
	"font-optical-sizing",
	"font-variation-settings",
	"font-feature-settings",
	"font-kerning",
	"content-language",
	"text-box-edge",
	"text-box-trim",
	"content-visibility",
	"background-blend-mode",
	"mask-composite",
	"mask-mode",
	"mask-clip",
	"mask-origin",
	"backdrop-filter",
	"will-change",
	"overflow-clip-margin",
	"text-orientation",
	"border-image-repeat",
	"border-image-outset",
	"border-image-width",
	"border-image-slice",
	"border-image-source",
	"baseline-source",
	"field-sizing",
	"accent-color",
	"outline-offset"
};

/* exported function documented in libcss/select.h */
css_error css_select_declared(css_select_ctx *ctx,
		const css_stylesheet *inline_style, css_declared_fn cb,
		void *pw)
{
	css_rule_selector *rule = (css_rule_selector *) inline_style->rule_list;
	css_select_state *state;
	css_error error;
	uint32_t i;

	if (rule == NULL || rule->base.type != CSS_RULE_SELECTOR ||
			rule->style == NULL)
		return CSS_OK;
	state = calloc(1, sizeof(*state));
	if (state == NULL)
		return CSS_NOMEM;
	error = css__computed_style_create(&state->computed, ctx->calc);
	if (error != CSS_OK) {
		free(state);
		return error;
	}
	state->current_origin = CSS_ORIGIN_AUTHOR;
	error = cascade_style(rule->style, state);
	for (i = 0; i < state->n_custom && error == CSS_OK; i++)
		cb(pw, lwc_string_data(state->custom[i].variable.name));
	for (i = 0; i < CSS_N_PROPERTIES && error == CSS_OK; i++)
		if (state->props[i][CSS_PSEUDO_ELEMENT_NONE].set &&
				property_names[i] != NULL)
			cb(pw, property_names[i]);
	css_computed_style_destroy(state->computed);
	free(state->custom);
	free(state->references);
	free(state);

	return error;
}

/** Get the place of the cascade layer that a rule is in. */
static uint32_t rule_layer(const css_rule *rule)
{
	return rule->ptype == CSS_RULE_PARENT_RULE ?
			((const css_rule_media *) rule->parent)->order :
			((const css_stylesheet *) rule->parent)->order;
}

/**
 * Find a \@keyframes rule among rules and the sheets they import.
 *
 * \param rule    First rule
 * \param ctx     Selection context
 * \param media   Currently active media spec
 * \param unit    Current unit conversion context
 * \param name    Name of the animation
 * \param length  Length of the name
 * \param depth   Number of imports above
 * \param found   Updated to the last rule that applies
 */
static void find_keyframes(const css_rule *rule, css_select_ctx *ctx,
		const css_media *media, const css_unit_ctx *unit,
		const char *name, size_t length, int depth,
		const css_rule_keyframes **found)
{
	const css_rule_keyframes *k;
	const css_rule_import *import;
	const css_rule_media *block;

	for (; rule != NULL; rule = rule->next) {
		switch (rule->type) {
		case CSS_RULE_KEYFRAMES:
			k = (const css_rule_keyframes *) rule;
			if (lwc_string_length(k->name) == length &&
					memcmp(lwc_string_data(k->name), name,
					length) == 0 && (*found == NULL ||
					(*found)->prefixed || !k->prefixed) &&
					(*found == NULL || rule_layer(rule) >=
					rule_layer(&(*found)->base)))
				*found = k;
			break;
		case CSS_RULE_MEDIA:
			block = (const css_rule_media *) rule;
			if (block->media == NULL || mq__list_match(
					block->media, unit, media,
					&ctx->str))
				find_keyframes(block->first_child, ctx, media,
						unit, name, length, depth,
						found);
			break;
		case CSS_RULE_IMPORT:
			import = (const css_rule_import *) rule;
			if (import->sheet != NULL && depth < 16 &&
					mq__list_match(import->media, unit,
					media, &ctx->str))
				find_keyframes(import->sheet->rule_list, ctx,
						media, unit, name, length,
						depth + 1, found);
			break;
		}
	}
}

/** Add the types of custom properties of rules and of imported sheets. */
static css_error find_properties(css_select_ctx *ctx, css_select_state *state,
		const css_rule *rule, int depth)
{
	const css_rule_media *group;
	const css_rule_import *import;
	const css_rule_property *p;
	css_registered item;
	css_error error = CSS_OK;

	for (; rule != NULL && error == CSS_OK; rule = rule->next) {
		if (rule->type == CSS_RULE_PROPERTY) {
			p = (const css_rule_property *) rule;
			item.name = p->name;
			item.syntax = p->syntax;
			item.initial = p->initial;
			item.sheet = (css_stylesheet *) state->sheet;
			item.inherits = p->inherits;
			item.layer = rule_layer(rule);
			error = css__registry_add(&ctx->registry, &item);
		} else if (rule->type == CSS_RULE_MEDIA) {
			group = (const css_rule_media *) rule;
			if (group->media == NULL || mq__list_match(
					group->media, state->unit_ctx,
					state->media, &ctx->str))
				error = find_properties(ctx, state,
						group->first_child, depth);
		} else if (rule->type == CSS_RULE_IMPORT) {
			import = (const css_rule_import *) rule;
			if (import->sheet != NULL && depth < 16 &&
					mq__list_match(import->media,
					state->unit_ctx, state->media,
					&ctx->str))
				error = find_properties(ctx, state,
						import->sheet->rule_list,
						depth + 1);
		}
	}
	return error;
}

/** Collect the \@property rules, if that is not done for the media. */
static css_error fill_registry(css_select_ctx *ctx, css_select_state *state)
{
	css_error error = CSS_OK;
	uint32_t i;

	if (ctx->registry_ready &&
			ctx->registry_media.type == state->media->type &&
			ctx->registry_media.width == state->media->width &&
			ctx->registry_media.height == state->media->height)
		return CSS_OK;
	css__registry_clear(&ctx->registry);
	for (i = 0; i < ctx->n_sheets && error == CSS_OK; i++) {
		if (ctx->sheets[i].sheet->disabled ||
				ctx->sheets[i].root != NULL ||
				mq__list_match(ctx->sheets[i].media,
				state->unit_ctx, state->media, &ctx->str) ==
				false)
			continue;
		state->sheet = ctx->sheets[i].sheet;
		error = find_properties(ctx, state, state->sheet->rule_list,
				0);
	}
	css__registry_finish(&ctx->registry, state);
	ctx->registry_media = *state->media;
	ctx->registry_ready = true;

	return error;
}

/* exported function documented in libcss/select.h */
css_error css_select_keyframes(css_select_ctx *ctx, const css_media *media,
		const css_unit_ctx *unit_ctx, const char *name, size_t length,
		css_keyframe_fn cb, void *pw)
{
	const css_rule_keyframes *found = NULL;
	const css_rule_keyframe *f;
	css_error error = CSS_OK;
	uint32_t i;

	if (ctx->uses_layers)
		error = order_layers(ctx, unit_ctx, media);
	if (error != CSS_OK)
		return error;
	for (i = 0; i < ctx->n_sheets; i++) {
		if (ctx->sheets[i].sheet->disabled == false &&
				mq__list_match(ctx->sheets[i].media, unit_ctx,
				media, &ctx->str))
			find_keyframes(ctx->sheets[i].sheet->rule_list, ctx,
					media, unit_ctx, name, length, 0,
					&found);
	}
	if (found == NULL)
		return CSS_INVALID;
	for (f = found->first; f != NULL && error == CSS_OK; f = f->next)
		error = cb(pw, f->places, f->text);

	return error;
}

/** Give the rules for the values of features to a receiver. */
static void find_feature_values(const css_rule *rule, css_select_ctx *ctx,
		const css_media *media, const css_unit_ctx *unit,
		uint32_t layer, int depth, css_feature_values_fn cb, void *pw)
{
	const css_rule_keyframe *f;
	const css_rule_import *import;
	const css_rule_media *block;

	for (; rule != NULL; rule = rule->next) {
		switch (rule->type) {
		case CSS_RULE_FEATURE_VALUES:
			f = ((const css_rule_keyframes *) rule)->first;
			for (; f != NULL; f = f->next)
				if (f->text != NULL)
					cb(pw, lwc_string_data(((
						const css_rule_keyframes *)
						rule)->name), f->places,
						f->text, layer);
			break;
		case CSS_RULE_MEDIA:
			block = (const css_rule_media *) rule;
			if (block->media == NULL || mq__list_match(
					block->media, unit, media,
					&ctx->str))
				find_feature_values(block->first_child, ctx,
						media, unit, block->layers ==
						NULL ? layer : block->order,
						depth, cb, pw);
			break;
		case CSS_RULE_IMPORT:
			import = (const css_rule_import *) rule;
			if (import->sheet != NULL && depth < 16 &&
					mq__list_match(import->media, unit,
					media, &ctx->str))
				find_feature_values(import->sheet->rule_list,
						ctx, media, unit, layer,
						depth + 1, cb, pw);
			break;
		}
	}
}

/* exported function documented in libcss/select.h */
void css_select_feature_values(css_select_ctx *ctx, const css_media *media,
		const css_unit_ctx *unit_ctx, css_feature_values_fn cb,
		void *pw)
{
	uint32_t i;

	if (ctx->uses_layers && order_layers(ctx, unit_ctx, media) != CSS_OK)
		return;
	for (i = 0; i < ctx->n_sheets; i++) {
		if (ctx->sheets[i].sheet->disabled == false &&
				mq__list_match(ctx->sheets[i].media, unit_ctx,
				media, &ctx->str))
			find_feature_values(ctx->sheets[i].sheet->rule_list,
					ctx, media, unit_ctx, CSS_NO_LAYER, 0,
					cb, pw);
	}
}

/**
 * Search a selection context for defined font faces
 *
 * \param ctx          Selection context
 * \param media        Currently active media spec
 * \param unit_ctx     Current unit conversion context.
 * \param font_family  Font family to search for
 * \param result       Pointer to location to receive result
 * \return CSS_OK on success, appropriate error otherwise.
 */
css_error css_select_font_faces(css_select_ctx *ctx,
		const css_media *media,
		const css_unit_ctx *unit_ctx,
		lwc_string *font_family,
		css_select_font_faces_results **result)
{
	uint32_t i;
	css_error error;
	css_select_font_faces_state state;
	uint32_t n_font_faces;

	if (ctx == NULL || font_family == NULL || result == NULL)
		return CSS_BADPARM;

	memset(&state, 0, sizeof(css_select_font_faces_state));
	state.font_family = font_family;
	state.media = media;
	state.unit_ctx = unit_ctx;

	if (ctx->uses_layers) {
		error = order_layers(ctx, unit_ctx, media);
		if (error != CSS_OK)
			return error;
	}

	/* Iterate through the top-level stylesheets, selecting font-faces
	 * from those which apply to our current media requirements and
	 * are not disabled */
	for (i = 0; i < ctx->n_sheets; i++) {
		const css_select_sheet s = ctx->sheets[i];

		if (mq__list_match(s.media, unit_ctx, media, &ctx->str) &&
				s.sheet->disabled == false) {
			error = select_font_faces_from_sheet(s.sheet,
					s.origin, &state, &ctx->str);
			if (error != CSS_OK)
				goto cleanup;
		}
	}

	n_font_faces = state.ua_font_faces.count +
			state.user_font_faces.count +
			state.author_font_faces.count;


	if (n_font_faces > 0) {
		/* We found some matching faces.  Make a results structure with
		 * the font faces in priority order. */
		css_select_font_faces_results *results;

		results = malloc(sizeof(css_select_font_faces_results));
		if (results == NULL) {
			error = CSS_NOMEM;
			goto cleanup;
		}

		results->font_faces = malloc(
				n_font_faces * sizeof(css_font_face *));
		if (results->font_faces == NULL) {
			free(results);
			error = CSS_NOMEM;
			goto cleanup;
		}

		results->n_font_faces = n_font_faces;

		i = 0;
		if (state.ua_font_faces.count != 0) {
			memcpy(results->font_faces,
					state.ua_font_faces.font_faces,
					sizeof(css_font_face *) *
						state.ua_font_faces.count);

			i += state.ua_font_faces.count;
		}

		if (state.user_font_faces.count != 0) {
			memcpy(results->font_faces + i,
					state.user_font_faces.font_faces,
					sizeof(css_font_face *) *
						state.user_font_faces.count);
			i += state.user_font_faces.count;
		}

		if (state.author_font_faces.count != 0) {
			memcpy(results->font_faces + i,
					state.author_font_faces.font_faces,
					sizeof(css_font_face *) *
						state.author_font_faces.count);
		}

		*result = results;
	}

	error = CSS_OK;

cleanup:
	if (state.ua_font_faces.count != 0)
		free(state.ua_font_faces.font_faces);
	free(state.ua_font_faces.layers);

	if (state.user_font_faces.count != 0)
		free(state.user_font_faces.font_faces);
	free(state.user_font_faces.layers);

	if (state.author_font_faces.count != 0)
		free(state.author_font_faces.font_faces);
	free(state.author_font_faces.layers);

	return error;
}

/**
 * Destroy a font-face result set
 *
 * \param results  Result set to destroy
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css_select_font_faces_results_destroy(
		css_select_font_faces_results *results)
{
	if (results == NULL)
		return CSS_BADPARM;

	if (results->font_faces != NULL) {
		/* Don't destroy the individual css_font_faces, they're owned
		   by their respective sheets */
		free(results->font_faces);
	}

	free(results);

	return CSS_OK;
}

/******************************************************************************
 * Selection engine internals below here                                      *
 ******************************************************************************/


/** Note a hint for a property of SVG as a declaration of the author. */
static css_error set_text_hint(css_select_state *state, css_hint *hint)
{
	css_custom_declaration *custom;

	custom = grow_list(state->custom, state->n_custom, sizeof(*custom));
	if (custom == NULL)
		return CSS_NOMEM;
	state->custom = custom;
	custom += state->n_custom;
	memset(custom, 0, sizeof(*custom));
	custom->variable.name = hint->data.text.name;
	custom->variable.value = hint->data.text.value;
	custom->rank.set = 1;
	custom->rank.origin = CSS_ORIGIN_AUTHOR;
	custom->order = state->n_custom++;
	custom->pseudo = CSS_PSEUDO_ELEMENT_NONE;
	return CSS_OK;
}

css_error set_hint(css_select_state *state, css_hint *hint)
{
	uint32_t prop = hint->prop;
	prop_state *existing;
	css_error error;

	if (prop == CSS_HINT_TEXT)
		return set_text_hint(state, hint);

	/* Hint defined -- set it in the result */
	error = prop_dispatch[prop].set_from_hint(hint, state->computed);
	if (error != CSS_OK)
		return error;

	/* Keep selection state in sync with reality */
	existing = &state->props[prop][CSS_PSEUDO_ELEMENT_NONE];
	existing->set = 1;
	existing->specificity = 0;
	existing->layer = 0;
	existing->origin = CSS_ORIGIN_AUTHOR;
	existing->important = 0;
	existing->explicit_default = (hint->status == 0) ?
			FLAG_VALUE_INHERIT : FLAG_VALUE__NONE;

	return CSS_OK;
}

css_error set_initial(css_select_state *state,
		uint32_t prop, css_pseudo_element pseudo,
		void *parent)
{
	css_error error;

	/* Do nothing if this property is inherited (the default state
	 * of a clean computed style is for everything to be set to inherit)
	 *
	 * If the node is tree root and we're dealing with the base element,
	 * everything should be defaulted.
	 */
	if (state->props[prop][pseudo].explicit_default == FLAG_VALUE_INITIAL ||
			prop_dispatch[prop].inherited == false ||
			(pseudo == CSS_PSEUDO_ELEMENT_NONE && parent == NULL)) {
		error = prop_dispatch[prop].initial(state);
		if (error != CSS_OK)
			return error;
	}

	return CSS_OK;
}

#define IMPORT_STACK_SIZE 256

css_error select_from_sheet(css_select_ctx *ctx, const css_stylesheet *sheet,
		css_origin origin, css_select_state *state)
{
	const css_stylesheet *s = sheet;
	const css_rule *rule = s->rule_list;
	uint32_t sp = 0;
	const css_rule *import_stack[IMPORT_STACK_SIZE];

	do {
		/* Find the next import, if there is one */
		while (rule != NULL && rule->type != CSS_RULE_IMPORT &&
				css__rule_before_imports(rule))
			rule = rule->next;

		if (rule != NULL && rule->type == CSS_RULE_IMPORT) {
			/* Current rule is an import */
			const css_rule_import *import =
					(const css_rule_import *) rule;

			if (import->sheet != NULL &&
					mq__list_match(import->media,
							state->unit_ctx,
							state->media,
							&ctx->str)) {
				/* It's applicable, so process it */
				if (sp >= IMPORT_STACK_SIZE)
					return CSS_NOMEM;

				import_stack[sp++] = rule;

				s = import->sheet;
				rule = s->rule_list;
			} else {
				/* Not applicable; skip over it */
				rule = rule->next;
			}
		} else {
			/* Gone past import rules in this sheet */
			css_error error;

			/* Process this sheet */
			state->sheet = s;
			state->current_origin = origin;

			error = match_selectors_in_sheet(ctx, s, state);
			if (error != CSS_OK)
				return error;

			/* Find next sheet to process */
			if (sp > 0) {
				sp--;
				rule = import_stack[sp]->next;
				s = import_stack[sp]->parent;
			} else {
				s = NULL;
			}
		}
	} while (s != NULL);

	return CSS_OK;
}

static css_error _select_font_face_from_rule(
		const css_rule_font_face *rule, css_origin origin,
		css_select_font_faces_state *state,
		const css_select_strings *str)
{
	if (mq_rule_good_for_media((const css_rule *) rule,
			state->unit_ctx, state->media, str)) {
		bool correct_family = false;

		if (rule->font_face != NULL &&
				rule->font_face->font_family != NULL &&
				lwc_string_caseless_isequal(
				rule->font_face->font_family,
				state->font_family,
				&correct_family) == lwc_error_ok &&
				correct_family) {
			css_select_font_faces_list *faces = NULL;
			const css_font_face **new_faces;
			uint32_t layer = rule_layer(&rule->base);
			uint32_t *new_layers;
			uint32_t index;
			size_t new_size;

			switch (origin) {
				case CSS_ORIGIN_UA:
					faces = &state->ua_font_faces;
					break;
				case CSS_ORIGIN_USER:
					faces = &state->user_font_faces;
					break;
				case CSS_ORIGIN_AUTHOR:
					faces = &state->author_font_faces;
					break;
			}

			index = faces->count++;
			new_size = faces->count * sizeof(css_font_face *);

			new_faces = realloc(faces->font_faces, new_size);
			if (new_faces == NULL) {
				return CSS_NOMEM;
			}
			faces->font_faces = new_faces;

			new_layers = realloc(faces->layers, faces->count *
					sizeof(*new_layers));
			if (new_layers == NULL)
				return CSS_NOMEM;
			faces->layers = new_layers;

			for (; index > 0 && faces->layers[index - 1] > layer;
					index--) {
				faces->layers[index] = faces->layers[index - 1];
				faces->font_faces[index] =
						faces->font_faces[index - 1];
			}
			faces->layers[index] = layer;
			faces->font_faces[index] = rule->font_face;
		}
	}

	return CSS_OK;
}

/** Select the font faces of a group of rules, also of groups in it. */
static css_error select_font_faces_from_group(const css_rule_media *group,
		css_origin origin, css_select_font_faces_state *state,
		const css_select_strings *str)
{
	const css_rule *rule;
	css_error error = CSS_OK;

	for (rule = group->first_child; rule != NULL && error == CSS_OK;
			rule = rule->next) {
		if (rule->type == CSS_RULE_MEDIA)
			error = select_font_faces_from_group(
					(const css_rule_media *) rule, origin,
					state, str);
		else if (rule->type == CSS_RULE_FONT_FACE)
			error = _select_font_face_from_rule(
					(const css_rule_font_face *) rule,
					origin, state, str);
	}
	return error;
}

static css_error select_font_faces_from_sheet(
		const css_stylesheet *sheet,
		css_origin origin,
		css_select_font_faces_state *state,
		const css_select_strings *str)
{
	const css_stylesheet *s = sheet;
	const css_rule *rule = s->rule_list;
	uint32_t sp = 0;
	const css_rule *import_stack[IMPORT_STACK_SIZE];

	do {
		/* Find first non-charset rule, if we're at the list head */
		if (rule == s->rule_list) {
			while (rule != NULL && rule->type == CSS_RULE_CHARSET)
				rule = rule->next;
		}

		if (rule != NULL && rule->type == CSS_RULE_IMPORT) {
			/* Current rule is an import */
			const css_rule_import *import =
					(const css_rule_import *) rule;

			if (import->sheet != NULL &&
					mq__list_match(import->media,
							state->unit_ctx,
							state->media,
							str)) {
				/* It's applicable, so process it */
				if (sp >= IMPORT_STACK_SIZE)
					return CSS_NOMEM;

				import_stack[sp++] = rule;

				s = import->sheet;
				rule = s->rule_list;
			} else {
				/* Not applicable; skip over it */
				rule = rule->next;
			}
		} else if (rule != NULL && rule->type == CSS_RULE_MEDIA) {
			css_error error = select_font_faces_from_group(
					(const css_rule_media *) rule, origin,
					state, str);

			if (error != CSS_OK)
				return error;
			rule = rule->next;
		} else if (rule != NULL && rule->type == CSS_RULE_FONT_FACE) {
			css_error error;

			error = _select_font_face_from_rule(
					(const css_rule_font_face *) rule,
					origin, state, str);

			if (error != CSS_OK)
				return error;

			rule = rule->next;
		} else if (rule == NULL) {
			/* Find next sheet to process */
			if (sp > 0) {
				sp--;
				rule = import_stack[sp]->next;
				s = import_stack[sp]->parent;
			} else {
				s = NULL;
			}
		} else {
			rule = rule->next;
		}
	} while (s != NULL);

	return CSS_OK;
}

#undef IMPORT_STACK_SIZE

static inline bool _selectors_pending(const css_selector **node,
		const css_selector **id, const css_selector ***classes,
		uint32_t n_classes, const css_selector **univ)
{
	bool pending = false;
	uint32_t i;

	pending |= *node != NULL;
	pending |= *id != NULL;
	pending |= *univ != NULL;

	if (classes != NULL && n_classes > 0) {
		for (i = 0; i < n_classes; i++)
			pending |= *(classes[i]) != NULL;
	}

	return pending;
}

static inline bool _selector_less_specific(const css_selector *ref,
		const css_selector *cand)
{
	bool result = true;

	if (cand == NULL)
		return false;

	if (ref == NULL)
		return true;

	/* Sort by specificity */
	if (cand->specificity < ref->specificity) {
		result = true;
	} else if (ref->specificity < cand->specificity) {
		result = false;
	} else {
		/* Then by rule index -- earliest wins */
		if (cand->rule->index < ref->rule->index)
			result = true;
		else
			result = false;
	}

	return result;
}

static const css_selector *_selector_next(const css_selector **node,
		const css_selector **id, const css_selector ***classes,
		uint32_t n_classes, const css_selector **univ,
		css_select_rule_source *src)
{
	const css_selector *ret = NULL;

	if (_selector_less_specific(ret, *node)) {
		ret = *node;
		src->source = CSS_SELECT_RULE_SRC_ELEMENT;
	}

	if (_selector_less_specific(ret, *id)) {
		ret = *id;
		src->source = CSS_SELECT_RULE_SRC_ID;
	}

	if (_selector_less_specific(ret, *univ)) {
		ret = *univ;
		src->source = CSS_SELECT_RULE_SRC_UNIVERSAL;
	}

	if (classes != NULL && n_classes > 0) {
		uint32_t i;

		for (i = 0; i < n_classes; i++) {
			if (_selector_less_specific(ret, *(classes[i]))) {
				ret = *(classes[i]);
				src->source = CSS_SELECT_RULE_SRC_CLASS;
				src->class = i;
			}
		}
	}

	return ret;
}

css_error match_selectors_in_sheet(css_select_ctx *ctx,
		const css_stylesheet *sheet, css_select_state *state)
{
	static const css_selector *empty_selector = NULL;
	const uint32_t n_classes = state->n_classes;
	uint32_t i = 0;
	const css_selector **node_selectors = &empty_selector;
	css_selector_hash_iterator node_iterator;
	const css_selector **id_selectors = &empty_selector;
	css_selector_hash_iterator id_iterator;
	const css_selector ***class_selectors = NULL;
	const css_selector **few_selectors[16];
	css_selector_hash_iterator class_iterator;
	const css_selector **univ_selectors = &empty_selector;
	css_selector_hash_iterator univ_iterator;
	css_select_rule_source src = { CSS_SELECT_RULE_SRC_ELEMENT, 0 };
	struct css_hash_selection_requirments req;
	css_error error;

	/* Set up general selector chain requirments */
	req.media = state->media;
	req.unit_ctx = state->unit_ctx;
	req.node_bloom = state->tree->relation == CSS_TREE_SLOTTED ||
			state->tree->relation == CSS_TREE_PART ?
			full_bloom() : state->node_data->bloom;
	req.str = &ctx->str;

	/* Find hash chain that applies to current node */
	req.qname = state->element;
	error = css__selector_hash_find(sheet->selectors,
			&req, &node_iterator,
			&node_selectors);
	if (error != CSS_OK)
		goto cleanup;

	if (state->classes != NULL && n_classes > 0) {
		/* Find hash chains for node classes */
		class_selectors = n_classes <= N_ELEMENTS(few_selectors) ?
				few_selectors : malloc(n_classes *
				sizeof(css_selector **));
		if (class_selectors == NULL) {
			error = CSS_NOMEM;
			goto cleanup;
		}

		for (i = 0; i < n_classes; i++) {
			req.class = state->classes[i];
			error = css__selector_hash_find_by_class(
					sheet->selectors, &req,
					&class_iterator, &class_selectors[i]);
			if (error != CSS_OK)
				goto cleanup;
		}
	}

	if (state->id != NULL) {
		/* Find hash chain for node ID */
		req.id = state->id;
		error = css__selector_hash_find_by_id(sheet->selectors,
				&req, &id_iterator, &id_selectors);
		if (error != CSS_OK)
			goto cleanup;
	}

	/* Find hash chain for universal selector */
	error = css__selector_hash_find_universal(sheet->selectors, &req,
			&univ_iterator, &univ_selectors);
	if (error != CSS_OK)
		goto cleanup;

	/* Process matching selectors, if any */
	while (_selectors_pending(node_selectors, id_selectors,
			class_selectors, n_classes, univ_selectors)) {
		const css_selector *selector;

		/* Selectors must be matched in ascending order of specificity
		 * and rule index. (c.f. css__outranks_existing())
		 *
		 * Pick the least specific/earliest occurring selector.
		 */
		selector = _selector_next(node_selectors, id_selectors,
				class_selectors, n_classes, univ_selectors,
				&src);

		/* We know there are selectors pending, so should have a
		 * selector here */
		assert(selector != NULL);

		/* Match and handle the selector chain */
		error = match_selector_chain(ctx, selector, state);
		if (error != CSS_OK)
			goto cleanup;

		/* Advance to next selector in whichever chain we extracted
		 * the processed selector from. */
		switch (src.source) {
		case CSS_SELECT_RULE_SRC_ELEMENT:
			error = node_iterator(&req, node_selectors,
					&node_selectors);
			break;

		case CSS_SELECT_RULE_SRC_ID:
			error = id_iterator(&req, id_selectors,
					&id_selectors);
			break;

		case CSS_SELECT_RULE_SRC_UNIVERSAL:
			error = univ_iterator(&req, univ_selectors,
					&univ_selectors);
			break;

		case CSS_SELECT_RULE_SRC_CLASS:
			req.class = state->classes[src.class];
			error = class_iterator(&req, class_selectors[src.class],
					&class_selectors[src.class]);
			break;
		}

		if (error != CSS_OK)
			goto cleanup;
	}

	error = CSS_OK;
cleanup:
	if (class_selectors != few_selectors)
		free(class_selectors);

	return error;
}

static void update_reject_cache(css_select_state *state,
		css_combinator comb, const css_selector *s)
{
	const css_selector_detail *detail = &s->data;
	const css_selector_detail *next_detail = NULL;

	if (detail->next)
		next_detail = detail + 1;

	if (state->next_reject < state->reject_cache ||
			comb != CSS_COMBINATOR_ANCESTOR ||
			next_detail == NULL ||
			next_detail->next != 0 ||
			(next_detail->type != CSS_SELECTOR_CLASS &&
			 next_detail->type != CSS_SELECTOR_ID))
		return;

	/* Insert */
	state->next_reject->type = next_detail->type;
	state->next_reject->value = next_detail->qname.name;
	state->next_reject--;
}

/** Result of matching the rest of a selector chain. */
enum chain_result {
	CHAIN_MATCH,
	CHAIN_NEXT,	/**< try the next candidate */
	CHAIN_NEXT_PARENT,	/**< try the next ancestor, not a sibling */
	CHAIN_STOP	/**< no other candidate can match */
};

/**
 * Match the combinators of a selector chain.
 *
 * When the part before an ancestor or a sibling does not match, the next
 * ancestor or sibling is tried.
 *
 * \param ctx           Selection context
 * \param s             Selector whose own details have matched
 * \param state         Selection state
 * \param node          Node that \a s has matched
 * \param may_optimise  Whether the reject cache can be used
 * \param first         Whether \a s is the first of the chain
 * \param result        Pointer to location to receive the result
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error match_combinators(css_select_ctx *ctx, const css_selector *s,
		css_select_state *state, void *node, bool may_optimise,
		bool first, enum chain_result *result)
{
	css_combinator comb = s->data.comb;
	bool rejected_by_cache = true;
	void *next = node;
	css_error error;

	if (comb == CSS_COMBINATOR_NONE) {
		*result = CHAIN_MATCH;
		return CSS_OK;
	}
	may_optimise &= comb == CSS_COMBINATOR_ANCESTOR ||
			comb == CSS_COMBINATOR_PARENT;

	while (true) {
		void *from = next;

		next = NULL;
		if (s->combinator->data.qname.name != ctx->str.universal)
			error = match_named_combinator(ctx, comb,
					s->combinator, state, from, &next);
		else
			error = match_universal_combinator(ctx, comb,
					s->combinator, state, from,
					may_optimise, &rejected_by_cache,
					&next);
		if (error != CSS_OK)
			return error;

		if (next == NULL) {
			if (may_optimise && first && from == node &&
					rejected_by_cache == false)
				update_reject_cache(state, comb,
						s->combinator);
			*result = comb == CSS_COMBINATOR_ANCESTOR ?
					CHAIN_STOP :
					comb == CSS_COMBINATOR_PARENT ?
					CHAIN_NEXT : CHAIN_NEXT_PARENT;
			return CSS_OK;
		}

		error = match_combinators(ctx, s->combinator, state, next,
				may_optimise, false, result);
		if (error != CSS_OK || *result == CHAIN_MATCH ||
				*result == CHAIN_STOP)
			return error;
		if (comb != CSS_COMBINATOR_ANCESTOR &&
				comb != CSS_COMBINATOR_GENERIC_SIBLING) {
			*result = comb == CSS_COMBINATOR_PARENT ?
					CHAIN_NEXT : *result;
			return CSS_OK;
		}
		if (comb == CSS_COMBINATOR_GENERIC_SIBLING &&
				*result == CHAIN_NEXT_PARENT)
			return CSS_OK;
	}
}

/** Match a selector of a rule against the element styles are made for. */
static css_error match_chain(css_select_ctx *ctx, const css_selector *selector,
		css_select_state *state, bool may_optimise, bool *match,
		css_pseudo_element *pseudo)
{
	enum chain_result result;
	css_error error;

	/* Match the details of the first selector in the chain.
	 *
	 * Note that pseudo elements will only appear as details of
	 * the first selector in the chain, as the parser will reject
	 * any selector chains containing pseudo elements anywhere
	 * else.
	 */
	error = match_details(ctx, state->node, &selector->data, state, match,
			pseudo);
	if (error != CSS_OK || *match == false)
		return error;

	/* Match the rest of the chain */
	error = match_combinators(ctx, selector, state, state->node,
			may_optimise, true, &result);
	*match = result == CHAIN_MATCH;

	return error;
}

/** Get the \@scope rule around a rule, or NULL. */
static const css_rule_media *css__rule_scope(const css_rule *rule)
{
	return rule->ptype == CSS_RULE_PARENT_RULE ?
			((const css_rule_media *) rule->parent)->scoped : NULL;
}

/** Match a list of selectors, where :scope is a given element. */
static css_error match_with_root(css_select_ctx *ctx, void *node,
		const css_selector_list *list, css_select_state *state,
		void *root, bool *match)
{
	void *scope_root = state->scope_root;
	css_error error;

	state->scope_root = root;
	error = match_list(ctx, node, list, state, match);
	state->scope_root = scope_root;

	return error;
}

/** Test if an element is the root of an \@scope rule that names none. */
static css_error is_own_root(css_select_state *state, void *node, bool *match)
{
	if (state->owner != NULL)
		*match = node == state->owner;
	else if (state->host != NULL)
		*match = node == state->host;
	else
		return state->handler->node_is_root(state->pw, node, match);
	return CSS_OK;
}

/**
 * Test if an element is in a scope with a given root.
 *
 * \param ctx    Selection context
 * \param group  The \@scope rule
 * \param root   The element that may be the root
 * \param node   The element, which is the root or is in it
 * \param state  Selection state
 * \param match  Updated to whether it is
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error is_in_scope(css_select_ctx *ctx, const css_rule_media *group,
		void *root, void *node, css_select_state *state, bool *match)
{
	const css_rule_media *outer = css__rule_scope(&group->base);
	const css_scope *scope = group->scope;
	bool found = false;
	void *n = root;
	css_error error;

	*match = false;
	if (outer == NULL) {
		error = scope->start == NULL ?
				is_own_root(state, root, &found) :
				match_with_root(ctx, root, scope->start, state,
				NULL, &found);
		if (error != CSS_OK)
			return error;
	}
	while (outer != NULL && found == false && n != NULL) {
		error = scope->start == NULL ?
				is_own_root(state, root, &found) :
				match_with_root(ctx, root, scope->start, state,
				n, &found);
		if (error == CSS_OK && found)
			error = is_in_scope(ctx, outer, n, node, state,
					&found);
		if (error == CSS_OK)
			error = outer_node(state, &n);
		if (error != CSS_OK)
			return error;
	}
	if (found == false)
		return CSS_OK;

	for (n = node; scope->end != NULL && n != NULL; ) {
		error = match_with_root(ctx, n, scope->end, state, root,
				&found);
		if (error != CSS_OK || found)
			return error;
		if (n == root)
			break;
		error = outer_node(state, &n);
		if (error != CSS_OK)
			return error;
	}
	*match = true;

	return CSS_OK;
}

/**
 * Match a selector of a rule in an \@scope rule.
 *
 * \param ctx       Selection context
 * \param selector  The selector
 * \param state     Selection state
 * \param match     Updated to whether it matches
 * \param pseudo    Updated to the pseudo element of the selector
 * \param near      Updated to how near the root is, from 1 to 255
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error match_scoped(css_select_ctx *ctx,
		const css_selector *selector, css_select_state *state,
		bool *match, css_pseudo_element *pseudo, uint32_t *near)
{
	const css_rule_media *group = css__rule_scope(selector->rule);
	void *start = state->tree->relation == CSS_TREE_SLOTTED ||
			state->tree->relation == CSS_TREE_PART ?
			tree_way(state) : state->node;
	void *root = start;
	css_error error = CSS_OK;

	*near = 255;
	*match = false;
	add_node_flags(state->node, state, CSS_NODE_FLAGS_TAINT_PSEUDO_CLASS);
	while (root != NULL) {
		state->scope_root = root;
		error = match_chain(ctx, selector, state, false, match,
				pseudo);
		state->scope_root = NULL;
		if (error == CSS_OK && *match)
			error = is_in_scope(ctx, group, root, start, state,
					match);
		if (error != CSS_OK || *match)
			break;
		error = outer_node(state, &root);
		if (error != CSS_OK)
			break;
		*near -= *near > 1;
	}

	return error;
}

/** Make room for more rules that match the element. */
static bool grow_matched(css_select_state *state)
{
	uint32_t size = 2 * state->matched_size;
	css_matched_rule *list = state->matched == state->matched_first ?
			NULL : state->matched;

	list = realloc(list, size * sizeof(*list));
	if (list == NULL)
		return false;
	if (state->matched == state->matched_first)
		memcpy(list, state->matched_first,
				sizeof(state->matched_first));
	state->matched = list;
	state->matched_size = size;
	return true;
}

/** Use the declarations of a rule that matches the element. */
static css_error use_rule(css_select_ctx *ctx, css_select_state *state,
		const css_matched_rule *rule)
{
	css_computed_style **style = &state->results->styles[rule->pseudo];
	css_error error;

	/* Ensure that the appropriate computed style exists */
	if (*style == NULL) {
		error = css__computed_style_create(style, ctx->calc);
		if (error != CSS_OK)
			return error;
	}

	state->current_pseudo = rule->pseudo;
	state->computed = *style;

	return cascade_style(rule->style, state);
}

/** Use the rules that were collected. */
static css_error use_collected(css_select_ctx *ctx, css_select_state *state)
{
	const css_matched_rule *rule = state->matched;
	css_error error = CSS_OK;
	uint32_t i;

	for (i = 0; i < state->n_matched && error == CSS_OK; i++, rule++) {
		state->sheet = rule->sheet;
		state->current_origin = rule->origin;
		state->current_specificity = rule->specificity;
		state->current_layer = rule->layer;
		error = use_rule(ctx, state, rule);
	}
	return error;
}

css_error match_selector_chain(css_select_ctx *ctx,
		const css_selector *selector, css_select_state *state)
{
	const css_selector_detail *detail = &selector->data;
	bool match = false;
	uint32_t near = 0;
	css_matched_rule rule;
	css_pseudo_element pseudo;
	css_error error;

#ifdef DEBUG_CHAIN_MATCHING
	fprintf(stderr, "matching: ");
	dump_chain(selector);
	fprintf(stderr, "\n");
#endif

	/* Only ::slotted() and ::part() see elements of other trees */
	if ((detail->comb == CSS_COMBINATOR_SLOTTED) !=
			(state->tree->relation == CSS_TREE_SLOTTED) ||
			(state->tree->relation == CSS_TREE_PART ?
			detail->comb != CSS_COMBINATOR_PART :
			detail->comb == CSS_COMBINATOR_PART &&
			(state->tree->relation != CSS_TREE_OWN ||
			state->host == NULL)))
		return CSS_OK;

	if (css__rule_scope(selector->rule) == NULL)
		error = match_chain(ctx, selector, state, true, &match,
				&pseudo);
	else
		error = match_scoped(ctx, selector, state, &match, &pseudo,
				&near);
	if (error != CSS_OK || match == false || css__container_applies(state,
			selector->rule, pseudo) == false)
		return error;

	/* If we got here, then the entire selector chain matched, so cascade */
	state->current_specificity = (selector->specificity < 0xffffff ?
			selector->specificity : 0xffffff) << 8 | near;
	if (state->uses_layers)
		state->current_layer = state->tree_layer +
				(selector->rule->ptype ==
				CSS_RULE_PARENT_RULE ? ((css_rule_media *)
				selector->rule->parent)->order :
				state->sheet->order);

	rule = (css_matched_rule) {
		.style = ((css_rule_selector *) selector->rule)->style,
		.sheet = state->sheet,
		.specificity = state->current_specificity,
		.layer = state->current_layer,
		.origin = state->current_origin,
		.pseudo = pseudo
	};
	if (state->collecting) {
		if (state->n_matched == state->matched_size &&
				grow_matched(state) == false)
			return CSS_NOMEM;
		state->matched[state->n_matched++] = rule;
		return CSS_OK;
	}
	return use_rule(ctx, state, &rule);
}

/** Get the slot of an element, or the host that shows it as a part. */
static void *tree_way(const css_select_state *state)
{
	return state->tree->relation == CSS_TREE_OWN ? state->host :
			state->tree->through;
}

css_error match_named_combinator(css_select_ctx *ctx, css_combinator type,
		const css_selector *selector, css_select_state *state,
		void *node, void **next_node)
{
	const css_selector_detail *detail = &selector->data;
	void *n = node;
	css_error error;

	do {
		bool match = false;

		/* Find candidate node */
		switch (type) {
		case CSS_COMBINATOR_ANCESTOR:
			error = state->handler->named_ancestor_node(state->pw,
					n, &selector->data.qname, &n);
			if (error != CSS_OK)
				return error;
			break;
		case CSS_COMBINATOR_PARENT:
			error = state->handler->named_parent_node(state->pw,
					n, &selector->data.qname, &n);
			if (error != CSS_OK)
				return error;
			break;
		case CSS_COMBINATOR_SIBLING:
			error = state->handler->named_sibling_node(state->pw,
					n, &selector->data.qname, &n);
			if (error != CSS_OK)
				return error;
			if (node == state->node) {
				state->node_data->flags |=
						CSS_NODE_FLAGS_TAINT_SIBLING;
			}
			break;
		case CSS_COMBINATOR_GENERIC_SIBLING:
			error = state->handler->named_generic_sibling_node(
					state->pw, n, &selector->data.qname,
					&n);
			if (error != CSS_OK)
				return error;
			if (node == state->node) {
				state->node_data->flags |=
						CSS_NODE_FLAGS_TAINT_SIBLING;
			}
			break;
		case CSS_COMBINATOR_SLOTTED:
		case CSS_COMBINATOR_PART:
			n = tree_way(state);
			error = state->handler->node_has_name(state->pw, n,
					&selector->data.qname, &match);
			if (error != CSS_OK)
				return error;
			if (match == false)
				n = NULL;
			match = false;
			break;
		case CSS_COMBINATOR_NONE:
			break;
		}

		if (n != NULL) {
			/* Match its details */
			error = match_details(ctx, n, detail, state,
					&match, NULL);
			if (error != CSS_OK)
				return error;

			/* If we found a match, use it */
			if (match == true)
				break;

			/* For parent and sibling selectors, only adjacent
			 * nodes are valid. Thus, if we failed to match,
			 * give up. */
			if (type != CSS_COMBINATOR_ANCESTOR && type !=
					CSS_COMBINATOR_GENERIC_SIBLING)
				n = NULL;
		}
	} while (n != NULL);

	*next_node = n;

	return CSS_OK;
}

static inline void add_node_flags(const void *node,
		const css_select_state *state, css_node_flags flags)
{
	/* If the node in question is the node we're selecting for then its
	 * style has been tainted by particular rules that affect whether the
	 * node's style can be shared.  We don't care whether the rule matched
	 * or not, just that such a rule has been considered. */
	if (node == state->node) {
		state->node_data->flags |= flags;
	}
}

/**
 * Go to the parent of a node, or to the element of the shadow root.
 *
 * \param state  Selection state
 * \param node   The node, updated to NULL at the end of the tree
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error outer_node(const css_select_state *state, void **node)
{
	void *from = *node;
	css_error error;

	*node = NULL;
	if (from == state->host && from != NULL)
		return CSS_OK;
	error = state->handler->parent_node(state->pw, from, node);
	if (error == CSS_OK && *node == NULL)
		*node = state->host;

	return error;
}

css_error match_universal_combinator(css_select_ctx *ctx, css_combinator type,
		const css_selector *selector, css_select_state *state,
		void *node, bool may_optimise, bool *rejected_by_cache,
		void **next_node)
{
	const css_selector_detail *detail = &selector->data;
	const css_selector_detail *next_detail = NULL;
	void *n = node;
	css_error error;

	if (detail->next)
		next_detail = detail + 1;

	*rejected_by_cache = false;

	/* Consult reject cache first */
	if (may_optimise && (type == CSS_COMBINATOR_ANCESTOR ||
			     type == CSS_COMBINATOR_PARENT) &&
			next_detail != NULL &&
			(next_detail->type == CSS_SELECTOR_CLASS ||
			 next_detail->type == CSS_SELECTOR_ID)) {
		reject_item *reject = state->next_reject + 1;
		reject_item *last = state->reject_cache +
				N_ELEMENTS(state->reject_cache) - 1;
		bool match = false;

		while (reject <= last) {
			/* Perform pessimistic matching (may hurt quirks) */
			if (reject->type == next_detail->type &&
					lwc_string_isequal(reject->value,
						next_detail->qname.name,
						&match) == lwc_error_ok &&
				 	match) {
				/* Found it: can't match */
				*next_node = NULL;
				*rejected_by_cache = true;
				return CSS_OK;
			}

			reject++;
		}
	}

	do {
		bool match = false;

		/* Find candidate node */
		switch (type) {
		case CSS_COMBINATOR_ANCESTOR:
		case CSS_COMBINATOR_PARENT:
			error = outer_node(state, &n);
			if (error != CSS_OK)
				return error;
			break;
		case CSS_COMBINATOR_SLOTTED:
		case CSS_COMBINATOR_PART:
			n = tree_way(state);
			break;
		case CSS_COMBINATOR_SIBLING:
		case CSS_COMBINATOR_GENERIC_SIBLING:
			error = state->handler->sibling_node(state->pw, n, &n);
			if (error != CSS_OK)
				return error;
			add_node_flags(node, state,
					CSS_NODE_FLAGS_TAINT_SIBLING);
			break;
		case CSS_COMBINATOR_NONE:
			break;
		}

		if (n != NULL) {
			/* Match its details */
			error = match_details(ctx, n, detail, state,
					&match, NULL);
			if (error != CSS_OK)
				return error;

			/* If we found a match, use it */
			if (match == true)
				break;

			/* For parent and sibling selectors, only adjacent
			 * nodes are valid. Thus, if we failed to match,
			 * give up. */
			if (type != CSS_COMBINATOR_ANCESTOR && type !=
					CSS_COMBINATOR_GENERIC_SIBLING)
				n = NULL;
		}
	} while (n != NULL);

	*next_node = n;

	return CSS_OK;
}

/** Tell if a selector has no name, or \"*\". */
static bool is_any_name(const css_qname *qname)
{
	return lwc_string_length(qname->name) == 1 &&
			lwc_string_data(qname->name)[0] == '*';
}

/** Tell if a part of a selector can see the host of the shadow tree. */
static bool sees_host(const css_selector_detail *d,
		const css_select_state *state)
{
	return d->type == CSS_SELECTOR_HOST ||
			d->type == CSS_SELECTOR_SCOPE_ANCHOR ||
			(d->type == CSS_SELECTOR_SCOPE &&
			state->scope_root != NULL);
}

/** Tell if a host can be tested against each selector of a list. */
static bool all_ask_host(const css_selector_list *list,
		const css_select_state *state)
{
	const css_selector_detail *d;
	uint32_t i;

	for (i = 0; i < list->count; i++) {
		d = &list->items[i]->data;
		if (is_any_name(&d->qname) == false || d->next == 0)
			return false;
		do {
			d++;
			if (sees_host(d, state) == false &&
					d->type != CSS_SELECTOR_MATCHES &&
					d->type != CSS_SELECTOR_HAS)
				return false;
		} while (d->next);
	}
	return true;
}

css_error match_details(css_select_ctx *ctx, void *node,
		const css_selector_detail *detail, css_select_state *state,
		bool *match, css_pseudo_element *pseudo_element)
{
	css_error error;
	css_pseudo_element pseudo = CSS_PSEUDO_ELEMENT_NONE;
	bool is_host = node == state->host, asks_host = false;

	/* A host has no name in its own shadow tree */
	if (is_host && detail->type == CSS_SELECTOR_ELEMENT &&
			is_any_name(&detail->qname) == false) {
		*match = false;
		return CSS_OK;
	}

	/* Skip the element selector detail, which is always first.
	 * (Named elements are handled by match_named_combinator, so the
	 * element selector detail always matches here.) */
	if (detail->next)
		detail++;
	else
		detail = NULL;

	/* We match by default (if there are no details other than the element
	 * selector, then we must match) */
	*match = true;

	/** \todo Some details are easier to test than others (e.g. dashmatch
	 * actually requires looking at data rather than simply comparing
	 * pointers). Should we consider sorting the detail list such that the
	 * simpler details come first (and thus the expensive match routines
	 * can be avoided unless absolutely necessary)? */

	while (detail != NULL) {
		asks_host |= sees_host(detail, state) || (detail->type
				== CSS_SELECTOR_MATCHES && detail->negate == 0);
		if (is_host && sees_host(detail, state) == false &&
				(detail->type != CSS_SELECTOR_MATCHES ||
				(detail->negate != 0 && all_ask_host(
				detail->value.list, state) == false)) &&
				detail->type != CSS_SELECTOR_HAS &&
				detail->type != CSS_SELECTOR_PSEUDO_ELEMENT) {
			*match = false;
			return CSS_OK;
		}
		error = match_detail(ctx, node, detail, state, match, &pseudo);
		if (error != CSS_OK)
			return error;

		/* Detail doesn't match, so reject selector chain */
		if (*match == false)
			return CSS_OK;

		if (detail->next)
			detail++;
		else
			detail = NULL;
	}

	/* From inside its shadow root, an element is only seen by :host */
	if (is_host && asks_host == false) {
		*match = false;
		return CSS_OK;
	}

	/* Return the applicable pseudo element, if required */
	if (pseudo_element != NULL)
		*pseudo_element = pseudo;

	return CSS_OK;
}

static inline bool match_nth(int32_t a, int32_t b, int32_t count)
{
	const int64_t delta = (int64_t) count - b;

	if (a == 0)
		return delta == 0;

	return delta % a == 0 && delta / a >= 0;
}

/**
 * Match one of the selectors of an argument
 *
 * \param ctx       Selection context
 * \param node      The element
 * \param selector  The selector, from its last part
 * \param state     Selection state
 * \param match     Pointer to location to receive the result
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error match_inner(css_select_ctx *ctx, void *node,
		const css_selector *selector, css_select_state *state,
		bool *match)
{
	enum chain_result result;
	css_error error;

	if (selector->data.qname.name != ctx->str.universal) {
		error = state->handler->node_has_name(state->pw, node,
				&selector->data.qname, match);
		if (error != CSS_OK || *match == false)
			return error;
	}
	error = match_details(ctx, node, &selector->data, state, match, NULL);
	if (error != CSS_OK || *match == false)
		return error;
	error = match_combinators(ctx, selector, state, node, false, false,
			&result);
	*match = result == CHAIN_MATCH;

	return error;
}

/** Tell if an element matches one of the selectors of an argument */
css_error match_list(css_select_ctx *ctx, void *node,
		const css_selector_list *list, css_select_state *state,
		bool *match)
{
	css_error error;
	uint32_t i;

	*match = false;
	for (i = 0; i < list->count && *match == false; i++) {
		error = match_inner(ctx, node, list->items[i], state, match);
		if (error != CSS_OK)
			return error;
	}

	return CSS_OK;
}

/**
 * Search the elements for one relative selector of :has()
 *
 * \param ctx       Selection context
 * \param anchor    The element with the :has()
 * \param selector  The selector
 * \param state     Selection state
 * \param match     Pointer to location to receive the result
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error match_relative(css_select_ctx *ctx, void *anchor,
		const css_selector *selector, css_select_state *state,
		bool *match)
{
	const css_selector *s;
	bool beside = false, far = false, one_row = true;
	uint32_t steps = 0, deepest = 0, depth = 0;
	void *node, *next;
	css_error error;

	for (s = selector; s->combinator != NULL; s = s->combinator) {
		beside = s->data.comb == CSS_COMBINATOR_SIBLING ||
				s->data.comb == CSS_COMBINATOR_GENERIC_SIBLING;
		far |= s->data.comb == CSS_COMBINATOR_ANCESTOR;
		one_row &= s->data.comb == CSS_COMBINATOR_SIBLING;
		deepest += beside == false;
		steps++;
	}
	if (far)
		deepest = UINT32_MAX;
	else if (beside == false)
		deepest--;

	error = beside ? state->handler->node_next_sibling(state->pw, anchor,
			&node) : state->handler->node_first_child(state->pw,
			anchor, &node);
	while (error == CSS_OK && node != NULL) {
		error = match_inner(ctx, node, selector, state, match);
		if (error != CSS_OK || *match || (one_row && --steps == 0))
			return error;
		next = NULL;
		if (depth < deepest) {
			error = state->handler->node_first_child(state->pw,
					node, &next);
			depth += next != NULL;
		}
		while (error == CSS_OK && next == NULL) {
			error = state->handler->node_next_sibling(state->pw,
					node, &next);
			if (error != CSS_OK || next != NULL || depth == 0)
				break;
			depth--;
			error = state->handler->parent_node(state->pw, node,
					&node);
		}
		node = next;
	}

	return error;
}

/** Whether a selector of :has() starts with the siblings of the element. */
static bool looks_beside(const css_selector_list *list)
{
	const css_selector *s;
	uint32_t i;

	for (i = 0; i < list->count; i++) {
		s = list->items[i];
		while (s->combinator != NULL && s->combinator->combinator !=
				NULL)
			s = s->combinator;
		if (s->data.comb == CSS_COMBINATOR_SIBLING ||
				s->data.comb == CSS_COMBINATOR_GENERIC_SIBLING)
			return true;
	}
	return false;
}

/** Tell if an element matches :has() */
css_error match_has(css_select_ctx *ctx, void *node,
		const css_selector_list *list, css_select_state *state,
		bool *match)
{
	void *anchor = state->anchor;
	css_error error = CSS_OK;
	uint32_t i;

	*match = false;
	state->anchor = node;
	for (i = 0; i < list->count && error == CSS_OK && *match == false; i++)
		error = match_relative(ctx, node, list->items[i], state, match);
	state->anchor = anchor;
	if (state->handler->node_asks_has != NULL && state->asking == false)
		state->handler->node_asks_has(state->pw, node,
				state->host != NULL || anchor != NULL ||
				state->scope_root != NULL ? NULL : list,
				looks_beside(list), *match);

	return error;
}

/* exported function documented in libcss/select.h */
css_error css_select_has(css_select_ctx *ctx, void *node, const void *list,
		const css_media *media, css_select_handler *handler, void *pw,
		bool *match)
{
	static const css_tree tree = { .relation = CSS_TREE_OWN };
	css_select_state *state = calloc(1, sizeof(*state));
	css_error error;

	if (state == NULL)
		return CSS_NOMEM;
	state->media = media;
	state->handler = handler;
	state->pw = pw;
	state->tree = &tree;
	state->asking = true;
	error = match_has(ctx, node, list, state, match);
	free(state);

	return error;
}

/** Tell if an element matches :nth-child() or :nth-last-child() with "of" */
css_error match_nth_of(css_select_ctx *ctx, void *node,
		const css_selector_detail *detail, css_select_state *state,
		bool *match)
{
	const css_selector_list *list = detail->value.list;
	bool last = detail->qname.name == ctx->str.nth_last_child;
	int32_t count = 1;
	css_error error;
	bool same;

	error = match_list(ctx, node, list, state, match);
	if (error != CSS_OK || *match == false)
		return error;
	while (true) {
		if (last)
			error = state->handler->node_next_sibling(state->pw,
					node, &node);
		else
			error = state->handler->sibling_node(state->pw, node,
					&node);
		if (error != CSS_OK)
			return error;
		if (node == NULL)
			break;
		error = match_list(ctx, node, list, state, &same);
		if (error != CSS_OK)
			return error;
		count += same;
	}
	*match = match_nth(list->a, list->b, count);

	return CSS_OK;
}

css_error match_detail(css_select_ctx *ctx, void *node,
		const css_selector_detail *detail, css_select_state *state,
		bool *match, css_pseudo_element *pseudo_element)
{
	css_error error = CSS_OK;
	css_node_flags flags = CSS_NODE_FLAGS_TAINT_PSEUDO_CLASS;
	void *host = state->host;

	switch (detail->type) {
	case CSS_SELECTOR_ELEMENT:
		if (detail->negate != 0) {
			/* Only need to test this inside not(), since
			 * it will have been considered as a named node
			 * otherwise. */
			error = state->handler->node_has_name(state->pw, node,
					&detail->qname, match);
		}
		break;
	case CSS_SELECTOR_CLASS:
		error = state->handler->node_has_class(state->pw, node,
				detail->qname.name, match);
		break;
	case CSS_SELECTOR_ID:
		error = state->handler->node_has_id(state->pw, node,
				detail->qname.name, match);
		break;
	case CSS_SELECTOR_PSEUDO_CLASS:
		if (detail->value_type == CSS_SELECTOR_DETAIL_VALUE_LIST) {
			error = match_nth_of(ctx, node, detail, state, match);
		} else if (detail->qname.name == ctx->str.first_child) {
			error = state->handler->node_is_end(state->pw, node,
					false, false, match);
		} else if (detail->qname.name == ctx->str.nth_child) {
			int32_t num_before = 0;

			error = state->handler->node_count_siblings(state->pw,
					node, false, false, &num_before);
			if (error == CSS_OK) {
				int32_t a = detail->value.nth.a;
				int32_t b = detail->value.nth.b;

				*match = match_nth(a, b, num_before + 1);
			}
		} else if (detail->qname.name == ctx->str.nth_last_child) {
			int32_t num_after = 0;

			error = state->handler->node_count_siblings(state->pw,
					node, false, true, &num_after);
			if (error == CSS_OK) {
				int32_t a = detail->value.nth.a;
				int32_t b = detail->value.nth.b;

				*match = match_nth(a, b, num_after + 1);
			}
		} else if (detail->qname.name == ctx->str.nth_of_type) {
			int32_t num_before = 0;

			error = state->handler->node_count_siblings(state->pw,
					node, true, false, &num_before);
			if (error == CSS_OK) {
				int32_t a = detail->value.nth.a;
				int32_t b = detail->value.nth.b;

				*match = match_nth(a, b, num_before + 1);
			}
		} else if (detail->qname.name == ctx->str.nth_last_of_type) {
			int32_t num_after = 0;

			error = state->handler->node_count_siblings(state->pw,
					node, true, true, &num_after);
			if (error == CSS_OK) {
				int32_t a = detail->value.nth.a;
				int32_t b = detail->value.nth.b;

				*match = match_nth(a, b, num_after + 1);
			}
		} else if (detail->qname.name == ctx->str.last_child) {
			error = state->handler->node_is_end(state->pw, node,
					false, true, match);
		} else if (detail->qname.name == ctx->str.first_of_type) {
			error = state->handler->node_is_end(state->pw, node,
					true, false, match);
		} else if (detail->qname.name == ctx->str.last_of_type) {
			error = state->handler->node_is_end(state->pw, node,
					true, true, match);
		} else if (detail->qname.name == ctx->str.only_child) {
			bool last = false;

			error = state->handler->node_is_end(state->pw, node,
					false, false, match);
			if (error == CSS_OK)
				error = state->handler->node_is_end(state->pw,
						node, false, true, &last);
			*match = *match && last;
		} else if (detail->qname.name == ctx->str.only_of_type) {
			bool last = false;

			error = state->handler->node_is_end(state->pw, node,
					true, false, match);
			if (error == CSS_OK)
				error = state->handler->node_is_end(state->pw,
						node, true, true, &last);
			*match = *match && last;
		} else if (detail->qname.name == ctx->str.root) {
			error = state->handler->node_is_root(state->pw,
					node, match);
		} else if (detail->qname.name == ctx->str.empty) {
			error = state->handler->node_is_empty(state->pw,
					node, match);
		} else if (detail->qname.name == ctx->str.link) {
			error = state->handler->node_is_link(state->pw,
					node, match);
			flags = CSS_NODE_FLAGS_NONE;
		} else if (detail->qname.name == ctx->str.visited) {
			error = state->handler->node_is_visited(state->pw,
					node, match);
			flags = CSS_NODE_FLAGS_NONE;
		} else if (detail->qname.name == ctx->str.hover) {
			error = state->handler->node_is_hover(state->pw,
					node, match);
			flags = CSS_NODE_FLAGS_NONE;
		} else if (detail->qname.name == ctx->str.active) {
			error = state->handler->node_is_active(state->pw,
					node, match);
			flags = CSS_NODE_FLAGS_NONE;
		} else if (detail->qname.name == ctx->str.focus) {
			error = state->handler->node_is_focus(state->pw,
					node, match);
			flags = CSS_NODE_FLAGS_NONE;
		} else if (detail->qname.name == ctx->str.target) {
			error = state->handler->node_is_target(state->pw,
					node, match);
		} else if (detail->qname.name == ctx->str.lang) {
			error = state->handler->node_is_lang(state->pw,
					node, detail->value.string, match);
		} else if (detail->qname.name == ctx->str.enabled) {
			error = state->handler->node_is_enabled(state->pw,
					node, match);
		} else if (detail->qname.name == ctx->str.disabled) {
			error = state->handler->node_is_disabled(state->pw,
					node, match);
		} else if (detail->qname.name == ctx->str.checked) {
			error = state->handler->node_is_checked(state->pw,
					node, match);
		} else {
			*match = false;
		}
		add_node_flags(node, state, flags);
		break;
	case CSS_SELECTOR_PSEUDO_ELEMENT:
		*match = true;

		if (detail->qname.name == ctx->str.first_line) {
			*pseudo_element = CSS_PSEUDO_ELEMENT_FIRST_LINE;
		} else if (detail->qname.name == ctx->str.first_letter) {
			*pseudo_element = CSS_PSEUDO_ELEMENT_FIRST_LETTER;
		} else if (detail->qname.name == ctx->str.before) {
			*pseudo_element = CSS_PSEUDO_ELEMENT_BEFORE;
		} else if (detail->qname.name == ctx->str.after) {
			*pseudo_element = CSS_PSEUDO_ELEMENT_AFTER;
		} else if (detail->qname.name == ctx->str.marker) {
			*pseudo_element = CSS_PSEUDO_ELEMENT_MARKER;
		} else if (detail->qname.name == ctx->str.placeholder) {
			*pseudo_element = CSS_PSEUDO_ELEMENT_PLACEHOLDER;
		} else
			*match = false;
		break;
	case CSS_SELECTOR_MATCHES:
		error = match_list(ctx, node, detail->value.list, state, match);
		break;
	case CSS_SELECTOR_HAS:
		error = match_has(ctx, node, detail->value.list, state, match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_PSEUDO_CLASS);
		break;
	case CSS_SELECTOR_ANCHOR:
		*match = node == state->anchor;
		break;
	case CSS_SELECTOR_SCOPE:
	case CSS_SELECTOR_SCOPE_ANCHOR:
		if (state->scope_root != NULL)
			*match = node == state->scope_root;
		else if (host != NULL)
			*match = node == host;
		else
			error = state->handler->node_is_root(state->pw, node,
					match);
		add_node_flags(node, state, flags);
		break;
	case CSS_SELECTOR_HOST:
		*match = node == host && host != NULL;
		if (*match == false || detail->value_type !=
				CSS_SELECTOR_DETAIL_VALUE_LIST)
			break;
		state->host = NULL;
		error = match_list(ctx, node, detail->value.list, state, match);
		state->host = host;
		break;
	case CSS_SELECTOR_PART:
		error = state->handler->node_is_part(state->pw, node,
				tree_way(state), detail->value.string,
				match);
		break;
	case CSS_SELECTOR_STATE:
		error = state->handler->node_has_state(state->pw, node,
				detail->qname.name, detail->value.string,
				match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_PSEUDO_CLASS);
		break;
	case CSS_SELECTOR_ATTRIBUTE:
		error = state->handler->node_has_attribute(state->pw, node,
				&detail->qname, match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_ATTRIBUTE);
		break;
	case CSS_SELECTOR_ATTRIBUTE_EQUAL:
		error = state->handler->node_has_attribute_equal(state->pw,
				node, &detail->qname, detail->value.string,
				detail->letters, match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_ATTRIBUTE);
		break;
	case CSS_SELECTOR_ATTRIBUTE_DASHMATCH:
		error = state->handler->node_has_attribute_dashmatch(state->pw,
				node, &detail->qname, detail->value.string,
				detail->letters, match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_ATTRIBUTE);
		break;
	case CSS_SELECTOR_ATTRIBUTE_INCLUDES:
		error = state->handler->node_has_attribute_includes(state->pw,
				node, &detail->qname, detail->value.string,
				detail->letters, match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_ATTRIBUTE);
		break;
	case CSS_SELECTOR_ATTRIBUTE_PREFIX:
		error = state->handler->node_has_attribute_prefix(state->pw,
				node, &detail->qname, detail->value.string,
				detail->letters, match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_ATTRIBUTE);
		break;
	case CSS_SELECTOR_ATTRIBUTE_SUFFIX:
		error = state->handler->node_has_attribute_suffix(state->pw,
				node, &detail->qname, detail->value.string,
				detail->letters, match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_ATTRIBUTE);
		break;
	case CSS_SELECTOR_ATTRIBUTE_SUBSTRING:
		error = state->handler->node_has_attribute_substring(state->pw,
				node, &detail->qname, detail->value.string,
				detail->letters, match);
		add_node_flags(node, state, CSS_NODE_FLAGS_TAINT_ATTRIBUTE);
		break;
	}

	/* Invert match, if the detail requests it */
	if (error == CSS_OK && detail->negate != 0)
		*match = !*match;

	return error;
}

/**
 * Add an item to a list that grows in steps of a power of two.
 *
 * \param list   The list
 * \param count  Number of items in the list
 * \param size   Size of an item
 * \return The list with room for another item, or NULL
 */
static void *grow_list(void *list, uint32_t count, size_t size)
{
	if (count != 0 && (count < 8 || (count & (count - 1)) != 0))
		return list;

	return realloc(list, (count == 0 ? 8 : count * 2) * size);
}

/**
 * Note a custom property or a declaration with references.
 *
 * \param opv    First code of the declaration
 * \param style  The style, updated to what follows the declaration
 * \param state  Selection state
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error cascade_text(css_code_t opv, css_style *style,
		css_select_state *state)
{
	lwc_string *name, *value;
	css_custom_declaration *custom;
	css_reference_declaration *reference;
	css_style unset;
	css_error error;
	uint32_t count;

	css__stylesheet_string_get(style->sheet, style->bytecode[0], &name);
	css__stylesheet_string_get(style->sheet, style->bytecode[1], &value);
	advance_bytecode(style, 2 * sizeof(css_code_t));

	if (getOpcode(opv) == OP_CUSTOM) {
		custom = grow_list(state->custom, state->n_custom,
				sizeof(*custom));
		if (custom == NULL)
			return CSS_NOMEM;
		state->custom = custom;
		custom += state->n_custom;
		memset(custom, 0, sizeof(*custom));
		custom->variable.name = name;
		custom->variable.value = value;
		custom->rank.set = 1;
		custom->rank.origin = state->current_origin;
		custom->rank.important = isImportant(opv);
		custom->rank.specificity = state->current_specificity;
		custom->rank.layer = state->current_layer;
		custom->order = state->n_custom++;
		custom->pseudo = state->current_pseudo;
		return CSS_OK;
	}

	count = *style->bytecode;
	advance_bytecode(style, sizeof(css_code_t));
	unset = *style;
	unset.used = count;
	advance_bytecode(style, count * sizeof(css_code_t));

	if (state->n_references == UINT16_MAX)
		return CSS_OK;
	reference = grow_list(state->references, state->n_references,
			sizeof(*reference));
	if (reference == NULL)
		return CSS_NOMEM;
	state->references = reference;
	reference += state->n_references;
	reference->sheet = style->sheet;
	reference->property = name;
	reference->value = value;
	reference->pseudo = state->current_pseudo;

	state->reference = ++state->n_references;
	error = cascade_style(&unset, state);
	state->reference = 0;

	return error;
}

/** Get 1 for a logical property that does not change with the direction. */
static unsigned int logical_axis(opcode_t op)
{
	switch (op) {
	case CSS_PROP_MARGIN_TOP:
	case CSS_PROP_MARGIN_BOTTOM:
	case CSS_PROP_WIDTH:
	case CSS_PROP_HEIGHT:
	case CSS_PROP_OVERFLOW_X:
	case CSS_PROP_OVERFLOW_Y:
		return 1;
	default:
		return 2;
	}
}

/**
 * Find the property that a logical one stands for.
 *
 * The parser writes logical properties for text from left to right and lines
 * from top to bottom.
 *
 * \param opv    the property that the parser wrote
 * \param sides  way of the text, from \ref find_sides
 */
static css_code_t swap_sides(css_code_t opv, unsigned int sides)
{
	static const uint16_t names[][4] = {
		{ CSS_PROP_MARGIN_TOP, CSS_PROP_MARGIN_RIGHT,
				CSS_PROP_MARGIN_BOTTOM, CSS_PROP_MARGIN_LEFT },
		{ CSS_PROP_PADDING_TOP, CSS_PROP_PADDING_RIGHT,
				CSS_PROP_PADDING_BOTTOM,
				CSS_PROP_PADDING_LEFT },
		{ CSS_PROP_TOP, CSS_PROP_RIGHT, CSS_PROP_BOTTOM,
				CSS_PROP_LEFT },
		{ CSS_PROP_BORDER_TOP_COLOR, CSS_PROP_BORDER_RIGHT_COLOR,
				CSS_PROP_BORDER_BOTTOM_COLOR,
				CSS_PROP_BORDER_LEFT_COLOR },
		{ CSS_PROP_BORDER_TOP_STYLE, CSS_PROP_BORDER_RIGHT_STYLE,
				CSS_PROP_BORDER_BOTTOM_STYLE,
				CSS_PROP_BORDER_LEFT_STYLE },
		{ CSS_PROP_BORDER_TOP_WIDTH, CSS_PROP_BORDER_RIGHT_WIDTH,
				CSS_PROP_BORDER_BOTTOM_WIDTH,
				CSS_PROP_BORDER_LEFT_WIDTH }
	};
	static const uint16_t sizes[][2] = {
		{ CSS_PROP_WIDTH, CSS_PROP_HEIGHT },
		{ CSS_PROP_MIN_WIDTH, CSS_PROP_MIN_HEIGHT },
		{ CSS_PROP_MAX_WIDTH, CSS_PROP_MAX_HEIGHT },
		{ CSS_PROP_OVERFLOW_X, CSS_PROP_OVERFLOW_Y },
		{ CSS_PROP_CONTAIN_INTRINSIC_WIDTH,
				CSS_PROP_CONTAIN_INTRINSIC_HEIGHT }
	};
	static const uint16_t corners[4] = {
		CSS_PROP_BORDER_TOP_LEFT_RADIUS,
		CSS_PROP_BORDER_TOP_RIGHT_RADIUS,
		CSS_PROP_BORDER_BOTTOM_RIGHT_RADIUS,
		CSS_PROP_BORDER_BOTTOM_LEFT_RADIUS
	};
	uint16_t op = getOpcode(opv), real = op;
	unsigned char side[4];
	size_t i, j, k;

	if (op == CSS_PROP_FLOAT && (sides & 1) != 0)
		return buildOPV(op, getFlags(opv), getValue(opv) == FLOAT_LEFT ?
				FLOAT_RIGHT : FLOAT_LEFT);
	if (op == CSS_PROP_CLEAR && (sides & 1) != 0)
		return buildOPV(op, getFlags(opv), getValue(opv) == CLEAR_LEFT ?
				CLEAR_RIGHT : CLEAR_LEFT);
	css_writing_mode_sides(sides >> 1, (sides & 1) != 0, side);
	for (i = 0; i < N_ELEMENTS(names); i++)
		for (j = 0; j < 4; j++)
			if (op == names[i][j])
				real = names[i][side[j]];
	for (i = 0; i < N_ELEMENTS(sizes) &&
			sides >> 1 != CSS_WRITING_MODE_HORIZONTAL_TB; i++)
		for (j = 0; j < 2; j++)
			if (op == sizes[i][j])
				real = sizes[i][1 - j];
	for (i = 0; i < 4; i++) {
		if (op != corners[i])
			continue;
		j = side[i < 2 ? 0 : 2];
		k = side[i == 0 || i == 3 ? 3 : 1];
		real = corners[j == 0 || k == 0 ? (j == 3 || k == 3 ? 0 : 1) :
				(j == 3 || k == 3 ? 3 : 2)];
	}
	return real == op ? opv : buildOPV(real, getFlags(opv),
			getValue(opv));
}

/**
 * Find the way of the text of the element that a style was selected for.
 *
 * \return 1 if it is right to left, plus two times the writing mode
 */
static unsigned int find_sides(css_select_state *state,
		const css_computed_style *parent)
{
	const prop_state *prop = &state->props[CSS_PROP_WRITING_MODE]
			[CSS_PSEUDO_ELEMENT_NONE];
	uint8_t mode = CSS_WRITING_MODE_INHERIT;

	if (prop->set && prop->explicit_default == FLAG_VALUE__NONE)
		mode = css_computed_writing_mode(
				state->results->styles[CSS_PSEUDO_ELEMENT_NONE]);
	else if (prop->explicit_default == FLAG_VALUE_INITIAL)
		mode = CSS_WRITING_MODE_HORIZONTAL_TB;
	if (mode == CSS_WRITING_MODE_INHERIT && parent != NULL)
		mode = css_computed_writing_mode(parent);
	if (mode == CSS_WRITING_MODE_INHERIT)
		mode = CSS_WRITING_MODE_HORIZONTAL_TB;
	return is_rtl(state, parent) + 2 * mode;
}

/** Whether the element that a style was selected for is right to left. */
static bool is_rtl(css_select_state *state, const css_computed_style *parent)
{
	const prop_state *prop = &state->props[CSS_PROP_DIRECTION]
			[CSS_PSEUDO_ELEMENT_NONE];
	uint8_t type = CSS_DIRECTION_INHERIT;

	if (prop->set && prop->explicit_default == FLAG_VALUE__NONE)
		type = css_computed_direction(
				state->results->styles[CSS_PSEUDO_ELEMENT_NONE]);
	else if (prop->explicit_default == FLAG_VALUE_INITIAL)
		return false;
	if (type == CSS_DIRECTION_INHERIT && parent != NULL)
		type = css_computed_direction(parent);
	return type == CSS_DIRECTION_RTL;
}

css_error cascade_style(const css_style *style, css_select_state *state)
{
	css_style s = *style;

	while (s.used > 0) {
		opcode_t op;
		css_error error;
		css_code_t opv = *s.bytecode;

		advance_bytecode(&s, sizeof(opv));

		if ((getFlags(opv) & FLAG_LOGICAL) != 0) {
			state->logical |= logical_axis(getOpcode(opv));
			if (state->sides != CSS_PLAIN_SIDES)
				opv = swap_sides(opv, state->sides);
		}
		op = getOpcode(opv);

		if (op >= OP_CUSTOM)
			error = cascade_text(opv, &s, state);
		else
			error = prop_dispatch[op].cascade(opv, &s, state);
		if (error != CSS_OK)
			return error;
	}

	return CSS_OK;
}

/* Function documented in select.h */
css_error css__select_cascade(const css_style *style, css_select_state *state)
{
	return cascade_style(style, state);
}

/**
 * Test if a declaration replaces an earlier one.
 *
 * \param existing     Place of the earlier declaration in the cascade
 * \param origin       Origin of the new one
 * \param important    Importance of the new one
 * \param specificity  Specificity of the new one
 * \param layer        Place of the layer of the new one
 * \return Whether the new one wins
 */
static bool outranks(const prop_state *existing, css_origin origin,
		bool important, uint32_t specificity, uint32_t layer)
{
	bool outranks = false;

	/* Sorting on origin & importance gives the following:
	 *
	 *           | UA, - | UA, i | USER, - | USER, i | AUTHOR, - | AUTHOR, i
	 *           |----------------------------------------------------------
	 * UA    , - |   S       S       Y          Y         Y           Y
	 * UA    , i |   S       S       Y          Y         Y           Y
	 * USER  , - |   -       -       S          Y         Y           Y
	 * USER  , i |   -       -       -          S         -           -
	 * AUTHOR, - |   -       -       -          Y         S           Y
	 * AUTHOR, i |   -       -       -          Y         -           S
	 *
	 * Where the columns represent the origin/importance of the property
	 * being considered and the rows represent the origin/importance of
	 * the existing property.
	 *
	 * - means that the existing property must be preserved
	 * Y means that the new property must be applied
	 * S means that the specificities of the rules must be considered.
	 *
	 * If specificities are considered, the highest specificity wins.
	 * If specificities are equal, then the rule defined last wins.
	 *
	 * We have no need to explicitly consider the ordering of rules if
	 * the specificities are the same because:
	 *
	 * a) We process stylesheets in order
	 * b) The selector hash chains within a sheet are ordered such that
	 *    more specific rules come after less specific ones and, when
	 *    specificities are identical, rules defined later occur after
	 *    those defined earlier.
	 *
	 * Therefore, where we consider specificity, below, the property
	 * currently being considered will always be applied if its specificity
	 * is greater than or equal to that of the existing property.
	 */

	if (existing->set == 0) {
		/* Property hasn't been set before, new one wins */
		outranks = true;
	} else {
		assert(CSS_ORIGIN_UA < CSS_ORIGIN_USER);
		assert(CSS_ORIGIN_USER < CSS_ORIGIN_AUTHOR);

		if (existing->origin < origin) {
			/* New origin has more weight than existing one.
			 * Thus, new property wins, except when the existing
			 * one is USER, i. */
			if (existing->important == 0 ||
					existing->origin != CSS_ORIGIN_USER) {
				outranks = true;
			}
		} else if (existing->origin == origin) {
			/* Origins are identical, consider importance, except
			 * for UA stylesheets, when specificity is always
			 * considered (as importance is meaningless) */
			if (existing->origin == CSS_ORIGIN_UA) {
				if (specificity >=
						existing->specificity) {
					outranks = true;
				}
			} else if (existing->important == 0 && important) {
				/* New is more important than old. */
				outranks = true;
			} else if (existing->important && important == false) {
				/* Old is more important than new */
			} else if (important && existing->specificity !=
					specificity && (specificity ==
					UINT32_MAX || existing->specificity ==
					UINT32_MAX)) {
				/* The inline style wins over all layers */
				outranks = specificity == UINT32_MAX;
			} else if (existing->layer != layer) {
				/* Later layers win, or earlier ones for
				 * what is important */
				outranks = (existing->layer < layer) !=
						important;
			} else {
				/* Same importance, consider specificity */
				if (specificity >=
						existing->specificity) {
					outranks = true;
				}
			}
		} else {
			/* Existing origin has more weight than new one.
			 * Thus, existing property wins, except when the new
			 * one is USER, i. */
			if (origin == CSS_ORIGIN_USER &&
					important) {
				outranks = true;
			}
		}
	}

	return outranks;
}

/** Tell if the layer of the current declaration is left out. */
static bool is_left_out(const css_select_state *state, uint32_t limit)
{
	return limit != 0 && state->current_origin == CSS_ORIGIN_AUTHOR &&
			(state->current_specificity == UINT32_MAX ||
			state->current_layer >= limit);
}

bool css__outranks_existing(uint16_t op, bool important, css_select_state *state,
		enum flag_value explicit_default)
{
	prop_state *existing = &state->props[op][state->current_pseudo];

	if (state->resolving != 0) {
		if (existing->set == 0 ||
				existing->reference != state->resolving)
			return false;
		existing->explicit_default = explicit_default;
		return true;
	}

	if (state->limits != NULL && is_left_out(state,
			(*state->limits)[op][state->current_pseudo]))
		return false;
	if (outranks(existing, state->current_origin, important,
			state->current_specificity, state->current_layer) ==
			false)
		return false;
	state->reverts_layer |= explicit_default == FLAG_VALUE_REVERT_LAYER;

	/* The new property is about to replace the old one.
	 * Update our state to reflect this. */
	existing->set = 1;
	existing->specificity = state->current_specificity;
	existing->layer = state->current_layer;
	existing->origin = state->current_origin;
	existing->important = important;
	existing->explicit_default = explicit_default;
	existing->reference = state->reference;

	return true;
}

/******************************************************************************
 * Debug helpers                                                              *
 ******************************************************************************/
#ifdef DEBUG_CHAIN_MATCHING
void dump_chain(const css_selector *selector)
{
	const css_selector_detail *detail = &selector->data;

	if (selector->data.comb != CSS_COMBINATOR_NONE)
		dump_chain(selector->combinator);

	if (selector->data.comb == CSS_COMBINATOR_ANCESTOR)
		fprintf(stderr, " ");
	else if (selector->data.comb == CSS_COMBINATOR_SIBLING)
		fprintf(stderr, " + ");
	else if (selector->data.comb == CSS_COMBINATOR_PARENT)
		fprintf(stderr, " > ");

	do {
		switch (detail->type) {
		case CSS_SELECTOR_ELEMENT:
			if (lwc_string_length(detail->name) == 1 &&
				lwc_string_data(detail->name)[0] == '*' &&
					detail->next == 1) {
				break;
			}
			fprintf(stderr, "%.*s",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name));
			break;
		case CSS_SELECTOR_CLASS:
			fprintf(stderr, ".%.*s",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name));
			break;
		case CSS_SELECTOR_ID:
			fprintf(stderr, "#%.*s",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name));
			break;
		case CSS_SELECTOR_PSEUDO_CLASS:
		case CSS_SELECTOR_PSEUDO_ELEMENT:
			fprintf(stderr, ":%.*s",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name));

			if (detail->value != NULL) {
				fprintf(stderr, "(%.*s)",
					(int) lwc_string_length(detail->value),
					lwc_string_data(detail->value));
			}
			break;
		case CSS_SELECTOR_ATTRIBUTE:
			fprintf(stderr, "[%.*s]",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name));
			break;
		case CSS_SELECTOR_ATTRIBUTE_EQUAL:
			fprintf(stderr, "[%.*s=\"%.*s\"]",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name),
					(int) lwc_string_length(detail->value),
					lwc_string_data(detail->value));
			break;
		case CSS_SELECTOR_ATTRIBUTE_DASHMATCH:
			fprintf(stderr, "[%.*s|=\"%.*s\"]",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name),
					(int) lwc_string_length(detail->value),
					lwc_string_data(detail->value));
			break;
		case CSS_SELECTOR_ATTRIBUTE_INCLUDES:
			fprintf(stderr, "[%.*s~=\"%.*s\"]",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name),
					(int) lwc_string_length(detail->value),
					lwc_string_data(detail->value));
			break;
		case CSS_SELECTOR_ATTRIBUTE_PREFIX:
			fprintf(stderr, "[%.*s^=\"%.*s\"]",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name),
					(int) lwc_string_length(detail->value),
					lwc_string_data(detail->value));
			break;
		case CSS_SELECTOR_ATTRIBUTE_SUFFIX:
			fprintf(stderr, "[%.*s$=\"%.*s\"]",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name),
					(int) lwc_string_length(detail->value),
					lwc_string_data(detail->value));
			break;
		case CSS_SELECTOR_ATTRIBUTE_SUBSTRING:
			fprintf(stderr, "[%.*s*=\"%.*s\"]",
					(int) lwc_string_length(detail->name),
					lwc_string_data(detail->name),
					(int) lwc_string_length(detail->value),
					lwc_string_data(detail->value));
			break;
		}

		if (detail->next)
			detail++;
		else
			detail = NULL;
	} while (detail);
}
#endif

