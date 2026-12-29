/*
 * This file is part of LibCSS.
 * Licensed under the MIT License,
 *		  http://www.opensource.org/licenses/mit-license.php
 * Copyright 2008 John-Mark Bell <jmb@netsurf-browser.org>
 */

#include <assert.h>
#include <string.h>
#include <strings.h>

#include <parserutils/utils/stack.h>

#include "stylesheet.h"
#include "lex/lex.h"
#include "parse/animation.h"
#include "parse/font_face.h"
#include "parse/important.h"
#include "parse/language.h"
#include "parse/mq.h"
#include "parse/nesting.h"
#include "parse/parse.h"
#include "parse/propstrings.h"
#include "parse/properties/properties.h"
#include "parse/properties/utils.h"
#include "parse/svg.h"
#include "select/variables.h"

#include "utils/parserutilserror.h"
#include "utils/utils.h"

typedef struct context_entry {
	css_parser_event type;		/**< Type of entry */
	void *data;			/**< Data for context */
} context_entry;

/* Event handlers */
static css_error language_handle_event(css_parser_event type,
		const parserutils_vector *tokens, void *pw);
static css_error handleStartStylesheet(css_language *c,
		const parserutils_vector *vector);
static css_error handleEndStylesheet(css_language *c,
		const parserutils_vector *vector);
static css_error handleStartRuleset(css_language *c,
		const parserutils_vector *vector);
static css_error handleEndRuleset(css_language *c,
		const parserutils_vector *vector);
static css_error handleStartAtRule(css_language *c,
		const parserutils_vector *vector);
static css_error handleEndAtRule(css_language *c,
		const parserutils_vector *vector);
static css_error handleStartBlock(css_language *c,
		const parserutils_vector *vector);
static css_error handleEndBlock(css_language *c,
		const parserutils_vector *vector);
static css_error handleBlockContent(css_language *c,
		const parserutils_vector *vector);
static css_error handleEndBlockContent(css_language *c,
		const parserutils_vector *vector);
static css_error handleDeclaration(css_language *c,
		const parserutils_vector *vector);
static css_error handleInStyle(css_language *c);
static bool isWord(const css_token *token, css_token_type type,
		const char *word);
static css_error handleNested(css_language *c);

/* At-rule parsing */
static css_error addNamespace(css_language *c,
		lwc_string *prefix, lwc_string *uri);
static css_error lookupNamespace(css_language *c,
		lwc_string *prefix, lwc_string **uri);

/* Selector list parsing */
static css_error parseClass(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_selector_detail *specific);
static css_error parseAttrib(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_selector_detail *specific);
static css_error parseNth(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_selector_detail_value *value);
/** Places that a selector can be in */
#define INSIDE_ARGUMENT 1	/**< the argument of a pseudo class */
#define INSIDE_HAS 2		/**< somewhere in :has() */
#define INSIDE_RELATIVE 4	/**< directly in :has() */
#define INSIDE_SCOPE 8		/**< directly in the limits of a scope */

static css_error parseArgument(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, bool forgiving,
		css_selector_list **result);
static css_error parseWords(const parserutils_vector *vector, int32_t *ctx,
		bool numbers, lwc_string **result);
static css_error parsePseudoElement(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		const css_token *token, unsigned int inside,
		css_selector_detail *specific);
static css_error parseOtherPseudo(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		const css_token *token, unsigned int inside,
		css_selector_detail *specific);
static css_error parsePseudo(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector_detail *specific);
static css_error parseSpecific(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector_detail *specific);
static css_error parseAppendSpecific(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector **parent);
static css_error parseSelectorSpecifics(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector **parent);
static css_error parseTypeSelector(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_qname *qname);
static css_error parseSimpleSelector(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector **result);
static css_error parseCombinator(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_combinator *result);
static css_error parseSelector(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector **result);
static css_error parseSelectorList(css_language *c,
		const parserutils_vector *vector, css_rule *rule);

/* Declaration parsing */
static css_error parseProperty(css_language *c,
		const css_token *property, const parserutils_vector *vector,
		int32_t *ctx, css_rule *rule);

/**
 * Create a CSS language parser
 *
 * \param sheet	    The stylesheet object to parse for
 * \param parser    The core parser object to use
 * \param language  Pointer to location to receive parser object
 * \return CSS_OK on success,
 *	   CSS_BADPARM on bad parameters,
 *	   CSS_NOMEM on memory exhaustion
 */
css_error css__language_create(css_stylesheet *sheet, css_parser *parser,
		void **language)
{
	css_language *c;
	css_parser_optparams params;
	parserutils_error perror;
	css_error error;

	if (sheet == NULL || parser == NULL || language == NULL)
		return CSS_BADPARM;

	c = malloc(sizeof(css_language));
	if (c == NULL)
		return CSS_NOMEM;

	perror = parserutils_stack_create(sizeof(context_entry),
			STACK_CHUNK, &c->context);
	if (perror != PARSERUTILS_OK) {
		free(c);
		return css_error_from_parserutils_error(perror);
	}

	params.event_handler.handler = language_handle_event;
	params.event_handler.pw = c;
	error = css__parser_setopt(parser, CSS_PARSER_EVENT_HANDLER, &params);
	if (error != CSS_OK) {
		parserutils_stack_destroy(c->context);
		free(c);
		return error;
	}

	c->sheet = sheet;
	c->state = CHARSET_PERMITTED;
	c->default_namespace = NULL;
	c->namespaces = NULL;
	c->num_namespaces = 0;
	c->strings = sheet->propstrings;
	c->selectors = NULL;
	c->selectors_len = 0;
	c->after_nested = false;
	c->depth = 0;

	*language = c;

	return CSS_OK;
}

/**
 * Destroy a CSS language parser
 *
 * \param language  The parser to destroy
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error css__language_destroy(css_language *language)
{
	uint32_t i;

	if (language == NULL)
		return CSS_BADPARM;

	lwc_string_unref(language->default_namespace);

	if (language->namespaces != NULL) {
		for (i = 0; i < language->num_namespaces; i++) {
			lwc_string_unref(language->namespaces[i].prefix);
			lwc_string_unref(language->namespaces[i].uri);
		}

		free(language->namespaces);
	}

	parserutils_stack_destroy(language->context);
	free(language->selectors);

	free(language);

	return CSS_OK;
}

/**
 * Handler for core parser events
 *
 * \param type	  The event type
 * \param tokens  Vector of tokens read since last event, or NULL
 * \param pw	  Pointer to handler context
 * \return CSS_OK on success, CSS_INVALID to indicate parse error,
 *	   appropriate error otherwise.
 */
css_error language_handle_event(css_parser_event type,
		const parserutils_vector *tokens, void *pw)
{
	css_language *language = (css_language *) pw;

	switch (type) {
	case CSS_PARSER_START_STYLESHEET:
		return handleStartStylesheet(language, tokens);
	case CSS_PARSER_END_STYLESHEET:
		return handleEndStylesheet(language, tokens);
	case CSS_PARSER_START_RULESET:
		return handleStartRuleset(language, tokens);
	case CSS_PARSER_END_RULESET:
		return handleEndRuleset(language, tokens);
	case CSS_PARSER_START_ATRULE:
		return handleStartAtRule(language, tokens);
	case CSS_PARSER_END_ATRULE:
		return handleEndAtRule(language, tokens);
	case CSS_PARSER_START_BLOCK:
		return handleStartBlock(language, tokens);
	case CSS_PARSER_END_BLOCK:
		return handleEndBlock(language, tokens);
	case CSS_PARSER_BLOCK_CONTENT:
		return handleBlockContent(language, tokens);
	case CSS_PARSER_END_BLOCK_CONTENT:
		return handleEndBlockContent(language, tokens);
	case CSS_PARSER_DECLARATION:
		return handleDeclaration(language, tokens);
	case CSS_PARSER_IN_STYLE:
		return handleInStyle(language);
	case CSS_PARSER_NESTED:
		return handleNested(language);
	}

	return CSS_OK;
}

/******************************************************************************
 * Parser stages							      *
 ******************************************************************************/

css_error handleStartStylesheet(css_language *c,
		const parserutils_vector *vector)
{
	parserutils_error perror;
	context_entry entry = { CSS_PARSER_START_STYLESHEET, NULL };

	UNUSED(vector);

	assert(c != NULL);

	perror = parserutils_stack_push(c->context, (void *) &entry);
	if (perror != PARSERUTILS_OK) {
		return css_error_from_parserutils_error(perror);
	}

	return CSS_OK;
}

css_error handleEndStylesheet(css_language *c, const parserutils_vector *vector)
{
	parserutils_error perror;
	context_entry *entry;

	UNUSED(vector);

	assert(c != NULL);

	entry = parserutils_stack_get_current(c->context);
	if (entry == NULL || entry->type != CSS_PARSER_START_STYLESHEET)
		return CSS_INVALID;

	perror = parserutils_stack_pop(c->context, NULL);
	if (perror != PARSERUTILS_OK) {
		return css_error_from_parserutils_error(perror);
	}

	return CSS_OK;
}

/** Remember the selectors of the rule that starts, for the rules in it. */
static css_error keepSelectors(css_language *c)
{
	css_nested_text text = { NULL, 0, 0, false };
	const char *source;
	size_t len;
	char *copy;

	c->after_nested = false;
	source = css__parser_get_source(c->sheet->parser, &len);
	if (css__nested_scope(source, len, &text)) {
		free(c->selectors);
		c->selectors = text.data;
		c->selectors_len = text.used;
		return CSS_OK;
	}
	free(text.data);
	if (len > c->selectors_len || c->selectors == NULL) {
		copy = realloc(c->selectors, len + 1);
		if (copy == NULL)
			return CSS_NOMEM;
		c->selectors = copy;
	}
	memcpy(c->selectors, source, len);
	c->selectors[len] = '\0';
	c->selectors_len = len;
	return CSS_OK;
}

css_error handleStartRuleset(css_language *c, const parserutils_vector *vector)
{
	parserutils_error perror;
	css_error error;
	context_entry entry = { CSS_PARSER_START_RULESET, NULL };
	context_entry *cur;
	css_rule *parent_rule = NULL;
	css_rule *rule = NULL;

	assert(c != NULL);

	/* Retrieve parent rule from stack, if any */
	cur = parserutils_stack_get_current(c->context);
	if (cur != NULL && cur->type != CSS_PARSER_START_STYLESHEET)
		parent_rule = cur->data;

	error = css__stylesheet_rule_create(c->sheet, CSS_RULE_SELECTOR, &rule);
	if (error != CSS_OK)
		return error;

	if (vector != NULL) {
		/* Parse selectors, if there are any */
		error = parseSelectorList(c, vector, rule);
		if (error != CSS_OK) {
			css__stylesheet_rule_destroy(c->sheet, rule);
			return error;
		}
		error = keepSelectors(c);
		if (error != CSS_OK) {
			css__stylesheet_rule_destroy(c->sheet, rule);
			return error;
		}
	}

	entry.data = rule;

	perror = parserutils_stack_push(c->context, (void *) &entry);
	if (perror != PARSERUTILS_OK) {
		css__stylesheet_rule_destroy(c->sheet, rule);
		return css_error_from_parserutils_error(perror);
	}

	error = css__stylesheet_add_rule(c->sheet, rule, parent_rule);
	if (error != CSS_OK) {
		parserutils_stack_pop(c->context, NULL);
		css__stylesheet_rule_destroy(c->sheet, rule);
		return error;
	}

	/* Flag that we've had a valid rule, so @import/@namespace/@charset
	 * have no effect. */
	c->state = HAD_RULE;

	/* Rule is now owned by the sheet, so no need to destroy it */

	return CSS_OK;
}

css_error handleEndRuleset(css_language *c, const parserutils_vector *vector)
{
	parserutils_error perror;
	context_entry *entry;

	UNUSED(vector);

	assert(c != NULL);

	entry = parserutils_stack_get_current(c->context);
	if (entry == NULL || entry->type != CSS_PARSER_START_RULESET)
		return CSS_INVALID;

	perror = parserutils_stack_pop(c->context, NULL);
	if (perror != PARSERUTILS_OK) {
		return css_error_from_parserutils_error(perror);
	}

	return CSS_OK;
}

/** Test if a word is the name of the \@supports rule */
static bool isSupports(lwc_string *word)
{
	return lwc_string_length(word) == 8 &&
			strncasecmp(lwc_string_data(word), "supports", 8) == 0;
}

/** Test if a word is the name of the \@layer rule */
static bool isLayer(lwc_string *word)
{
	return lwc_string_length(word) == 5 &&
			strncasecmp(lwc_string_data(word), "layer", 5) == 0;
}

/** Test if a word is the name of the \@container rule */
static bool isContainer(lwc_string *word)
{
	return lwc_string_length(word) == 9 &&
			strncasecmp(lwc_string_data(word), "container", 9) == 0;
}

/** Test if a token is a word that all properties have in common. */
static bool isWideWord(const css_token *token)
{
	static const char *const words[] = { "initial", "inherit", "unset",
			"revert", "revert-layer", "default" };
	size_t i;

	for (i = 0; i < N_ELEMENTS(words); i++)
		if (lwc_string_length(token->idata) == strlen(words[i]) &&
				strncasecmp(lwc_string_data(token->idata),
				words[i], strlen(words[i])) == 0)
			return true;
	return false;
}

/**
 * Read the names of layers.
 *
 * \param vector  Tokens
 * \param ctx     Place in the tokens, updated
 * \param count   Updated to the number of names
 * \param names   Updated to the names with commas, or an empty string
 * \return CSS_OK on success, CSS_INVALID if the names are not valid,
 *         appropriate error otherwise
 */
static css_error parseLayerNames(const parserutils_vector *vector,
		int32_t *ctx, unsigned int *count, lwc_string **names)
{
	css_nested_text text = { NULL, 0, 0, false };
	const css_token *token;
	css_error error = CSS_OK;

	*count = 0;
	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	while (token != NULL && tokenIsChar(token, ')') == false) {
		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || token->type != CSS_TOKEN_IDENT ||
				isWideWord(token)) {
			error = CSS_INVALID;
			break;
		}
		css__nested_put(&text, lwc_string_data(token->idata),
				lwc_string_length(token->idata));
		token = parserutils_vector_peek(vector, *ctx);
		if (tokenIsChar(token, '.')) {
			parserutils_vector_iterate(vector, ctx);
			css__nested_put(&text, ".", 1);
			continue;
		}
		(*count)++;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_peek(vector, *ctx);
		if (token == NULL || tokenIsChar(token, ')'))
			break;
		if (tokenIsChar(token, ',') == false) {
			error = CSS_INVALID;
			break;
		}
		parserutils_vector_iterate(vector, ctx);
		css__nested_put(&text, ",", 1);
		consumeWhitespace(vector, ctx);
	}
	if (error == CSS_OK && (text.failed || lwc_intern_string(
			text.data != NULL ? text.data : "", text.used,
			names) != lwc_error_ok))
		error = CSS_NOMEM;
	free(text.data);

	return error;
}

/**
 * Handle an \@layer rule.
 *
 * \param c       Parsing context
 * \param vector  Tokens of the rule
 * \param ctx     Place after the name of the rule
 * \param parent  Group around the rule, or NULL
 * \param result  Updated to the rule, if it has a block
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error handleLayer(css_language *c, const parserutils_vector *vector,
		int32_t ctx, css_rule *parent, css_rule **result)
{
	bool block = css__parser_before_block(c->sheet->parser);
	css_rule_media *layer;
	lwc_string *names;
	unsigned int count;
	css_rule *rule;
	css_error error;

	error = parseLayerNames(vector, &ctx, &count, &names);
	if (error != CSS_OK)
		return error;
	if (parserutils_vector_peek(vector, ctx) != NULL ||
			(block ? count > 1 : count == 0)) {
		lwc_string_unref(names);
		return CSS_INVALID;
	}
	error = css__stylesheet_rule_create(c->sheet, CSS_RULE_MEDIA, &rule);
	if (error != CSS_OK) {
		lwc_string_unref(names);
		return error;
	}
	layer = (css_rule_media *) rule;
	layer->layers = names;
	layer->statement = !block;
	error = css__stylesheet_add_rule(c->sheet, rule, parent);
	if (error != CSS_OK) {
		css__stylesheet_rule_destroy(c->sheet, rule);
		return error;
	}
	c->sheet->uses_layers = true;
	if (block)
		c->state = HAD_RULE;
	*result = rule;

	return CSS_OK;
}

/** Test if a word is the name of the \@scope rule */
static bool isScope(lwc_string *word)
{
	return lwc_string_length(word) == 5 &&
			strncasecmp(lwc_string_data(word), "scope", 5) == 0;
}

/** Parse the selectors in brackets of an \@scope rule, if there are any. */
static css_error parseScopePart(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector_list **result)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	css_error error;

	if (token == NULL || tokenIsChar(token, '(') == false)
		return CSS_OK;
	parserutils_vector_iterate(vector, ctx);
	error = parseArgument(c, vector, ctx, inside, false, result);
	consumeWhitespace(vector, ctx);

	return error;
}

/**
 * Handle an \@scope rule.
 *
 * \param c       Parsing context
 * \param vector  Tokens of the rule
 * \param ctx     Place after the name of the rule
 * \param parent  Group around the rule, or NULL
 * \param result  Updated to the rule
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error handleScope(css_language *c, const parserutils_vector *vector,
		int32_t ctx, css_rule *parent, css_rule **result)
{
	css_rule_media *group;
	const css_token *token;
	css_rule *rule;
	css_error error;

	if (css__parser_before_block(c->sheet->parser) == false)
		return CSS_INVALID;
	error = css__stylesheet_rule_create(c->sheet, CSS_RULE_MEDIA, &rule);
	if (error != CSS_OK)
		return error;
	group = (css_rule_media *) rule;
	group->scope = calloc(1, sizeof(*group->scope));
	if (group->scope == NULL) {
		css__stylesheet_rule_destroy(c->sheet, rule);
		return CSS_NOMEM;
	}
	error = parseScopePart(c, vector, &ctx, parent != NULL &&
			((css_rule_media *) parent)->scoped != NULL ?
			INSIDE_SCOPE : 0, &group->scope->start);
	token = parserutils_vector_peek(vector, ctx);
	if (error == CSS_OK && token != NULL && isWord(token, CSS_TOKEN_IDENT,
			"to")) {
		parserutils_vector_iterate(vector, &ctx);
		consumeWhitespace(vector, &ctx);
		error = parseScopePart(c, vector, &ctx, INSIDE_SCOPE,
				&group->scope->end);
		if (group->scope->end == NULL && error == CSS_OK)
			error = CSS_INVALID;
	}
	if (error == CSS_OK && parserutils_vector_peek(vector, ctx) != NULL)
		error = CSS_INVALID;
	if (error == CSS_OK)
		error = css__stylesheet_add_rule(c->sheet, rule, parent);
	if (error != CSS_OK) {
		css__stylesheet_rule_destroy(c->sheet, rule);
		return error;
	}
	c->sheet->uses_scopes = true;
	c->state = HAD_RULE;
	*result = rule;

	return CSS_OK;
}

/** Handle an \@property rule. */
static css_error handleProperty(css_language *c,
		const parserutils_vector *vector, int32_t ctx,
		css_rule *parent, css_rule **result)
{
	const css_token *name = parserutils_vector_iterate(vector, &ctx);
	css_rule *rule;
	css_error error;

	if (name == NULL || name->type != CSS_TOKEN_IDENT ||
			lwc_string_length(name->idata) < 3 ||
			strncmp(lwc_string_data(name->idata), "--", 2) != 0)
		return CSS_INVALID;
	consumeWhitespace(vector, &ctx);
	if (parserutils_vector_peek(vector, ctx) != NULL ||
			css__parser_before_block(c->sheet->parser) == false)
		return CSS_INVALID;
	error = css__stylesheet_rule_create(c->sheet, CSS_RULE_PROPERTY,
			&rule);
	if (error != CSS_OK)
		return error;
	((css_rule_property *) rule)->name = lwc_string_ref(name->idata);
	((css_rule_property *) rule)->inherits = true;
	error = css__stylesheet_add_rule(c->sheet, rule, parent);
	if (error != CSS_OK) {
		css__stylesheet_rule_destroy(c->sheet, rule);
		return error;
	}
	c->sheet->uses_properties = true;
	c->state = HAD_RULE;
	*result = rule;

	return CSS_OK;
}

/** Handle a declaration in an \@property rule. */
static css_error handleDescriptor(css_language *c, const css_token *ident,
		const parserutils_vector *vector, int32_t ctx,
		css_rule_property *rule)
{
	const css_token *token = parserutils_vector_iterate(vector, &ctx);
	const char *source, *value;
	size_t source_len, len;
	lwc_string *text;
	bool important;

	if (isWord(ident, CSS_TOKEN_IDENT, "initial-value")) {
		source = css__parser_get_source(c->sheet->parser, &source_len);
		if (css__value_from_declaration(source, source_len, &value,
				&len, &important) == false || important ||
				css__value_check(value, len) !=
				CSS_VALUE_PLAIN)
			return CSS_INVALID;
		if (lwc_intern_string(value, len, &text) != lwc_error_ok)
			return CSS_NOMEM;
		if (rule->initial != NULL)
			lwc_string_unref(rule->initial);
		rule->initial = text;
		return CSS_OK;
	}
	consumeWhitespace(vector, &ctx);
	if (token == NULL || parserutils_vector_peek(vector, ctx) != NULL)
		return CSS_INVALID;
	if (isWord(ident, CSS_TOKEN_IDENT, "inherits")) {
		if (isWord(token, CSS_TOKEN_IDENT, "false"))
			rule->inherits = false;
		else if (isWord(token, CSS_TOKEN_IDENT, "true"))
			rule->inherits = true;
		else
			return CSS_INVALID;
		return CSS_OK;
	}
	if (isWord(ident, CSS_TOKEN_IDENT, "syntax") == false ||
			token->type != CSS_TOKEN_STRING ||
			css__typed_check(NULL, lwc_string_data(token->idata),
			lwc_string_length(token->idata), NULL, 0) != CSS_OK)
		return CSS_INVALID;
	if (rule->syntax != NULL)
		lwc_string_unref(rule->syntax);
	rule->syntax = lwc_string_ref(token->idata);

	return CSS_OK;
}

/** Tell if a rule holds the declarations that are directly in a scope. */
static bool isScopeRule(const css_rule *rule)
{
	const css_rule_selector *style = (const css_rule_selector *) rule;
	const css_selector *selector;

	if (rule == NULL || rule->type != CSS_RULE_SELECTOR ||
			rule->items != 1)
		return false;
	selector = style->selectors[0];
	return selector->combinator == NULL && selector->data.next &&
			(&selector->data)[1].type ==
			CSS_SELECTOR_SCOPE_ANCHOR &&
			(&selector->data)[1].next == 0;
}

/** Handle a declaration that is directly in a scope. */
static css_error handleScopeDeclaration(css_language *c,
		const parserutils_vector *vector, css_rule_media *group)
{
	context_entry entry = { CSS_PARSER_START_RULESET, NULL };
	css_selector_detail_value value = { .string = NULL };
	css_selector_detail detail;
	css_rule *rule = group->last_child;
	css_selector *selector;
	css_qname qname;
	css_error error;

	if (isScopeRule(rule) == false) {
		error = css__stylesheet_rule_create(c->sheet,
				CSS_RULE_SELECTOR, &rule);
		if (error != CSS_OK)
			return error;
		qname.ns = qname.name = c->strings[UNIVERSAL];
		error = css__stylesheet_selector_create(c->sheet, &qname,
				&selector);
		if (error == CSS_OK) {
			css__stylesheet_selector_detail_init(c->sheet,
					CSS_SELECTOR_SCOPE_ANCHOR, &qname,
					value,
					CSS_SELECTOR_DETAIL_VALUE_STRING,
					false, &detail);
			error = css__stylesheet_selector_append_specific(
					c->sheet, &selector, &detail);
			if (error == CSS_OK)
				error = css__stylesheet_rule_add_selector(
						c->sheet, rule, selector);
			if (error != CSS_OK)
				css__stylesheet_selector_destroy(c->sheet,
						selector);
		}
		if (error == CSS_OK)
			error = css__stylesheet_add_rule(c->sheet, rule,
					(css_rule *) group);
		if (error != CSS_OK) {
			css__stylesheet_rule_destroy(c->sheet, rule);
			return error;
		}
	}
	c->after_nested = false;
	entry.data = rule;
	error = css_error_from_parserutils_error(parserutils_stack_push(
			c->context, &entry));
	if (error != CSS_OK)
		return error;
	error = handleDeclaration(c, vector);
	parserutils_stack_pop(c->context, NULL);

	return error;
}

/**
 * Handle an \@container rule.
 *
 * \param c       Parsing context
 * \param vector  Tokens of the rule
 * \param ctx     Place after the name of the rule
 * \param parent  Group around the rule, or NULL
 * \param result  Updated to the rule
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error handleContainer(css_language *c,
		const parserutils_vector *vector, int32_t ctx,
		css_rule *parent, css_rule **result)
{
	css_container_query *queries;
	css_rule *rule;
	css_error error;

	error = css__mq_parse_container_list(c->strings, vector, &ctx,
			&queries);
	if (error != CSS_OK)
		return error;
	error = css__stylesheet_rule_create(c->sheet, CSS_RULE_MEDIA, &rule);
	if (error != CSS_OK) {
		css__container_query_destroy(queries);
		return error;
	}
	((css_rule_media *) rule)->container = queries;
	error = css__stylesheet_add_rule(c->sheet, rule, parent);
	if (error != CSS_OK) {
		css__stylesheet_rule_destroy(c->sheet, rule);
		return error;
	}
	c->state = HAD_RULE;
	*result = rule;

	return CSS_OK;
}

/** Get the condition in supports() of an \@import rule, with its brackets. */
static bool findImportSupports(const char *source, size_t len,
		const char **condition, size_t *condition_len)
{
	const char *e = source + len, *s, *open;
	int depth = 0;

	for (s = e - 9; s > source; s--)
		if (strncasecmp(s, "supports(", 9) == 0)
			break;
	if (s <= source)
		return false;
	open = s + 8;
	for (s = open; s < e; s++) {
		if (*s == '(')
			depth++;
		else if (*s == ')' && --depth == 0)
			break;
	}
	if (s == e)
		return false;
	*condition = open;
	*condition_len = s + 1 - open;
	return true;
}

/**
 * Read layer and supports() of an \@import rule.
 *
 * \param c       Parsing context
 * \param vector  Tokens of the rule
 * \param ctx     Place after the address, updated
 * \param layer   Updated to the name of the layer, or left as it is
 * \return CSS_OK on success, CSS_INVALID if the sheet is not wanted,
 *         appropriate error otherwise
 */
static css_error parseImportConditions(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		lwc_string **layer)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	const char *source;
	unsigned int count = 0;
	css_error error;
	size_t len;
	int depth = 1;

	if (token != NULL && token->type == CSS_TOKEN_IDENT &&
			isLayer(token->idata)) {
		parserutils_vector_iterate(vector, ctx);
		if (lwc_intern_string("", 0, layer) != lwc_error_ok)
			return CSS_NOMEM;
	} else if (token != NULL && token->type == CSS_TOKEN_FUNCTION &&
			isLayer(token->idata)) {
		parserutils_vector_iterate(vector, ctx);
		error = parseLayerNames(vector, ctx, &count, layer);
		if (error != CSS_OK)
			return error;
		if (count != 1 || tokenIsChar(parserutils_vector_iterate(
				vector, ctx), ')') == false)
			return CSS_INVALID;
	}
	consumeWhitespace(vector, ctx);

	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL || token->type != CSS_TOKEN_FUNCTION ||
			isSupports(token->idata) == false)
		return CSS_OK;
	source = css__parser_get_source(c->sheet->parser, &len);
	if (findImportSupports(source, len, &source, &len) == false ||
			css__supports_condition(c->sheet, source,
			len) == false)
		return CSS_INVALID;
	parserutils_vector_iterate(vector, ctx);
	while (depth > 0 && (token = parserutils_vector_iterate(vector,
			ctx)) != NULL) {
		if (token->type == CSS_TOKEN_FUNCTION ||
				tokenIsChar(token, '('))
			depth++;
		else if (tokenIsChar(token, ')'))
			depth--;
	}
	consumeWhitespace(vector, ctx);

	return CSS_OK;
}

/** Test if a word is the name of the \@keyframes rule */
static bool isKeyframes(lwc_string *word)
{
	const char *s = lwc_string_data(word);
	size_t len = lwc_string_length(word);

	return (len == 9 && strncasecmp(s, "keyframes", 9) == 0) ||
			(len == 17 && strncasecmp(s, "-webkit-keyframes",
			17) == 0);
}

/** Test if a word is the name of the \@font-feature-values rule */
static bool isFeatureValues(lwc_string *word)
{
	return lwc_string_length(word) == 19 && strncasecmp(
			lwc_string_data(word), "font-feature-values", 19) == 0;
}

/**
 * Handle the start of \@font-feature-values.
 *
 * \param c       Parsing context
 * \param vector  Tokens of the rule
 * \param ctx     Place of the families
 * \param parent  Rule around it, or NULL
 * \param result  Updated to the new rule
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error handleFeatureValues(css_language *c,
		const parserutils_vector *vector, int32_t ctx,
		css_rule *parent, css_rule **result)
{
	const css_token *token;
	lwc_string *family;
	char names[512];
	size_t used = 0, len;
	css_error error;
	css_rule *rule;

	do {
		consumeWhitespace(vector, &ctx);
		error = css__ident_list_or_string_to_string(c, vector, &ctx,
				NULL, &family);
		if (error != CSS_OK)
			return error;
		len = lwc_string_length(family);
		if (used + len + 2 <= sizeof(names)) {
			if (used > 0)
				names[used++] = '\n';
			memcpy(names + used, lwc_string_data(family), len);
			used += len;
		}
		lwc_string_unref(family);
		consumeWhitespace(vector, &ctx);
		token = parserutils_vector_iterate(vector, &ctx);
	} while (token != NULL && tokenIsChar(token, ','));
	if (token != NULL)
		return CSS_INVALID;

	error = css__stylesheet_rule_create(c->sheet, CSS_RULE_FEATURE_VALUES,
			&rule);
	if (error != CSS_OK)
		return error;
	if (lwc_intern_string(names, used, &((css_rule_keyframes *)
			rule)->name) != lwc_error_ok) {
		free(rule);
		return CSS_NOMEM;
	}
	error = css__stylesheet_add_rule(c->sheet, rule, parent);
	if (error != CSS_OK) {
		css__stylesheet_rule_destroy(c->sheet, rule);
		return error;
	}
	c->state = HAD_RULE;
	*result = rule;
	return CSS_OK;
}

/** Handle the start of a block in \@font-feature-values. */
static css_error handleFeatureBlock(const css_token *keyword, css_rule *parent,
		css_rule **result)
{
	static const char *const kinds[] = { "stylistic", "styleset",
		"character-variant", "swash", "ornaments", "annotation",
		"historical-forms" };
	size_t i;

	for (i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
		if (strcasecmp(lwc_string_data(keyword->idata), kinds[i]) != 0)
			continue;
		*result = (css_rule *) css__stylesheet_add_keyframe(parent,
				kinds[i]);
		return *result == NULL ? CSS_NOMEM : CSS_OK;
	}
	return CSS_INVALID;
}

/**
 * Handle the start of a block in \@keyframes.
 *
 * \param c       Parsing context
 * \param vector  Tokens of the places of the block
 * \param rule    The \@keyframes rule
 * \return CSS_OK on success, CSS_INVALID if the places are not valid,
 *         appropriate error otherwise
 */
static css_error handleStartKeyframe(css_language *c,
		const parserutils_vector *vector, css_rule *rule)
{
	context_entry entry = { CSS_PARSER_START_ATRULE, NULL };
	const css_token *token;
	char places[1024];
	size_t used = 0, len;
	int32_t ctx = 0;
	bool wanted = true;

	while ((token = parserutils_vector_iterate(vector, &ctx)) != NULL) {
		if (token->type == CSS_TOKEN_S)
			continue;
		if (wanted == false && tokenIsChar(token, ',')) {
			places[used++] = ',';
			wanted = true;
			continue;
		}
		if (wanted == false || (token->type != CSS_TOKEN_IDENT &&
				token->type != CSS_TOKEN_PERCENTAGE))
			return CSS_INVALID;
		len = lwc_string_length(token->idata);
		if (used + len + 3 > sizeof(places))
			return CSS_INVALID;
		memcpy(places + used, lwc_string_data(token->idata), len);
		used += len;
		wanted = false;
	}
	if (wanted)
		return CSS_INVALID;
	places[used] = '\0';
	entry.data = (css_rule *) css__stylesheet_add_keyframe(rule, places);
	if (entry.data == NULL)
		return CSS_NOMEM;

	return css_error_from_parserutils_error(
			parserutils_stack_push(c->context, (void *) &entry));
}

/**
 * Keep a declaration of a block in \@keyframes as text.
 *
 * \param c      Parsing context
 * \param ident  Name of the property
 * \param rule   The block
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error handleKeyframeText(css_language *c, const css_token *ident,
		css_rule *rule)
{
	const char *source, *value;
	size_t source_len, len;
	css_error error;
	bool important;

	source = css__parser_get_source(c->sheet->parser, &source_len);
	if (css__value_from_declaration(source, source_len, &value, &len,
			&important) == false || important ||
			css__value_check(value, len) == CSS_VALUE_INVALID)
		return CSS_INVALID;
	error = css__stylesheet_keyframe_add(rule,
			lwc_string_data(ident->idata),
			lwc_string_length(ident->idata));
	if (error == CSS_OK)
		error = css__stylesheet_keyframe_add(rule, ":", 1);
	if (error == CSS_OK)
		error = css__stylesheet_keyframe_add(rule, value, len);
	if (error == CSS_OK)
		error = css__stylesheet_keyframe_add(rule, ";", 1);
	return error;
}

css_error handleStartAtRule(css_language *c, const parserutils_vector *vector)
{
	parserutils_error perror;
	context_entry entry = { CSS_PARSER_START_ATRULE, NULL };
	const css_token *token = NULL;
	const css_token *atkeyword = NULL;
	int32_t ctx = 0;
	bool match = false;
	css_rule *rule;
	css_rule *parent = NULL;
	context_entry *cur;
	css_error error;

	/* vector contains: ATKEYWORD ws any0 */

	assert(c != NULL);

	cur = parserutils_stack_get_current(c->context);
	if (cur != NULL && cur->type == CSS_PARSER_START_BLOCK)
		parent = cur->data;
	if (parent != NULL)
		consumeWhitespace(vector, &ctx);

	atkeyword = parserutils_vector_iterate(vector, &ctx);

	consumeWhitespace(vector, &ctx);

	/* We now have an ATKEYWORD and the context for the start of any0, if
	 * there is one */
	assert(atkeyword != NULL && atkeyword->type == CSS_TOKEN_ATKEYWORD);

	if (parent != NULL && parent->type == CSS_RULE_FEATURE_VALUES) {
		error = handleFeatureBlock(atkeyword, parent, &rule);
		if (error != CSS_OK)
			return error;
	} else if (parent == NULL && lwc_string_caseless_isequal(
			atkeyword->idata, c->strings[CHARSET], &match) == lwc_error_ok &&
			match) {
		if (c->state == CHARSET_PERMITTED) {
			const css_token *charset;

			/* any0 = STRING */
			if (ctx == 0)
				return CSS_INVALID;

			charset = parserutils_vector_iterate(vector, &ctx);
			if (charset == NULL ||
					charset->type != CSS_TOKEN_STRING)
				return CSS_INVALID;

			token = parserutils_vector_iterate(vector, &ctx);
			if (token != NULL)
				return CSS_INVALID;

			error = css__stylesheet_rule_create(c->sheet,
					CSS_RULE_CHARSET, &rule);
			if (error != CSS_OK)
				return error;

			error = css__stylesheet_rule_set_charset(c->sheet, rule,
					charset->idata);
			if (error != CSS_OK) {
				css__stylesheet_rule_destroy(c->sheet, rule);
				return error;
			}

			error = css__stylesheet_add_rule(c->sheet, rule, NULL);
			if (error != CSS_OK) {
				css__stylesheet_rule_destroy(c->sheet, rule);
				return error;
			}

			/* Rule is now owned by the sheet,
			 * so no need to destroy it */

			c->state = IMPORT_PERMITTED;
		} else {
			return CSS_INVALID;
		}
	} else if (parent == NULL && lwc_string_caseless_isequal(atkeyword->idata,
			c->strings[LIBCSS_IMPORT], &match) == lwc_error_ok &&
			match) {
		if (c->state <= IMPORT_PERMITTED) {
			lwc_string *url, *layer = NULL;
			css_mq_query *media = NULL;

			/* any0 = (STRING | URI) ws (media query)? */
			const css_token *uri =
				parserutils_vector_iterate(vector, &ctx);
			if (uri == NULL || (uri->type != CSS_TOKEN_STRING &&
					uri->type != CSS_TOKEN_URI))
				return CSS_INVALID;

			consumeWhitespace(vector, &ctx);

			error = parseImportConditions(c, vector, &ctx, &layer);
			if (error != CSS_OK) {
				lwc_string_unref(layer);
				return error;
			}

			/* Parse media list */
			error = css__mq_parse_media_list(
					c->strings, vector, &ctx, &media);
			if (error == CSS_NOMEM) {
				lwc_string_unref(layer);
				return error;
			} else if (media == NULL) {
				/* Fall back to default media: "all". */
				media = calloc(1, sizeof(*media));
				if (media == NULL) {
					lwc_string_unref(layer);
					return CSS_NOMEM;
				}
				media->type = CSS_MEDIA_ALL;
			}

			/* Create rule */
			error = css__stylesheet_rule_create(c->sheet,
					CSS_RULE_IMPORT, &rule);
			if (error != CSS_OK) {
				lwc_string_unref(layer);
				css__mq_query_destroy(media);
				return error;
			}
			((css_rule_import *) rule)->layer = layer;
			if (layer != NULL)
				c->sheet->uses_layers = true;

			/* Resolve import URI */
			error = c->sheet->resolve(c->sheet->resolve_pw,
					c->sheet->url,
					uri->idata, &url);
			if (error != CSS_OK) {
				css__stylesheet_rule_destroy(c->sheet, rule);
				css__mq_query_destroy(media);
				return error;
			}

			/* Inform rule of it */
			error = css__stylesheet_rule_set_nascent_import(c->sheet,
					rule, url, media);
			if (error != CSS_OK) {
				lwc_string_unref(url);
				css__stylesheet_rule_destroy(c->sheet, rule);
				css__mq_query_destroy(media);
				return error;
			}

			/* Inform client of need for import */
			if (c->sheet->import != NULL) {
				error = c->sheet->import(c->sheet->import_pw,
						c->sheet, url);
				if (error != CSS_OK) {
					lwc_string_unref(url);
					css__stylesheet_rule_destroy(c->sheet,
							rule);
					return error;
				}
			}

			/* No longer care about url */
			lwc_string_unref(url);

			/* Add rule to sheet */
			error = css__stylesheet_add_rule(c->sheet, rule, NULL);
			if (error != CSS_OK) {
				css__stylesheet_rule_destroy(c->sheet, rule);
				return error;
			}

			/* Rule is now owned by the sheet,
			 * so no need to destroy it */

			c->state = IMPORT_PERMITTED;
		} else {
			return CSS_INVALID;
		}
	} else if (parent == NULL && lwc_string_caseless_isequal(atkeyword->idata,
			c->strings[NAMESPACE], &match) == lwc_error_ok &&
			match) {
		if (c->state <= NAMESPACE_PERMITTED) {
			lwc_string *prefix = NULL;

			/* any0 = (IDENT ws)? (STRING | URI) ws */

			token = parserutils_vector_iterate(vector, &ctx);
			if (token == NULL)
				return CSS_INVALID;

			if (token->type == CSS_TOKEN_IDENT) {
				prefix = token->idata;

				consumeWhitespace(vector, &ctx);

				token = parserutils_vector_iterate(vector,
						&ctx);
			}

			if (token == NULL || (token->type != CSS_TOKEN_STRING &&
					token->type != CSS_TOKEN_URI)) {
				return CSS_INVALID;
			}

			consumeWhitespace(vector, &ctx);

			error = addNamespace(c, prefix, token->idata);
			if (error != CSS_OK)
				return error;

			c->state = NAMESPACE_PERMITTED;

			/* Namespaces are special, and do not generate rules */
			return CSS_OK;
		} else {
			return CSS_INVALID;
		}
	} else if ((lwc_string_caseless_isequal(atkeyword->idata,
			c->strings[MEDIA], &match) == lwc_error_ok && match) ||
			isSupports(atkeyword->idata)) {
		css_mq_query *media = NULL;

		if (match) {
			/* any0 = media query */
			error = css__mq_parse_media_list(
					c->strings, vector, &ctx, &media);
			if (error != CSS_OK)
				return error;
		} else {
			const char *source;
			size_t len;

			source = css__parser_get_source(c->sheet->parser, &len);
			if (css__supports_condition(c->sheet, source,
					len) == false) {
				media = calloc(1, sizeof(*media));
				if (media == NULL)
					return CSS_NOMEM;
				media->type = CSS_MEDIA_ALL;
				media->negate_type = true;
			}
		}

		error = css__stylesheet_rule_create(c->sheet,
				CSS_RULE_MEDIA, &rule);
		if (error != CSS_OK) {
			css__mq_query_destroy(media);
			return error;
		}

		error = css__stylesheet_rule_set_media(c->sheet, rule, media);
		if (error != CSS_OK) {
			css__stylesheet_rule_destroy(c->sheet, rule);
			css__mq_query_destroy(media);
			return error;
		}

		error = css__stylesheet_add_rule(c->sheet, rule, parent);
		if (error != CSS_OK) {
			css__stylesheet_rule_destroy(c->sheet, rule);
			return error;
		}

		/* Rule is now owned by the sheet,
		 * so no need to destroy it */

		c->state = HAD_RULE;
	} else if (lwc_string_caseless_isequal(atkeyword->idata,
			c->strings[FONT_FACE], &match) == lwc_error_ok &&
			match) {
		error = css__stylesheet_rule_create(c->sheet,
				CSS_RULE_FONT_FACE, &rule);
		if (error != CSS_OK)
			return error;

		consumeWhitespace(vector, &ctx);

		error = css__stylesheet_add_rule(c->sheet, rule, parent);
		if (error != CSS_OK) {
			css__stylesheet_rule_destroy(c->sheet, rule);
			return error;
		}

		/* Rule is now owned by the sheet,
		 * so no need to destroy it */

		c->state = HAD_RULE;
	} else if (parent == NULL && lwc_string_caseless_isequal(
			atkeyword->idata, c->strings[PAGE],
			&match) == lwc_error_ok && match) {
		const css_token *token;

		/* any0 = (':' IDENT)? ws */

		error = css__stylesheet_rule_create(c->sheet,
				CSS_RULE_PAGE, &rule);
		if (error != CSS_OK)
			return error;

		consumeWhitespace(vector, &ctx);

		token = parserutils_vector_peek(vector, ctx);
		if (token != NULL) {
			css_selector *sel = NULL;

			error = parseSelector(c, vector, &ctx, 0, &sel);
			if (error != CSS_OK) {
				css__stylesheet_rule_destroy(c->sheet, rule);
				return error;
			}

			error = css__stylesheet_rule_set_page_selector(c->sheet,
					rule, sel);
			if (error != CSS_OK) {
				css__stylesheet_selector_destroy(c->sheet, sel);
				css__stylesheet_rule_destroy(c->sheet, rule);
				return error;
			}
		}

		error = css__stylesheet_add_rule(c->sheet, rule, parent);
		if (error != CSS_OK) {
			css__stylesheet_rule_destroy(c->sheet, rule);
			return error;
		}

		/* Rule is now owned by the sheet,
		 * so no need to destroy it */

		c->state = HAD_RULE;
	} else if (isContainer(atkeyword->idata)) {
		error = handleContainer(c, vector, ctx, parent, &rule);
		if (error != CSS_OK)
			return error;
	} else if (isScope(atkeyword->idata)) {
		error = handleScope(c, vector, ctx, parent, &rule);
		if (error != CSS_OK)
			return error;
	} else if (isLayer(atkeyword->idata)) {
		error = handleLayer(c, vector, ctx, parent, &rule);
		if (error != CSS_OK)
			return error;
		if (css__parser_before_block(c->sheet->parser) == false)
			return CSS_INVALID;
	} else if (isWord(atkeyword, CSS_TOKEN_ATKEYWORD, "property")) {
		error = handleProperty(c, vector, ctx, parent, &rule);
	} else if (isFeatureValues(atkeyword->idata)) {
		error = handleFeatureValues(c, vector, ctx, parent, &rule);
		if (error != CSS_OK)
			return error;
	} else if (isKeyframes(atkeyword->idata)) {
		token = parserutils_vector_iterate(vector, &ctx);
		if (token == NULL || (token->type != CSS_TOKEN_IDENT &&
				token->type != CSS_TOKEN_STRING))
			return CSS_INVALID;
		consumeWhitespace(vector, &ctx);
		if (parserutils_vector_peek(vector, ctx) != NULL)
			return CSS_INVALID;

		error = css__stylesheet_rule_create(c->sheet,
				CSS_RULE_KEYFRAMES, &rule);
		if (error != CSS_OK)
			return error;
		((css_rule_keyframes *) rule)->name =
				lwc_string_ref(token->idata);
		((css_rule_keyframes *) rule)->prefixed =
				lwc_string_length(atkeyword->idata) > 9;

		error = css__stylesheet_add_rule(c->sheet, rule, parent);
		if (error != CSS_OK) {
			css__stylesheet_rule_destroy(c->sheet, rule);
			return error;
		}

		c->state = HAD_RULE;
	} else {
		return CSS_INVALID;
	}

	entry.data = rule;

	perror = parserutils_stack_push(c->context, (void *) &entry);
	if (perror != PARSERUTILS_OK) {
		return css_error_from_parserutils_error(perror);
	}

	return CSS_OK;
}

css_error handleEndAtRule(css_language *c, const parserutils_vector *vector)
{
	parserutils_error perror;
	context_entry *entry;

	UNUSED(vector);

	assert(c != NULL);

	entry = parserutils_stack_get_current(c->context);
	if (entry == NULL || entry->type != CSS_PARSER_START_ATRULE)
		return CSS_INVALID;

	perror = parserutils_stack_pop(c->context, NULL);
	if (perror != PARSERUTILS_OK) {
		return css_error_from_parserutils_error(perror);
	}

	return CSS_OK;
}

css_error handleStartBlock(css_language *c, const parserutils_vector *vector)
{
	parserutils_error perror;
	context_entry entry = { CSS_PARSER_START_BLOCK, NULL };
	context_entry *cur;

	UNUSED(vector);

	/* If the current item on the stack isn't a block,
	 * then clone its data field. This ensures that the relevant rule
	 * is available when parsing the block contents. */
	cur = parserutils_stack_get_current(c->context);
	if (cur != NULL && cur->type != CSS_PARSER_START_BLOCK)
		entry.data = cur->data;

	perror = parserutils_stack_push(c->context, (void *) &entry);
	if (perror != PARSERUTILS_OK) {
		return css_error_from_parserutils_error(perror);
	}

	return CSS_OK;
}

css_error handleEndBlock(css_language *c, const parserutils_vector *vector)
{
	parserutils_error perror;
	context_entry *entry;
	css_rule *rule;

	entry = parserutils_stack_get_current(c->context);
	if (entry == NULL || entry->type != CSS_PARSER_START_BLOCK)
		return CSS_INVALID;

	rule = entry->data;

	perror = parserutils_stack_pop(c->context, NULL);
	if (perror != PARSERUTILS_OK) {
		return css_error_from_parserutils_error(perror);
	}

	/* If the block we just popped off the stack was associated with a
	 * non-block stack entry, and that entry is not a top-level statement,
	 * then report the end of that entry, too. */
	if (rule != NULL && rule->ptype != CSS_RULE_PARENT_STYLESHEET) {
		if (rule->type == CSS_RULE_SELECTOR)
			return handleEndRuleset(c, vector);
		else
			return handleEndAtRule(c, vector);
	}

	return CSS_OK;
}

css_error handleBlockContent(css_language *c, const parserutils_vector *vector)
{
	context_entry *entry;
	css_rule *rule;

	/* Block content comprises either declarations (if the current block is
	 * associated with @page, @font-face or a selector), or rulesets (if the
	 * current block is associated with @media). */

	entry = parserutils_stack_get_current(c->context);
	if (entry == NULL || entry->data == NULL)
		return CSS_INVALID;

	rule = entry->data;
	if (rule == NULL || (rule->type != CSS_RULE_SELECTOR &&
			rule->type != CSS_RULE_PAGE &&
			rule->type != CSS_RULE_MEDIA &&
			rule->type != CSS_RULE_KEYFRAMES &&
			rule->type != CSS_RULE_FEATURE_VALUES &&
			rule->type != CSS_RULE_KEYFRAME &&
			rule->type != CSS_RULE_PROPERTY &&
			rule->type != CSS_RULE_FONT_FACE))
		return CSS_INVALID;

	if (rule->type == CSS_RULE_FEATURE_VALUES) {
		int32_t at = 0;
		const css_token *first;

		consumeWhitespace(vector, &at);
		first = parserutils_vector_peek(vector, at);
		if (first == NULL || first->type != CSS_TOKEN_ATKEYWORD)
			return CSS_INVALID;
		return handleStartAtRule(c, vector);
	} else if (rule->type == CSS_RULE_MEDIA) {
		int32_t ctx = 0;
		const css_token *token;

		consumeWhitespace(vector, &ctx);
		token = parserutils_vector_peek(vector, ctx);
		if (token != NULL && token->type == CSS_TOKEN_ATKEYWORD)
			return handleStartAtRule(c, vector);

		if (((css_rule_media *) rule)->scoped != NULL &&
				css__parser_before_block(c->sheet->parser) ==
				false)
			return handleScopeDeclaration(c, vector,
					(css_rule_media *) rule);

		/* Expect rulesets */
		return handleStartRuleset(c, vector);
	} else if (rule->type == CSS_RULE_KEYFRAMES) {
		return handleStartKeyframe(c, vector, rule);
	} else {
		/* Expect declarations */
		return handleDeclaration(c, vector);
	}

	return CSS_OK;
}

css_error handleEndBlockContent(css_language *c, const parserutils_vector *vector)
{
	context_entry *entry;
	parserutils_error perror;
	css_error ret;

	/* First we call handleBlockContent() to deal with any intermediate
	 * tokens we have left
	 */
	ret = handleBlockContent(c, vector);

	/* Our goal here is to ensure that the language parse stack is in the
	 * right state.  We've encountered the end of a BlockContent such as
	 * @media ... { ... }
	 * and we need to ensure that the language stack reflects the end of
	 * that block, not any unfinished business within it such as
	 * @media ... { d }
	 */

	entry = parserutils_stack_get_current(c->context);
	while (entry != NULL && entry->type != CSS_PARSER_START_BLOCK) {
		perror = parserutils_stack_pop(c->context, NULL);
		if (perror != PARSERUTILS_OK) {
			return css_error_from_parserutils_error(perror);
		}
		entry = parserutils_stack_get_current(c->context);
	}

	return ret;
}

/** Get the style rule whose declarations are being read, or NULL. */
static css_rule *currentStyle(css_language *c)
{
	context_entry *entry = parserutils_stack_get_current(c->context);
	css_rule *rule = entry == NULL ? NULL : entry->data;

	return rule != NULL && rule->type == CSS_RULE_SELECTOR &&
			c->sheet->inline_style == false ? rule : NULL;
}

/** Tell the core parser if a block would be a nested rule. */
css_error handleInStyle(css_language *c)
{
	return currentStyle(c) != NULL ? CSS_OK : CSS_INVALID;
}

/** Handler for the events of nested rules. */
static css_error handleNestedEvent(css_parser_event type,
		const parserutils_vector *tokens, void *pw)
{
	if (type == CSS_PARSER_START_STYLESHEET ||
			type == CSS_PARSER_END_STYLESHEET)
		return CSS_OK;
	return language_handle_event(type, tokens, pw);
}

/**
 * Parse the text of a rule that comes from inside of a rule.
 *
 * \param c       Parsing context
 * \param parent  Group around the outer rule, or NULL
 * \param text    The text
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error parseText(css_language *c, css_rule *parent,
		const css_nested_text *text)
{
	context_entry entry = { CSS_PARSER_START_STYLESHEET, NULL };
	css_parser *parser, *outer_parser = c->sheet->parser;
	parserutils_stack *context, *outer_context = c->context;
	char *selectors = c->selectors;
	size_t selectors_len = c->selectors_len;
	css_parser_optparams params;
	css_error error;

	if (text->failed || c->depth >= 32)
		return CSS_INVALID;
	error = css_error_from_parserutils_error(parserutils_stack_create(
			sizeof(context_entry), STACK_CHUNK, &context));
	if (error != CSS_OK)
		return error;
	error = css__parser_create("UTF-8", CSS_CHARSET_DICTATED, &parser);
	if (error != CSS_OK) {
		parserutils_stack_destroy(context);
		return error;
	}
	params.event_handler.handler = handleNestedEvent;
	params.event_handler.pw = c;
	css__parser_setopt(parser, CSS_PARSER_EVENT_HANDLER, &params);
	params.quirks = css__parser_quirks_permitted(outer_parser);
	css__parser_setopt(parser, CSS_PARSER_QUIRKS, &params);
	parserutils_stack_push(context, &entry);
	if (parent != NULL) {
		entry.type = CSS_PARSER_START_BLOCK;
		entry.data = parent;
		parserutils_stack_push(context, &entry);
	}

	c->sheet->parser = parser;
	c->context = context;
	c->selectors = NULL;
	c->selectors_len = 0;
	c->depth++;
	error = css__parser_parse_chunk(parser, (const uint8_t *) text->data,
			text->used);
	if (error == CSS_OK || error == CSS_NEEDDATA)
		error = css__parser_completed(parser);
	c->depth--;
	free(c->selectors);
	c->selectors = selectors;
	c->selectors_len = selectors_len;
	c->context = outer_context;
	c->sheet->parser = outer_parser;
	css__parser_destroy(parser);
	parserutils_stack_destroy(context);

	return error == CSS_NOMEM ? error : CSS_OK;
}

/** Handle a rule inside of a style rule. */
css_error handleNested(css_language *c)
{
	css_rule *rule = currentStyle(c);
	css_nested_text text = { NULL, 0, 0, false };
	const char *source;
	size_t len;
	css_error error = CSS_INVALID;

	if (rule == NULL || c->selectors == NULL)
		return CSS_INVALID;
	source = css__parser_get_source(c->sheet->parser, &len);
	if (css__nested_rule(source, len, c->selectors, c->selectors_len,
			&text))
		error = parseText(c, rule->ptype == CSS_RULE_PARENT_RULE ?
				rule->parent : NULL, &text);
	c->after_nested = true;
	free(text.data);

	return error;
}

/** Handle a declaration that comes after a nested rule. */
static css_error handleLateDeclaration(css_language *c, css_rule *rule)
{
	css_nested_text text = { NULL, 0, 0, false };
	const char *source;
	size_t len;
	css_error error;

	source = css__parser_get_source(c->sheet->parser, &len);
	css__nested_put(&text, c->selectors, c->selectors_len);
	css__nested_put(&text, "{", 1);
	css__nested_put(&text, source, len);
	css__nested_put(&text, "}", 1);
	error = parseText(c, rule->ptype == CSS_RULE_PARENT_RULE ?
			rule->parent : NULL, &text);
	c->after_nested = true;
	free(text.data);

	return error;
}

css_error handleDeclaration(css_language *c, const parserutils_vector *vector)
{
	css_error error;
	const css_token *token, *ident;
	int32_t ctx = 0;
	context_entry *entry;
	css_rule *rule;

	/* Locations where declarations are permitted:
	 *
	 * + In @page
	 * + In @font-face
	 * + In ruleset
	 */
	entry = parserutils_stack_get_current(c->context);
	if (entry == NULL || entry->data == NULL)
		return CSS_INVALID;

	rule = entry->data;
	if (rule == NULL || (rule->type != CSS_RULE_SELECTOR &&
				rule->type != CSS_RULE_PAGE &&
				rule->type != CSS_RULE_KEYFRAME &&
				rule->type != CSS_RULE_PROPERTY &&
				rule->type != CSS_RULE_FONT_FACE))
		return CSS_INVALID;
	if (rule->type == CSS_RULE_SELECTOR && c->after_nested &&
			c->selectors != NULL)
		return handleLateDeclaration(c, rule);

	/* Strip any leading whitespace (can happen if in nested block) */
	consumeWhitespace(vector, &ctx);

	/* IDENT ws ':' ws value
	 *
	 * In CSS 2.1, value is any1, so '{' or ATKEYWORD => parse error
	 */
	ident = parserutils_vector_iterate(vector, &ctx);
	if (ident == NULL || ident->type != CSS_TOKEN_IDENT)
		return CSS_INVALID;

	consumeWhitespace(vector, &ctx);

	token = parserutils_vector_iterate(vector, &ctx);
	if (token == NULL || tokenIsChar(token, ':') == false)
		return CSS_INVALID;

	consumeWhitespace(vector, &ctx);

	if (rule->type == CSS_RULE_FONT_FACE) {
		css_rule_font_face * ff_rule = (css_rule_font_face *) rule;
		error = css__parse_font_descriptor(
				c, ident, vector, &ctx, ff_rule);
	} else if (rule->type == CSS_RULE_KEYFRAME) {
		error = handleKeyframeText(c, ident, rule);
	} else if (rule->type == CSS_RULE_PROPERTY) {
		error = handleDescriptor(c, ident, vector, ctx,
				(css_rule_property *) rule);
	} else {
		error = parseProperty(c, ident, vector, &ctx, rule);
	}
	if (error != CSS_OK)
		return error;

	return CSS_OK;
}

/******************************************************************************
 * At-rule parsing functions						      *
 ******************************************************************************/

/**
 * Add a namespace mapping
 *
 * \param c       Parsing context to add to
 * \param prefix  Namespace prefix, or NULL for default namespace
 * \param uri     Namespace URI
 * \return CSS_OK on success, CSS_NOMEM on memory exhaustion.
 */
css_error addNamespace(css_language *c, lwc_string *prefix, lwc_string *uri)
{
	if (prefix == NULL) {
		/* Replace default namespace */
		lwc_string_unref(c->default_namespace);

		/* Special case: if new namespace uri is "", use NULL */
		if (lwc_string_length(uri) == 0)
			c->default_namespace = NULL;
		else
			c->default_namespace = lwc_string_ref(uri);
	} else {
		/* Replace, or add mapping */
		bool match;
		uint32_t idx;

		for (idx = 0; idx < c->num_namespaces; idx++) {
			if (lwc_string_isequal(c->namespaces[idx].prefix,
					prefix, &match) == lwc_error_ok &&
					match)
				break;
		}

		if (idx == c->num_namespaces) {
			/* Not found, create a new mapping */
			css_namespace *ns = realloc(c->namespaces,
					sizeof(css_namespace) *
						(c->num_namespaces + 1));

			if (ns == NULL)
				return CSS_NOMEM;

			ns[idx].prefix = lwc_string_ref(prefix);
			ns[idx].uri = NULL;

			c->namespaces = ns;
			c->num_namespaces++;
		}

		/* Replace namespace URI */
		lwc_string_unref(c->namespaces[idx].uri);

		/* Special case: if new namespace uri is "", use NULL */
		if (lwc_string_length(uri) == 0)
			c->namespaces[idx].uri = NULL;
		else
			c->namespaces[idx].uri = lwc_string_ref(uri);
	}

	return CSS_OK;
}

/**
 * Look up a namespace prefix
 *
 * \param c       Language parser context
 * \param prefix  Namespace prefix to find, or NULL for none
 * \param uri     Pointer to location to receive namespace URI
 * \return CSS_OK on success, CSS_INVALID if prefix is not found
 */
css_error lookupNamespace(css_language *c, lwc_string *prefix, lwc_string **uri)
{
	uint32_t idx;
	bool match;

	if (prefix == NULL || (lwc_string_length(prefix) == 1 &&
			lwc_string_data(prefix)[0] == '*')) {
		*uri = NULL;
	} else {
		for (idx = 0; idx < c->num_namespaces; idx++) {
			if (lwc_string_isequal(c->namespaces[idx].prefix,
					prefix, &match) == lwc_error_ok &&
					match)
				break;
		}

		if (idx == c->num_namespaces)
			return CSS_INVALID;

		*uri = c->namespaces[idx].uri;
	}

	return CSS_OK;
}

/******************************************************************************
 * Selector list parsing functions					      *
 ******************************************************************************/

css_error parseClass(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_selector_detail *specific)
{
	css_qname qname;
	css_selector_detail_value detail_value;
	const css_token *token;

	/* class     -> '.' IDENT */
	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || tokenIsChar(token, '.') == false)
		return CSS_INVALID;

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || token->type != CSS_TOKEN_IDENT)
		return CSS_INVALID;

	detail_value.string = NULL;

	qname.ns = NULL;
	qname.name = token->idata;

	/* Ensure lwc insensitive string is available for class names */
	if (qname.name->insensitive == NULL &&
			lwc__intern_caseless_string(qname.name) != lwc_error_ok)
		return CSS_NOMEM;

	return css__stylesheet_selector_detail_init(c->sheet,
			CSS_SELECTOR_CLASS, &qname, detail_value,
			CSS_SELECTOR_DETAIL_VALUE_STRING, false, specific);
}

/** Tell if a token is a given word */
static bool isWord(const css_token *token, css_token_type type,
		const char *word)
{
	size_t len = strlen(word);

	return token != NULL && token->type == type &&
			lwc_string_length(token->idata) == len &&
			strncasecmp(lwc_string_data(token->idata), word,
			len) == 0;
}

css_error parseAttrib(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_selector_detail *specific)
{
	css_qname qname;
	css_selector_detail_value detail_value;
	const css_token *token, *value = NULL;
	css_selector_type type = CSS_SELECTOR_ATTRIBUTE;
	css_error error;
	lwc_string *prefix = NULL;
	css_attribute_letters letters = CSS_ATTRIBUTE_LETTERS_NORMAL;

	/* attrib    -> '[' ws namespace_prefix? IDENT ws [
	 *		       [ '=' |
	 *		         INCLUDES |
	 *		         DASHMATCH |
	 *		         PREFIXMATCH |
	 *		         SUFFIXMATCH |
	 *		         SUBSTRINGMATCH
	 *		       ] ws
	 *		       [ IDENT | STRING ] ws [ 'i' | 's' ]? ws ]? ']'
	 * namespace_prefix -> [ IDENT | '*' ]? '|'
	 */
	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || tokenIsChar(token, '[') == false)
		return CSS_INVALID;

	consumeWhitespace(vector, ctx);

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || (token->type != CSS_TOKEN_IDENT &&
			tokenIsChar(token, '*') == false &&
			tokenIsChar(token, '|') == false))
		return CSS_INVALID;

	if (tokenIsChar(token, '|')) {
		token = parserutils_vector_iterate(vector, ctx);
	} else {
		const css_token *temp;

		temp = parserutils_vector_peek(vector, *ctx);
		if (temp != NULL && tokenIsChar(temp, '|')) {
			prefix = token->idata;

			parserutils_vector_iterate(vector, ctx);

			token = parserutils_vector_iterate(vector, ctx);
		}
	}

	if (token == NULL || token->type != CSS_TOKEN_IDENT)
		return CSS_INVALID;

	error = lookupNamespace(c, prefix, &qname.ns);
	if (error != CSS_OK)
		return error;

	qname.name = token->idata;

	consumeWhitespace(vector, ctx);

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL)
		return CSS_INVALID;

	if (tokenIsChar(token, ']') == false) {
		if (tokenIsChar(token, '='))
			type = CSS_SELECTOR_ATTRIBUTE_EQUAL;
		else if (token->type == CSS_TOKEN_INCLUDES)
			type = CSS_SELECTOR_ATTRIBUTE_INCLUDES;
		else if (token->type == CSS_TOKEN_DASHMATCH)
			type = CSS_SELECTOR_ATTRIBUTE_DASHMATCH;
		else if (token->type == CSS_TOKEN_PREFIXMATCH)
			type = CSS_SELECTOR_ATTRIBUTE_PREFIX;
		else if (token->type == CSS_TOKEN_SUFFIXMATCH)
			type = CSS_SELECTOR_ATTRIBUTE_SUFFIX;
		else if (token->type == CSS_TOKEN_SUBSTRINGMATCH)
			type = CSS_SELECTOR_ATTRIBUTE_SUBSTRING;
		else
			return CSS_INVALID;

		consumeWhitespace(vector, ctx);

		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || (token->type != CSS_TOKEN_IDENT &&
				token->type != CSS_TOKEN_STRING))
			return CSS_INVALID;

		value = token;

		consumeWhitespace(vector, ctx);

		token = parserutils_vector_iterate(vector, ctx);
		if (isWord(token, CSS_TOKEN_IDENT, "i") ||
				isWord(token, CSS_TOKEN_IDENT, "s")) {
			letters = isWord(token, CSS_TOKEN_IDENT, "i") ?
					CSS_ATTRIBUTE_LETTERS_ANY_CASE :
					CSS_ATTRIBUTE_LETTERS_EXACT;
			consumeWhitespace(vector, ctx);
			token = parserutils_vector_iterate(vector, ctx);
		}
		if (token == NULL || tokenIsChar(token, ']') == false)
			return CSS_INVALID;
	}

	detail_value.string = value != NULL ? value->idata : NULL;

	error = css__stylesheet_selector_detail_init(c->sheet, type,
			&qname, detail_value,
			CSS_SELECTOR_DETAIL_VALUE_STRING, false, specific);
	specific->letters = letters;

	return error;
}

/** Read the digits of an integer with a given sign, limited to 32 bits */
static bool readInteger(const char **s, const char *end, int sign,
		int32_t *value)
{
	const char *p = *s;
	int64_t n = 0;

	for (; p < end && *p >= '0' && *p <= '9'; p++)
		n = n > INT32_MAX ? n : n * 10 + *p - '0';
	if (p == *s)
		return false;
	*s = p;
	n *= sign;
	*value = n > INT32_MAX ? INT32_MAX : n < INT32_MIN ? INT32_MIN :
			(int32_t) n;

	return true;
}

/**
 * Read the text of x = an + b
 *
 * \param s    Start of the text, without space around it
 * \param end  End of the text
 * \param a    Pointer to location to receive a
 * \param b    Pointer to location to receive b
 * \return true if the text is valid
 */
static bool readNth(const char *s, const char *end, int32_t *a, int32_t *b)
{
	int32_t sign = 1, n;
	bool number;

	*a = 2;
	*b = 0;
	if (end - s == 4 && strncasecmp(s, "even", 4) == 0)
		return true;
	*b = 1;
	if (end - s == 3 && strncasecmp(s, "odd", 3) == 0)
		return true;

	if (s < end && (*s == '+' || *s == '-'))
		sign = *s++ == '-' ? -1 : 1;
	number = readInteger(&s, end, sign, &n);
	if (number == false)
		n = sign;
	if (s == end || (*s != 'n' && *s != 'N')) {
		*a = 0;
		*b = n;
		return number && s == end;
	}
	*a = n;
	*b = 0;
	s++;
	while (s < end && *s == ' ')
		s++;
	if (s == end)
		return true;
	if (*s != '+' && *s != '-')
		return false;
	sign = *s++ == '-' ? -1 : 1;
	while (s < end && *s == ' ')
		s++;
	if (readInteger(&s, end, sign, b) == false)
		return false;

	return s == end;
}

/** Parse the a and b of :nth-child() and similar */
css_error parseNth(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_selector_detail_value *value)
{
	const css_token *token;
	char text[64];
	size_t used = 0, len;

	UNUSED(c);

	while ((token = parserutils_vector_peek(vector, *ctx)) != NULL &&
			tokenIsChar(token, ')') == false &&
			isWord(token, CSS_TOKEN_IDENT, "of") == false) {
		if (token->type == CSS_TOKEN_S) {
			text[used++] = ' ';
		} else if (token->type == CSS_TOKEN_IDENT ||
				token->type == CSS_TOKEN_NUMBER ||
				token->type == CSS_TOKEN_DIMENSION ||
				token->type == CSS_TOKEN_CHAR) {
			len = lwc_string_length(token->idata);
			if (len >= sizeof(text) - used - 1)
				return CSS_INVALID;
			memcpy(text + used, lwc_string_data(token->idata), len);
			used += len;
		} else {
			return CSS_INVALID;
		}
		if (used >= sizeof(text) - 1)
			return CSS_INVALID;
		parserutils_vector_iterate(vector, ctx);
	}
	while (used > 0 && text[used - 1] == ' ')
		used--;

	return readNth(text, text + used, &value->nth.a, &value->nth.b) ?
			CSS_OK : CSS_INVALID;
}

/**
 * Move to the end of an item of an argument
 *
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context, moved to the next comma
 *                or closing bracket outside of other brackets
 */
static void skipItem(const parserutils_vector *vector, int32_t *ctx)
{
	const css_token *token;
	unsigned int depth = 0;

	while ((token = parserutils_vector_peek(vector, *ctx)) != NULL) {
		if (depth == 0 && (tokenIsChar(token, ',') ||
				tokenIsChar(token, ')')))
			return;
		if (token->type == CSS_TOKEN_FUNCTION ||
				tokenIsChar(token, '(') ||
				tokenIsChar(token, '[') ||
				tokenIsChar(token, '{'))
			depth++;
		else if (depth > 0 && (tokenIsChar(token, ')') ||
				tokenIsChar(token, ']') ||
				tokenIsChar(token, '}')))
			depth--;
		parserutils_vector_iterate(vector, ctx);
	}
}

/**
 * Make the first part of a relative selector refer to the element of :has()
 * or to the root of a scope.
 *
 * \param c         Parsing context
 * \param type      CSS_SELECTOR_ANCHOR or CSS_SELECTOR_SCOPE_ANCHOR
 * \param comb      How the selector relates to the element
 * \param selector  The selector
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error addAnchor(css_language *c, css_selector_type type,
		css_combinator comb, css_selector *selector)
{
	css_selector_detail_value value = { .string = NULL };
	css_selector_detail detail;
	css_selector *anchor;
	css_qname qname;
	css_error error;

	qname.ns = c->strings[UNIVERSAL];
	qname.name = c->strings[UNIVERSAL];
	error = css__stylesheet_selector_create(c->sheet, &qname, &anchor);
	if (error != CSS_OK)
		return error;
	css__stylesheet_selector_detail_init(c->sheet, type, &qname,
			value, CSS_SELECTOR_DETAIL_VALUE_STRING,
			false, &detail);
	error = css__stylesheet_selector_append_specific(c->sheet, &anchor,
			&detail);
	if (error != CSS_OK) {
		css__stylesheet_selector_destroy(c->sheet, anchor);
		return error;
	}
	while (selector->combinator != NULL)
		selector = selector->combinator;
	selector->combinator = anchor;
	selector->data.comb = comb;

	return CSS_OK;
}

/** Tell if a selector refers to the root of its scope. */
static bool hasScope(const css_selector *selector)
{
	const css_selector_detail *d;
	uint32_t i;

	for (; selector != NULL; selector = selector->combinator)
		for (d = &selector->data; d != NULL; d = d->next ? d + 1 :
				NULL) {
			if (d->type == CSS_SELECTOR_SCOPE ||
					d->type == CSS_SELECTOR_SCOPE_ANCHOR)
				return true;
			if (d->value_type != CSS_SELECTOR_DETAIL_VALUE_LIST ||
					d->value.list == NULL)
				continue;
			for (i = 0; i < d->value.list->count; i++)
				if (hasScope(d->value.list->items[i]))
					return true;
		}
	return false;
}

/** Tell if a selector that starts with a token is a relative one. */
static bool isRelative(const css_token *token)
{
	return token != NULL && (tokenIsChar(token, '>') ||
			tokenIsChar(token, '+') || tokenIsChar(token, '~'));
}

/** Parse one item of an argument and add it to a list */
static css_error parseItem(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, unsigned int inside, bool relative,
		css_selector_list *list)
{
	css_combinator comb = CSS_COMBINATOR_NONE;
	bool scope = (inside & INSIDE_SCOPE) != 0;
	css_selector *selector = NULL;
	const css_token *token;
	css_error error;

	consumeWhitespace(vector, ctx);
	token = parserutils_vector_peek(vector, *ctx);
	if ((relative || scope) && isRelative(token)) {
		error = parseCombinator(c, vector, ctx, &comb);
		if (error != CSS_OK)
			return error;
	}
	error = parseSelector(c, vector, ctx, inside & ~INSIDE_SCOPE,
			&selector);
	if (error != CSS_OK)
		return error;
	token = parserutils_vector_peek(vector, *ctx);
	error = token == NULL ? CSS_INVALID : CSS_OK;
	if (error == CSS_OK && relative)
		error = addAnchor(c, CSS_SELECTOR_ANCHOR, comb ==
				CSS_COMBINATOR_NONE ? CSS_COMBINATOR_ANCESTOR :
				comb, selector);
	else if (error == CSS_OK && scope && (comb != CSS_COMBINATOR_NONE ||
			hasScope(selector) == false))
		error = addAnchor(c, CSS_SELECTOR_SCOPE_ANCHOR, comb ==
				CSS_COMBINATOR_NONE ? CSS_COMBINATOR_ANCESTOR :
				comb, selector);
	if (error == CSS_OK)
		error = css__selector_list_append(list, selector);
	if (error != CSS_OK)
		css__stylesheet_selector_destroy(c->sheet, selector);

	return error;
}

/**
 * Parse the selectors in the argument of a pseudo class
 *
 * \param c          Parsing context
 * \param vector     Vector of tokens to process
 * \param ctx        Pointer to vector iteration context, moved after the
 *                   closing bracket
 * \param inside     What the pseudo class is in and is, a set of INSIDE_ flags
 * \param forgiving  Leave out what is not valid
 * \param result     Pointer to location to receive the list
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error parseArgument(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, unsigned int inside, bool forgiving,
		css_selector_list **result)
{
	bool relative = (inside & INSIDE_RELATIVE) != 0;
	css_selector_list *list = calloc(1, sizeof(*list));
	const css_token *token;
	css_error error;

	if (list == NULL)
		return CSS_NOMEM;
	inside = (inside & ~INSIDE_RELATIVE) | INSIDE_ARGUMENT;
	do {
		int32_t start = *ctx;

		error = parseItem(c, vector, ctx, inside, relative, list);
		if (error == CSS_INVALID && forgiving) {
			*ctx = start;
			skipItem(vector, ctx);
			c->sheet->forgave = true;
			error = CSS_OK;
		}
		token = parserutils_vector_iterate(vector, ctx);
		if (error == CSS_OK && token == NULL)
			error = CSS_INVALID;
	} while (error == CSS_OK && tokenIsChar(token, ','));
	if (error != CSS_OK) {
		css__selector_list_destroy(c->sheet, list);
		return error;
	}
	*result = list;

	return CSS_OK;
}

/**
 * Parse an argument that is a list of words, strings or numbers
 *
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context, moved after the closing
 *                bracket
 * \param numbers The words are numbers, and not names or strings
 * \param result  Pointer to location to receive the words with commas between
 *                them. The caller owns a reference.
 * \return CSS_OK on success, appropriate error otherwise
 */
css_error parseWords(const parserutils_vector *vector, int32_t *ctx,
		bool numbers, lwc_string **result)
{
	const css_token *token;
	char text[256];
	size_t used = 0, len;

	do {
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || (numbers ?
				token->type != CSS_TOKEN_NUMBER :
				token->type != CSS_TOKEN_IDENT &&
				token->type != CSS_TOKEN_STRING))
			return CSS_INVALID;
		len = lwc_string_length(token->idata);
		if (used + len + 1 >= sizeof(text))
			return CSS_INVALID;
		if (used > 0)
			text[used++] = ',';
		memcpy(text + used, lwc_string_data(token->idata), len);
		used += len;
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
	} while (token != NULL && tokenIsChar(token, ','));
	if (token == NULL || tokenIsChar(token, ')') == false)
		return CSS_INVALID;

	return lwc_intern_string(text, used, result) == lwc_error_ok ?
			CSS_OK : CSS_NOMEM;
}

/** Parse an argument that is one selector without combinators */
static css_error parseCompound(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector_list **result)
{
	css_error error = parseArgument(c, vector, ctx, inside, false, result);

	if (error == CSS_OK && ((*result)->count != 1 ||
			(*result)->items[0]->combinator != NULL)) {
		css__selector_list_destroy(c->sheet, *result);
		*result = NULL;
		return CSS_INVALID;
	}
	return error;
}

/** Tell if ::slotted() or ::part() comes next */
static css_combinator nextTree(const parserutils_vector *vector, int32_t ctx)
{
	const css_token *token = parserutils_vector_peek(vector, ctx);

	if (token == NULL || tokenIsChar(token, ':') == false)
		return CSS_COMBINATOR_NONE;
	token = parserutils_vector_peek(vector, ctx + 1);
	if (token == NULL || tokenIsChar(token, ':') == false)
		return CSS_COMBINATOR_NONE;
	token = parserutils_vector_peek(vector, ctx + 2);
	if (token == NULL)
		return CSS_COMBINATOR_NONE;
	if (isWord(token, CSS_TOKEN_FUNCTION, "slotted"))
		return CSS_COMBINATOR_SLOTTED;
	if (isWord(token, CSS_TOKEN_FUNCTION, "part"))
		return CSS_COMBINATOR_PART;
	return CSS_COMBINATOR_NONE;
}

/** Parse the names in ::part() */
static css_error parseParts(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_selector_detail_value *value)
{
	const css_token *token;
	char text[256];
	size_t used = 0, len;
	uint32_t number;

	while (true) {
		consumeWhitespace(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL)
			return CSS_INVALID;
		if (tokenIsChar(token, ')') && used > 0)
			break;
		if (token->type != CSS_TOKEN_IDENT)
			return CSS_INVALID;
		len = lwc_string_length(token->idata);
		if (used + len + 1 >= sizeof(text))
			return CSS_INVALID;
		if (used > 0)
			text[used++] = ',';
		memcpy(text + used, lwc_string_data(token->idata), len);
		used += len;
	}
	if (lwc_intern_string(text, used, &value->string) != lwc_error_ok)
		return CSS_NOMEM;

	return css__stylesheet_string_append(c->sheet, value->string, &number);
}

/**
 * Parse ::slotted() or ::part() and what follows it
 *
 * \param c       Parsing context
 * \param vector  Vector of tokens to process
 * \param ctx     Pointer to vector iteration context
 * \param comb    Which one it is
 * \param inside  What the selector is in, a set of INSIDE_ flags
 * \param result  Pointer to location to receive the selector of the element
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error parseTree(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_combinator comb, unsigned int inside,
		css_selector **result)
{
	css_qname any = { .ns = c->strings[UNIVERSAL],
			.name = c->strings[UNIVERSAL] };
	css_selector_detail_value value = { .string = NULL };
	css_selector_detail detail;
	const css_token *token;
	css_selector *selector;
	css_qname qname;
	css_error error;

	if (inside != 0)
		return CSS_INVALID;
	parserutils_vector_iterate(vector, ctx);
	parserutils_vector_iterate(vector, ctx);
	token = parserutils_vector_iterate(vector, ctx);
	qname.ns = NULL;
	qname.name = token->idata;
	if (comb == CSS_COMBINATOR_SLOTTED)
		error = parseCompound(c, vector, ctx, inside, &value.list);
	else
		error = parseParts(c, vector, ctx, &value);
	if (error != CSS_OK)
		return error;
	error = css__stylesheet_selector_detail_init(c->sheet, comb ==
			CSS_COMBINATOR_SLOTTED ? CSS_SELECTOR_MATCHES :
			CSS_SELECTOR_PART, &qname, value, comb ==
			CSS_COMBINATOR_SLOTTED ?
			CSS_SELECTOR_DETAIL_VALUE_LIST :
			CSS_SELECTOR_DETAIL_VALUE_STRING, false, &detail);
	if (error == CSS_OK)
		error = css__stylesheet_selector_create(c->sheet, &any,
				&selector);
	if (error != CSS_OK)
		return error;
	error = css__stylesheet_selector_append_specific(c->sheet, &selector,
			&detail);
	if (error == CSS_OK)
		error = parseSelectorSpecifics(c, vector, ctx, inside,
				&selector);
	if (error != CSS_OK) {
		css__stylesheet_selector_destroy(c->sheet, selector);
		return error;
	}
	selector->specificity += CSS_SPECIFICITY_D;
	*result = selector;

	return CSS_OK;
}

/** Parse a pseudo element that never gets a style */
css_error parsePseudoElement(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		const css_token *token, unsigned int inside,
		css_selector_detail *specific)
{
	static const char * const names[] = {
		"backdrop", "cue", "file-selector-button", "grammar-error",
		"marker", "placeholder", "selection", "spelling-error",
		"target-text"
	};
	css_selector_detail_value value = { .string = NULL };
	const char *name = lwc_string_data(token->idata);
	css_qname qname = { .ns = NULL, .name = token->idata };
	size_t i;

	if (inside != 0)
		return CSS_INVALID;
	if (token->type == CSS_TOKEN_FUNCTION) {
		if (isWord(token, CSS_TOKEN_FUNCTION, "highlight") == false)
			return CSS_INVALID;
		skipItem(vector, ctx);
		token = parserutils_vector_iterate(vector, ctx);
		if (token == NULL || tokenIsChar(token, ')') == false)
			return CSS_INVALID;
	} else {
		for (i = 0; i < N_ELEMENTS(names); i++)
			if (isWord(token, CSS_TOKEN_IDENT, names[i]))
				break;
		if (i == N_ELEMENTS(names) &&
				(lwc_string_length(token->idata) <= 8 ||
				strncasecmp(name, "-webkit-", 8) != 0))
			return CSS_INVALID;
	}

	return css__stylesheet_selector_detail_init(c->sheet,
			CSS_SELECTOR_PSEUDO_ELEMENT, &qname, value,
			CSS_SELECTOR_DETAIL_VALUE_STRING, false, specific);
}

/** Parse a pseudo class that takes selectors or that the client knows */
css_error parseOtherPseudo(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		const css_token *token, unsigned int inside,
		css_selector_detail *specific)
{
	static const char * const states[] = {
		"active-view-transition", "any-link", "autofill", "buffering",
		"default", "defined", "focus-visible", "focus-within",
		"fullscreen", "heading", "in-range", "indeterminate",
		"invalid", "modal", "muted", "open", "optional",
		"out-of-range", "paused", "picture-in-picture",
		"placeholder-shown", "playing", "popover-open", "read-only",
		"read-write", "required", "seeking", "stalled",
		"target-within", "user-invalid", "user-valid", "valid",
		"volume-locked", "-webkit-any-link", "-webkit-autofill",
		"-webkit-full-screen"
	};
	css_selector_detail_value value = { .string = NULL };
	css_qname qname = { .ns = NULL, .name = token->idata };
	css_selector_type type = CSS_SELECTOR_MATCHES;
	bool is_not = isWord(token, CSS_TOKEN_FUNCTION, "not");
	bool is_where = isWord(token, CSS_TOKEN_FUNCTION, "where");
	css_error error;
	uint32_t number;
	size_t i;

	if (isWord(token, CSS_TOKEN_IDENT, "host"))
		return css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_HOST, &qname, value,
				CSS_SELECTOR_DETAIL_VALUE_STRING, false,
				specific);
	if (isWord(token, CSS_TOKEN_FUNCTION, "host")) {
		error = parseCompound(c, vector, ctx, inside, &value.list);
		if (error != CSS_OK)
			return error;
		return css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_HOST, &qname, value,
				CSS_SELECTOR_DETAIL_VALUE_LIST, false,
				specific);
	}
	if (isWord(token, CSS_TOKEN_IDENT, "has-slotted"))
		return css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_STATE, &qname, value,
				CSS_SELECTOR_DETAIL_VALUE_STRING, false,
				specific);
	if (isWord(token, CSS_TOKEN_FUNCTION, "host-context") ||
			isWord(token, CSS_TOKEN_FUNCTION, "has-slotted")) {
		error = parseArgument(c, vector, ctx, inside, false,
				&value.list);
		if (error != CSS_OK)
			return error;
		css__selector_list_destroy(c->sheet, value.list);
		value.string = NULL;
		return css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_STATE, &qname, value,
				CSS_SELECTOR_DETAIL_VALUE_STRING, false,
				specific);
	}
	if (isWord(token, CSS_TOKEN_IDENT, "scope"))
		return css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_SCOPE, &qname, value,
				CSS_SELECTOR_DETAIL_VALUE_STRING, false,
				specific);
	if (token->type == CSS_TOKEN_IDENT) {
		for (i = 0; i < N_ELEMENTS(states); i++)
			if (isWord(token, CSS_TOKEN_IDENT, states[i]))
				break;
		if (i == N_ELEMENTS(states))
			return CSS_INVALID;
		return css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_STATE, &qname, value,
				CSS_SELECTOR_DETAIL_VALUE_STRING, false,
				specific);
	}
	if (isWord(token, CSS_TOKEN_FUNCTION, "dir") ||
			isWord(token, CSS_TOKEN_FUNCTION, "heading") ||
			isWord(token, CSS_TOKEN_FUNCTION, "state")) {
		error = parseWords(vector, ctx, isWord(token,
				CSS_TOKEN_FUNCTION, "heading"), &value.string);
		if (error != CSS_OK)
			return error;
		error = css__stylesheet_string_append(c->sheet,
				value.string, &number);
		if (error != CSS_OK)
			return error;
		return css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_STATE, &qname, value,
				CSS_SELECTOR_DETAIL_VALUE_STRING, false,
				specific);
	}
	if (isWord(token, CSS_TOKEN_FUNCTION, "has")) {
		if (inside & INSIDE_HAS)
			return CSS_INVALID;
		type = CSS_SELECTOR_HAS;
		inside |= INSIDE_HAS | INSIDE_RELATIVE;
	} else if (is_not == false && is_where == false &&
			isWord(token, CSS_TOKEN_FUNCTION, "is") == false &&
			isWord(token, CSS_TOKEN_FUNCTION,
			"-webkit-any") == false) {
		return CSS_INVALID;
	}
	error = parseArgument(c, vector, ctx, inside, is_not == false &&
			type == CSS_SELECTOR_MATCHES, &value.list);
	if (error != CSS_OK)
		return error;
	if (is_where)
		value.list->specificity = 0;

	return css__stylesheet_selector_detail_init(c->sheet, type, &qname,
			value, CSS_SELECTOR_DETAIL_VALUE_LIST, is_not,
			specific);
}

css_error parsePseudo(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, unsigned int inside, css_selector_detail *specific)
{
	static const struct
	{
		int index;
		css_selector_type type;
	} pseudo_lut[] = {
		{ FIRST_CHILD, CSS_SELECTOR_PSEUDO_CLASS },
		{ LINK, CSS_SELECTOR_PSEUDO_CLASS },
		{ VISITED, CSS_SELECTOR_PSEUDO_CLASS },
		{ HOVER, CSS_SELECTOR_PSEUDO_CLASS },
		{ ACTIVE, CSS_SELECTOR_PSEUDO_CLASS },
		{ FOCUS, CSS_SELECTOR_PSEUDO_CLASS },
		{ LANG, CSS_SELECTOR_PSEUDO_CLASS },
		{ LEFT, CSS_SELECTOR_PSEUDO_CLASS },
		{ RIGHT, CSS_SELECTOR_PSEUDO_CLASS },
		{ FIRST, CSS_SELECTOR_PSEUDO_CLASS },
		{ ROOT, CSS_SELECTOR_PSEUDO_CLASS },
		{ NTH_CHILD, CSS_SELECTOR_PSEUDO_CLASS },
		{ NTH_LAST_CHILD, CSS_SELECTOR_PSEUDO_CLASS },
		{ NTH_OF_TYPE, CSS_SELECTOR_PSEUDO_CLASS },
		{ NTH_LAST_OF_TYPE, CSS_SELECTOR_PSEUDO_CLASS },
		{ LAST_CHILD, CSS_SELECTOR_PSEUDO_CLASS },
		{ FIRST_OF_TYPE, CSS_SELECTOR_PSEUDO_CLASS },
		{ LAST_OF_TYPE, CSS_SELECTOR_PSEUDO_CLASS },
		{ ONLY_CHILD, CSS_SELECTOR_PSEUDO_CLASS },
		{ ONLY_OF_TYPE, CSS_SELECTOR_PSEUDO_CLASS },
		{ EMPTY, CSS_SELECTOR_PSEUDO_CLASS },
		{ TARGET, CSS_SELECTOR_PSEUDO_CLASS },
		{ ENABLED, CSS_SELECTOR_PSEUDO_CLASS },
		{ DISABLED, CSS_SELECTOR_PSEUDO_CLASS },
		{ CHECKED, CSS_SELECTOR_PSEUDO_CLASS },

		{ FIRST_LINE, CSS_SELECTOR_PSEUDO_ELEMENT },
		{ FIRST_LETTER, CSS_SELECTOR_PSEUDO_ELEMENT },
		{ BEFORE, CSS_SELECTOR_PSEUDO_ELEMENT },
		{ AFTER, CSS_SELECTOR_PSEUDO_ELEMENT }
	};
	css_selector_detail_value detail_value;
	css_selector_detail_value_type value_type =
			CSS_SELECTOR_DETAIL_VALUE_STRING;
	css_qname qname;
	const css_token *token;
	bool match = false, require_element = false;
	uint32_t lut_idx;
	css_selector_type type = CSS_SELECTOR_PSEUDO_CLASS;/* GCC's braindead */
	css_error error;
	int index;
	uint32_t number;

	/* pseudo    -> ':' ':'? [ IDENT | FUNCTION ws any1 ws ')' ] */

	detail_value.string = NULL;

	token = parserutils_vector_iterate(vector, ctx);
	if (token == NULL || tokenIsChar(token, ':') == false)
		return CSS_INVALID;

	/* Optional second colon before pseudo element names */
	token = parserutils_vector_iterate(vector, ctx);
	if (token != NULL && tokenIsChar(token, ':')) {
		/* If present, we require a pseudo element */
		require_element = true;

		/* Consume subsequent token */
		token = parserutils_vector_iterate(vector, ctx);
	}

	/* Expect IDENT or FUNCTION */
	if (token == NULL || (token->type != CSS_TOKEN_IDENT &&
			token->type != CSS_TOKEN_FUNCTION))
		return CSS_INVALID;

	qname.ns = NULL;
	qname.name = token->idata;

	/* Search lut for selector type */
	for (lut_idx = 0; lut_idx < N_ELEMENTS(pseudo_lut); lut_idx++) {
		if ((lwc_string_caseless_isequal(qname.name,
				c->strings[pseudo_lut[lut_idx].index],
				&match) == lwc_error_ok) && match) {
			type = pseudo_lut[lut_idx].type;
			break;
		}
	}

	if (lut_idx == N_ELEMENTS(pseudo_lut))
		return require_element ?
				parsePseudoElement(c, vector, ctx, token,
						inside, specific) :
				parseOtherPseudo(c, vector, ctx, token,
						inside, specific);

	/* Required a pseudo element, but didn't find one: invalid */
	if (require_element && type != CSS_SELECTOR_PSEUDO_ELEMENT)
		return CSS_INVALID;

	if (inside != 0 && type == CSS_SELECTOR_PSEUDO_ELEMENT)
		return CSS_INVALID;

	index = pseudo_lut[lut_idx].index;
	if ((token->type == CSS_TOKEN_FUNCTION) != (index == LANG ||
			index == NTH_CHILD || index == NTH_LAST_CHILD ||
			index == NTH_OF_TYPE || index == NTH_LAST_OF_TYPE))
		return CSS_INVALID;

	if (index == LANG) {
		error = parseWords(vector, ctx, false, &detail_value.string);
		if (error != CSS_OK)
			return error;
		error = css__stylesheet_string_append(c->sheet,
				detail_value.string, &number);
		if (error != CSS_OK)
			return error;
	} else if (token->type == CSS_TOKEN_FUNCTION) {
		consumeWhitespace(vector, ctx);

		/* an + b */
		error = parseNth(c, vector, ctx, &detail_value);
		if (error != CSS_OK)
			return error;

		value_type = CSS_SELECTOR_DETAIL_VALUE_NTH;

		token = parserutils_vector_iterate(vector, ctx);
		if ((index == NTH_CHILD || index == NTH_LAST_CHILD) &&
				isWord(token, CSS_TOKEN_IDENT, "of")) {
			css_selector_detail_value nth = detail_value;

			error = parseArgument(c, vector, ctx, inside, false,
					&detail_value.list);
			if (error != CSS_OK)
				return error;
			detail_value.list->a = nth.nth.a;
			detail_value.list->b = nth.nth.b;
			value_type = CSS_SELECTOR_DETAIL_VALUE_LIST;
		} else if (token == NULL || tokenIsChar(token, ')') == false) {
			return CSS_INVALID;
		}
	}

	return css__stylesheet_selector_detail_init(c->sheet,
			type, &qname, detail_value, value_type,
			false, specific);
}

css_error parseSpecific(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector_detail *specific)
{
	css_error error;
	const css_token *token;

	/* specific  -> [ HASH | class | attrib | pseudo ] */

	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL)
		return CSS_INVALID;

	if (token->type == CSS_TOKEN_HASH) {
		css_qname qname;
		css_selector_detail_value detail_value;

		detail_value.string = NULL;

		qname.ns = NULL;
		qname.name = token->idata;

		/* Ensure lwc insensitive string is available for id names */
		if (qname.name->insensitive == NULL &&
				lwc__intern_caseless_string(
				qname.name) != lwc_error_ok)
			return CSS_NOMEM;

		error = css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_ID, &qname, detail_value,
				CSS_SELECTOR_DETAIL_VALUE_STRING, false,
				specific);
		if (error != CSS_OK)
			return error;

		parserutils_vector_iterate(vector, ctx);
	} else if (tokenIsChar(token, '.')) {
		error = parseClass(c, vector, ctx, specific);
		if (error != CSS_OK)
			return error;
	} else if (tokenIsChar(token, '[')) {
		error = parseAttrib(c, vector, ctx, specific);
		if (error != CSS_OK)
			return error;
	} else if (tokenIsChar(token, '&')) {
		css_selector_detail_value detail_value = { .string = NULL };
		css_qname qname = { .ns = NULL, .name = c->strings[ROOT] };

		parserutils_vector_iterate(vector, ctx);
		return css__stylesheet_selector_detail_init(c->sheet,
				CSS_SELECTOR_SCOPE_ANCHOR, &qname,
				detail_value, CSS_SELECTOR_DETAIL_VALUE_STRING,
				false, specific);
	} else if (tokenIsChar(token, ':')) {
		error = parsePseudo(c, vector, ctx, inside, specific);
		if (error != CSS_OK)
			return error;
	} else {
		return CSS_INVALID;
	}

	return CSS_OK;
}

css_error parseAppendSpecific(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector **parent)
{
	css_error error;
	css_selector_detail specific;

	error = parseSpecific(c, vector, ctx, inside, &specific);
	if (error != CSS_OK)
		return error;

	error = css__stylesheet_selector_append_specific(c->sheet, parent,
			&specific);
	if (error != CSS_OK && specific.value_type ==
			CSS_SELECTOR_DETAIL_VALUE_LIST)
		css__selector_list_destroy(c->sheet, specific.value.list);

	return error;
}

css_error parseSelectorSpecifics(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector **parent)
{
	css_error error;
	const css_token *token;

	/* specifics -> specific* */
	while ((token = parserutils_vector_peek(vector, *ctx)) != NULL &&
			token->type != CSS_TOKEN_S &&
			tokenIsChar(token, '+') == false &&
			tokenIsChar(token, '>') == false &&
			tokenIsChar(token, '~') == false &&
			tokenIsChar(token, ',') == false &&
			tokenIsChar(token, ')') == false &&
			nextTree(vector, *ctx) == CSS_COMBINATOR_NONE) {
		error = parseAppendSpecific(c, vector, ctx, inside,
				parent);
		if (error != CSS_OK)
			return error;
	}

	return CSS_OK;
}

css_error parseTypeSelector(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_qname *qname)
{
	const css_token *token;
	css_error error;
	lwc_string *prefix = NULL;

	/* type_selector    -> namespace_prefix? element_name
	 * namespace_prefix -> [ IDENT | '*' ]? '|'
	 * element_name	    -> IDENT | '*'
	 */

	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL)
		return CSS_INVALID;

	if (tokenIsChar(token, '|') == false) {
		prefix = token->idata;

		parserutils_vector_iterate(vector, ctx);

		token = parserutils_vector_peek(vector, *ctx);
	}

	if (token != NULL && tokenIsChar(token, '|')) {
		/* Have namespace prefix */
		parserutils_vector_iterate(vector, ctx);

		/* Expect element_name */
		token = parserutils_vector_iterate(vector, ctx);

		if (token == NULL || (token->type != CSS_TOKEN_IDENT &&
				tokenIsChar(token, '*') == false)) {
			return CSS_INVALID;
		}

		error = lookupNamespace(c, prefix, &qname->ns);
		if (error != CSS_OK)
			return error;

		qname->name = token->idata;
	} else {
		/* No namespace prefix */
		if (c->default_namespace == NULL) {
			qname->ns = c->strings[UNIVERSAL];
		} else {
			qname->ns = c->default_namespace;
		}

		qname->name = prefix;
	}

	/* Ensure lwc insensitive string is available for element names */
	if (qname->name->insensitive == NULL &&
			lwc__intern_caseless_string(
			qname->name) != lwc_error_ok)
		return CSS_NOMEM;

	return CSS_OK;
}

css_error parseSimpleSelector(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		unsigned int inside, css_selector **result)
{
	int32_t orig_ctx = *ctx;
	css_error error;
	const css_token *token;
	css_selector *selector;
	css_qname qname;

	/* simple_selector  -> type_selector specifics
	 *		    -> specific specifics
	 */

	token = parserutils_vector_peek(vector, *ctx);
	if (token == NULL)
		return CSS_INVALID;

	if (token->type == CSS_TOKEN_IDENT || tokenIsChar(token, '*') ||
			tokenIsChar(token, '|')) {
		/* Have type selector */
		error = parseTypeSelector(c, vector, ctx, &qname);
		if (error != CSS_OK) {
			*ctx = orig_ctx;
			return error;
		}

		error = css__stylesheet_selector_create(c->sheet,
				&qname, &selector);
		if (error != CSS_OK) {
			*ctx = orig_ctx;
			return error;
		}
	} else {
		/* Universal selector */
		if (c->default_namespace == NULL)
			qname.ns = c->strings[UNIVERSAL];
		else
			qname.ns = c->default_namespace;

		qname.name = c->strings[UNIVERSAL];

		error = css__stylesheet_selector_create(c->sheet,
				&qname, &selector);
		if (error != CSS_OK)
			return error;

		/* Ensure we have at least one specific selector */
		if (nextTree(vector, *ctx) == CSS_COMBINATOR_NONE)
			error = parseAppendSpecific(c, vector, ctx, inside,
					&selector);
		if (error != CSS_OK) {
			css__stylesheet_selector_destroy(c->sheet, selector);
			return error;
		}
	}

	error = parseSelectorSpecifics(c, vector, ctx, inside, &selector);
	if (error != CSS_OK) {
		css__stylesheet_selector_destroy(c->sheet, selector);
		return error;
	}

	*result = selector;

	return CSS_OK;
}

css_error parseCombinator(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, css_combinator *result)
{
	const css_token *token;
	css_combinator comb = CSS_COMBINATOR_NONE;

	/* combinator	   -> ws '+' ws | ws '>' ws | ws '~' ws | ws1 */

	UNUSED(c);

	while ((token = parserutils_vector_peek(vector, *ctx)) != NULL) {
		if (tokenIsChar(token, '+'))
			comb = CSS_COMBINATOR_SIBLING;
		else if (tokenIsChar(token, '>'))
			comb = CSS_COMBINATOR_PARENT;
		else if (tokenIsChar(token, '~'))
			comb = CSS_COMBINATOR_GENERIC_SIBLING;
		else if (token->type == CSS_TOKEN_S)
			comb = CSS_COMBINATOR_ANCESTOR;
		else
			break;

		parserutils_vector_iterate(vector, ctx);

		/* If we've seen a '+', '>', or '~', we're done. */
		if (comb != CSS_COMBINATOR_ANCESTOR)
			break;
	}

	/* No valid combinator found */
	if (comb == CSS_COMBINATOR_NONE)
		return CSS_INVALID;

	/* Consume any trailing whitespace */
	consumeWhitespace(vector, ctx);

	*result = comb;

	return CSS_OK;
}

css_error parseSelector(css_language *c, const parserutils_vector *vector,
		int32_t *ctx, unsigned int inside, css_selector **result)
{
	css_error error;
	const css_token *token = NULL;
	css_selector *selector = NULL;

	/* selector -> simple_selector [ combinator simple_selector ]* ws
	 *
	 * Note, however, that, as combinator can be wholly whitespace,
	 * there's an ambiguity as to whether "ws" has been reached. We
	 * resolve this by attempting to extract a combinator, then
	 * recovering when we detect that we've reached the end of the
	 * selector.
	 */

	error = parseSimpleSelector(c, vector, ctx, inside, &selector);
	if (error != CSS_OK)
		return error;

	while ((token = parserutils_vector_peek(vector, *ctx)) != NULL &&
			tokenIsChar(token, ',') == false &&
			tokenIsChar(token, ')') == false) {
		css_combinator comb = nextTree(vector, *ctx);
		css_selector *other = NULL;

		if (comb == CSS_COMBINATOR_NONE)
			error = parseCombinator(c, vector, ctx, &comb);
		if (error != CSS_OK) {
			css__stylesheet_selector_destroy(c->sheet, selector);
			return error;
		}

		/* In the case of "html , body { ... }", the whitespace after
		 * "html" and "body" will be considered an ancestor combinator.
		 * This clearly is not the case, however. Therefore, as a
		 * special case, if we've got an ancestor combinator and there
		 * are no further tokens, or if the next token is a comma,
		 * we ignore the supposed combinator and continue. */
		if (comb == CSS_COMBINATOR_ANCESTOR &&
				((token = parserutils_vector_peek(vector,
					*ctx)) == NULL ||
				tokenIsChar(token, ',') ||
				tokenIsChar(token, ')')))
			continue;

		if (comb == CSS_COMBINATOR_SLOTTED ||
				comb == CSS_COMBINATOR_PART)
			error = parseTree(c, vector, ctx, comb, inside,
					&other);
		else
			error = parseSimpleSelector(c, vector, ctx, inside,
					&other);
		if (error != CSS_OK) {
			css__stylesheet_selector_destroy(c->sheet, selector);
			return error;
		}

		error = css__stylesheet_selector_combine(c->sheet,
				comb, selector, other);
		if (error != CSS_OK) {
			css__stylesheet_selector_destroy(c->sheet, selector);
			css__stylesheet_selector_destroy(c->sheet, other);
			return error;
		}

		selector = other;
	}

	*result = selector;

	return CSS_OK;
}

/** Tell if a rule in the current block is in an \@scope rule. */
static bool inScope(css_language *c)
{
	context_entry *entry = parserutils_stack_get_current(c->context);
	css_rule *rule = entry == NULL ? NULL : entry->data;

	return rule != NULL && rule->type == CSS_RULE_MEDIA &&
			((css_rule_media *) rule)->scoped != NULL;
}

/** Parse a selector of a rule, a relative one refers to the scope. */
static css_error parseRuleSelector(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_selector **result)
{
	css_combinator comb = CSS_COMBINATOR_ANCESTOR;
	bool relative = false;
	css_error error;

	if (inScope(c) == false)
		return parseSelector(c, vector, ctx, 0, result);
	if (isRelative(parserutils_vector_peek(vector, *ctx))) {
		error = parseCombinator(c, vector, ctx, &comb);
		if (error != CSS_OK)
			return error;
		relative = true;
	}
	error = parseSelector(c, vector, ctx, 0, result);
	if (error == CSS_OK && (relative || hasScope(*result) == false))
		error = addAnchor(c, CSS_SELECTOR_SCOPE_ANCHOR, comb, *result);

	return error;
}

css_error parseSelectorList(css_language *c, const parserutils_vector *vector,
		css_rule *rule)
{
	css_error error;
	const css_token *token = NULL;
	css_selector *selector = NULL;
	int32_t ctx = 0;

	/* Strip any leading whitespace (can happen if in nested block) */
	consumeWhitespace(vector, &ctx);

	/* selector_list   -> selector [ ',' ws selector ]* */

	error = parseRuleSelector(c, vector, &ctx, &selector);
	if (error != CSS_OK) {
		if (selector != NULL)
			css__stylesheet_selector_destroy(c->sheet, selector);
		return error;
	}

	assert(selector != NULL);

	error = css__stylesheet_rule_add_selector(c->sheet, rule, selector);
	if (error != CSS_OK) {
		css__stylesheet_selector_destroy(c->sheet, selector);
		return error;
	}

	while (parserutils_vector_peek(vector, ctx) != NULL) {
		token = parserutils_vector_iterate(vector, &ctx);
		if (tokenIsChar(token, ',') == false)
			return CSS_INVALID;

		consumeWhitespace(vector, &ctx);

		selector = NULL;

		error = parseRuleSelector(c, vector, &ctx, &selector);
		if (error != CSS_OK) {
			if (selector != NULL) {
				css__stylesheet_selector_destroy(c->sheet,
						selector);
			}
			return error;
		}

		assert(selector != NULL);

		error = css__stylesheet_rule_add_selector(c->sheet, rule,
				selector);
		if (error != CSS_OK) {
			css__stylesheet_selector_destroy(c->sheet, selector);
			return error;
		}
	}

	return CSS_OK;
}

/******************************************************************************
 * Property parsing functions						      *
 ******************************************************************************/

/**
 * Add a string to a style.
 *
 * \param c       Parsing context
 * \param style   The style
 * \param string  The string
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error appendString(css_language *c, css_style *style,
		lwc_string *string)
{
	uint32_t number;
	css_error error;

	error = css__stylesheet_string_append(c->sheet,
			lwc_string_ref(string), &number);
	if (error != CSS_OK)
		return error;

	return css__stylesheet_style_append(style, number);
}

/**
 * Parse a custom property or a declaration with references.
 *
 * \param c         Parsing context
 * \param name      Name of the property
 * \param svg       Property of SVG, or -1 if it is another one
 * \param handler   Parser of the property, or NULL for a custom property
 * \param logical   Whether the property follows the direction
 * \param rule      Rule to add the declaration to
 * \return CSS_OK on success,
 *         CSS_INVALID if the declaration is not valid,
 *         appropriate error otherwise
 */
static css_error parseTextValue(css_language *c, lwc_string *name, int svg,
		css_prop_handler handler, bool logical, css_rule *rule)
{
	parserutils_vector *words = NULL;
	parserutils_error perror;
	css_token word;
	css_style *style = NULL;
	lwc_string *text = NULL;
	const char *source, *value;
	size_t source_len, len;
	css_value_kind kind;
	uint32_t count_at;
	int32_t ctx = 0;
	bool important;
	css_error error;

	source = css__parser_get_source(c->sheet->parser, &source_len);
	if (css__value_from_declaration(source, source_len, &value, &len,
			&important) == false)
		return CSS_INVALID;

	kind = css__value_check(value, len);
	if (kind == CSS_VALUE_CONTAINER_UNITS && handler != NULL &&
			css__container_value_check(c->sheet, name, value,
			len) == false)
		return CSS_INVALID;
	if (kind == CSS_VALUE_CONTAINER_UNITS)
		kind = CSS_VALUE_REFERENCES;
	if (kind == CSS_VALUE_INVALID ||
			(handler != NULL && kind != CSS_VALUE_REFERENCES) ||
			(svg >= 0 && kind != CSS_VALUE_REFERENCES &&
			css__svg_check(c, svg, value, len) == false))
		return CSS_INVALID;

	if (lwc_intern_string(value, len, &text) != lwc_error_ok)
		return CSS_NOMEM;

	error = css__stylesheet_style_create(c->sheet, &style);
	if (error != CSS_OK) {
		lwc_string_unref(text);
		return error;
	}

	error = css__stylesheet_style_append(style, buildOPV(handler != NULL ?
			OP_REFERENCE : OP_CUSTOM, 0, 0));
	if (error == CSS_OK)
		error = appendString(c, style, name);
	if (error == CSS_OK)
		error = appendString(c, style, text);

	if (error == CSS_OK && handler != NULL) {
		if (css__value_has_word(value, len, "revert") ||
				css__value_has_word(value, len, "revert-layer"))
			c->sheet->uses_revert = true;

		count_at = style->used;
		error = css__stylesheet_style_append(style, 0);

		memset(&word, 0, sizeof(word));
		word.type = CSS_TOKEN_IDENT;
		word.idata = c->strings[UNSET];
		perror = parserutils_vector_create(sizeof(word), 1, &words);
		if (perror == PARSERUTILS_OK)
			perror = parserutils_vector_append(words, &word);
		if (error == CSS_OK)
			error = css_error_from_parserutils_error(perror);
		if (error == CSS_OK)
			error = handler(c, words, &ctx, style);
		if (words != NULL)
			parserutils_vector_destroy(words);
		if (error == CSS_OK)
			style->bytecode[count_at] = style->used - count_at - 1;
	}

	if (error == CSS_OK && logical)
		css__add_style_flag(style, FLAG_LOGICAL);
	if (error == CSS_OK && important)
		css__add_style_flag(style, FLAG_IMPORTANT);
	if (error == CSS_OK)
		error = css__stylesheet_rule_append_style(c->sheet, rule,
				style);
	if (error != CSS_OK)
		css__stylesheet_style_destroy(style);

	lwc_string_unref(text);

	return error;
}

/** Tell if a property, given by its string, follows the direction. */
static bool isLogical(int prop)
{
	return prop >= PROP_INLINE_SIZE &&
			prop <= PROP_BORDER_BLOCK_WIDTH;
}

/**
 * Test if a declaration has references.
 *
 * \param vector  Vector of tokens
 * \param ctx     Position of the value
 * \return Whether there is a function that is replaced, a container unit, or
 *         currentcolor in a colour function
 */
static bool hasReferences(const parserutils_vector *vector, int32_t ctx)
{
	const css_token *token;
	int depth = 0;

	while ((token = parserutils_vector_iterate(vector, &ctx)) != NULL) {
		if (token->type == CSS_TOKEN_FUNCTION && (depth > 0 ||
				css__is_colour_function(lwc_string_data(
				token->idata), lwc_string_length(
				token->idata))))
			depth++;
		else if (depth > 0 && tokenIsChar(token, '('))
			depth++;
		else if (depth > 0 && tokenIsChar(token, ')'))
			depth--;
		else if (depth > 0 && token->type == CSS_TOKEN_IDENT &&
				lwc_string_length(token->idata) == 12 &&
				strncasecmp(lwc_string_data(token->idata),
				"currentcolor", 12) == 0)
			return true;
		if (token->type == CSS_TOKEN_FUNCTION &&
				css__is_reference_name(token->idata))
			return true;
		if (token->type == CSS_TOKEN_DIMENSION &&
				css__has_container_unit(lwc_string_data(
				token->idata), lwc_string_length(
				token->idata)))
			return true;
	}

	return false;
}

/** Tell if a value has a string that ends at the end of a line */
static bool hasBadString(const parserutils_vector *vector, int32_t ctx)
{
	const css_token *token;

	while ((token = parserutils_vector_iterate(vector, &ctx)) != NULL)
		if (token->type == CSS_TOKEN_INVALID_STRING)
			return true;

	return false;
}

/** Parse -webkit-box-orient as the direction of a flex container. */
static css_error parseBoxOrient(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);
	uint16_t value;

	if (token == NULL)
		return CSS_INVALID;
	if (isWord(token, CSS_TOKEN_IDENT, "vertical") ||
			isWord(token, CSS_TOKEN_IDENT, "block-axis"))
		value = FLEX_DIRECTION_COLUMN;
	else if (isWord(token, CSS_TOKEN_IDENT, "horizontal") ||
			isWord(token, CSS_TOKEN_IDENT, "inline-axis"))
		value = FLEX_DIRECTION_ROW;
	else
		return css__parse_flex_direction(c, vector, ctx, result);
	parserutils_vector_iterate(vector, ctx);
	return css__stylesheet_style_appendOPV(result,
			CSS_PROP_FLEX_DIRECTION, 0, value);
}

/** Parse -webkit-box-pack as justify-content. */
static css_error parseBoxPack(css_language *c,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *result)
{
	const css_token *token = parserutils_vector_peek(vector, *ctx);

	if (token == NULL)
		return CSS_INVALID;
	if (isWord(token, CSS_TOKEN_IDENT, "justify") == false)
		return css__parse_justify_content(c, vector, ctx, result);
	parserutils_vector_iterate(vector, ctx);
	return css__stylesheet_style_appendOPV(result,
			CSS_PROP_JUSTIFY_CONTENT, 0,
			JUSTIFY_CONTENT_SPACE_BETWEEN);
}

/** The properties of the first flexible boxes, which many pages for phones
 * use, with what does the same today. */
static const struct {
	const char *name;
	int property;
	css_prop_handler handler;
} old_box[] = {
	{ "-webkit-box-orient", FLEX_DIRECTION, parseBoxOrient },
	{ "-webkit-box-flex", FLEX_GROW, css__parse_flex_grow },
	{ "-webkit-box-pack", JUSTIFY_CONTENT, parseBoxPack },
	{ "-webkit-box-align", ALIGN_ITEMS, css__parse_align_items }
};

/** Find a name in old_box, -1 if it is not there. */
static int findOldBox(lwc_string *name)
{
	size_t length = lwc_string_length(name);
	size_t i;

	if (length < 16 || strncasecmp(lwc_string_data(name), "-webkit-box-",
			12) != 0)
		return -1;
	for (i = 0; i < sizeof(old_box) / sizeof(*old_box); i++)
		if (strlen(old_box[i].name) == length && strncasecmp(
				lwc_string_data(name), old_box[i].name,
				length) == 0)
			return i;
	return -1;
}

/**
 * Find a property by its name. The prefix -webkit- is not needed for any.
 *
 * \return its string, LAST_PROP + 1 if it is not known
 */
static int findProperty(css_language *c, lwc_string *name)
{
	const char *data = lwc_string_data(name);
	size_t length = lwc_string_length(name);
	int i;

	i = findOldBox(name);
	if (i >= 0)
		return old_box[i].property;
	if (length > 8 && strncasecmp(data, "-webkit-", 8) == 0) {
		data += 8;
		length -= 8;
	}
	for (i = FIRST_PROP; i <= LAST_PROP; i++)
		if (lwc_string_length(c->strings[i]) == length &&
				strncasecmp(lwc_string_data(c->strings[i]),
				data, length) == 0)
			break;
	return i;
}

/** Parse a property of SVG. */
static css_error parseSvgProperty(css_language *c, lwc_string *name,
		css_rule *rule)
{
	int svg = css__svg_find(name);
	css_error error;

	if (svg < 0)
		return CSS_INVALID;
	name = css__svg_name(svg);
	if (name == NULL)
		return CSS_NOMEM;
	error = parseTextValue(c, name, svg, NULL, false, rule);
	lwc_string_unref(name);
	return error;
}

/** Receiver of the longhands of an animation property */
typedef struct animation_target {
	css_language *c;	/**< Parsing context */
	css_style *style;	/**< Style to add to */
} animation_target;

/** Add a longhand of an animation property to a style */
static css_error addAnimationText(void *pw, const char *name,
		const char *value)
{
	animation_target *t = pw;
	lwc_string *strings[2];
	css_error error;
	int i;

	if (lwc_intern_string(name, strlen(name), &strings[0]) != lwc_error_ok)
		return CSS_NOMEM;
	if (lwc_intern_string(value, strlen(value), &strings[1]) !=
			lwc_error_ok) {
		lwc_string_unref(strings[0]);
		return CSS_NOMEM;
	}
	error = css__stylesheet_style_append(t->style,
			buildOPV(OP_CUSTOM, 0, 0));
	for (i = 0; i < 2; i++) {
		if (error == CSS_OK)
			error = appendString(t->c, t->style, strings[i]);
		lwc_string_unref(strings[i]);
	}
	return error;
}

/**
 * Parse a declaration of an animation-* or transition-* property.
 *
 * \param c         Parsing context
 * \param property  The property, from css__animation_property()
 * \param rule      Rule to add the declaration to
 * \return CSS_OK on success, CSS_INVALID if the declaration is not valid,
 *         appropriate error otherwise
 */
static css_error parseAnimation(css_language *c, const char *property,
		css_rule *rule)
{
	animation_target target = { c, NULL };
	const char *source, *value;
	size_t source_len, len;
	css_value_kind kind;
	css_error error;
	bool important;

	source = css__parser_get_source(c->sheet->parser, &source_len);
	if (css__value_from_declaration(source, source_len, &value, &len,
			&important) == false)
		return CSS_INVALID;
	kind = css__value_check(value, len);
	if (kind == CSS_VALUE_INVALID)
		return CSS_INVALID;
	error = css__stylesheet_style_create(c->sheet, &target.style);
	if (error != CSS_OK)
		return error;
	error = (kind >= CSS_VALUE_REFERENCES ? css__animation_defer :
			css__animation_expand)(property, value, len,
			addAnimationText, &target);
	if (error == CSS_OK && important)
		css__add_style_flag(target.style,
				FLAG_IMPORTANT);
	if (error == CSS_OK)
		error = css__stylesheet_rule_append_style(c->sheet, rule,
				target.style);
	if (error != CSS_OK)
		css__stylesheet_style_destroy(target.style);
	return error;
}

/** Test if a value is the word 'revert-layer'. */
static bool isRevertLayer(const parserutils_vector *vector, int32_t ctx)
{
	const css_token *token;

	consumeWhitespace(vector, &ctx);
	token = parserutils_vector_iterate(vector, &ctx);
	if (token == NULL || isWord(token, CSS_TOKEN_IDENT, "revert-layer") ==
			false)
		return false;
	consumeWhitespace(vector, &ctx);
	token = parserutils_vector_peek(vector, ctx);
	return token == NULL || tokenIsChar(token, '!');
}

/**
 * Parse the value 'revert-layer'.
 *
 * \param c        Parsing context
 * \param handler  Parser of the property
 * \param vector   Vector of tokens
 * \param ctx      Place in the vector, updated
 * \param style    Style to add to
 * \return CSS_OK on success, appropriate error otherwise
 */
static css_error parseRevertLayer(css_language *c, css_prop_handler handler,
		const parserutils_vector *vector, int32_t *ctx,
		css_style *style)
{
	parserutils_vector *words = NULL;
	css_token word;
	int32_t from = 0;
	css_error error;
	uint32_t i;

	consumeWhitespace(vector, ctx);
	parserutils_vector_iterate(vector, ctx);
	memset(&word, 0, sizeof(word));
	word.type = CSS_TOKEN_IDENT;
	word.idata = c->strings[UNSET];
	error = css_error_from_parserutils_error(parserutils_vector_create(
			sizeof(word), 1, &words));
	if (error != CSS_OK)
		return error;
	error = css_error_from_parserutils_error(parserutils_vector_append(
			words, &word));
	if (error == CSS_OK)
		error = handler(c, words, &from, style);
	parserutils_vector_destroy(words);
	for (i = 0; i < style->used; i++)
		if (getFlagValue(style->bytecode[i]) == FLAG_VALUE_UNSET)
			style->bytecode[i] = buildOPV(getOpcode(
					style->bytecode[i]),
					FLAG_REVERT_LAYER, 0);
	return error;
}

css_error parseProperty(css_language *c, const css_token *property,
		const parserutils_vector *vector, int32_t *ctx, css_rule *rule)
{
	const char *animation;
	css_error error;
	css_prop_handler handler = NULL;
	int i = 0;
	uint8_t flags = 0;
	css_style *style = NULL;
	const css_token *token;

	if (lwc_string_length(property->idata) >= 2 &&
			lwc_string_data(property->idata)[0] == '-' &&
			lwc_string_data(property->idata)[1] == '-') {
		if (lwc_string_length(property->idata) == 2)
			return CSS_INVALID;
		return parseTextValue(c, property->idata, -1, NULL, false, rule);
	}

	animation = css__animation_property(lwc_string_data(property->idata),
			lwc_string_length(property->idata));
	if (animation != NULL)
		return parseAnimation(c, animation, rule);

	i = findProperty(c, property->idata);
	if (i == LAST_PROP + 1 || i == FILL_OPACITY || i == STROKE_OPACITY)
		return parseSvgProperty(c, property->idata, rule);

	/* Get handler */
	handler = property_handlers[i - FIRST_PROP];
	assert(handler != NULL);
	if (findOldBox(property->idata) >= 0)
		handler = old_box[findOldBox(property->idata)].handler;

	if (hasReferences(vector, *ctx))
		return hasBadString(vector, *ctx) ? CSS_INVALID :
				parseTextValue(c, property->idata, -1, handler,
				isLogical(i), rule);

	/* allocate style */
	error = css__stylesheet_style_create(c->sheet, &style);
	if (error != CSS_OK)
		return error;

	assert (style != NULL);

	css__math_fold(c, vector, *ctx);

	/* Call the handler */
	error = isRevertLayer(vector, *ctx) ? parseRevertLayer(c, handler,
			vector, ctx, style) : handler(c, vector, ctx, style);
	if (error != CSS_OK) {
		css__stylesheet_style_destroy(style);
		return error;
	}

	/* Determine if this declaration is important or not */
	error = css__parse_important(c, vector, ctx, &flags);
	if (error != CSS_OK) {
		css__stylesheet_style_destroy(style);
		return error;
	}

	/* Ensure that we've exhausted all the input */
	consumeWhitespace(vector, ctx);
	token = parserutils_vector_iterate(vector, ctx);
	if (token != NULL) {
		/* Trailing junk, so discard declaration */
                css__stylesheet_style_destroy(style);
		return CSS_INVALID;
	}

	if (isLogical(i))
		css__add_style_flag(style, FLAG_LOGICAL);

	/* If it's important, then mark the style appropriately */
	if (flags != 0)
		css__add_style_flag(style, FLAG_IMPORTANT);

	/* Append style to rule */
	error = css__stylesheet_rule_append_style(c->sheet, rule, style);
	if (error != CSS_OK) {
                css__stylesheet_style_destroy(style);
		return error;
	}

	/* Style owned or destroyed by stylesheet, so forget about it */

	return CSS_OK;
}

