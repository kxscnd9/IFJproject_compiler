/**
 * @file    parser.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 22.10.2026
 *          Last modified : 3.11.2026
 * @brief   AST construction, syntax analysis implementation
 */

#include "parser.h"
#include "expression.h"
#include "ast/ast.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <stdint.h>

void parser_advance(Parser *parser)
{
    free_token(&parser->current);

    parser->current = get_next_token(parser->scanner);
}

static void parser_init(Parser *parser, struct scanner *scanner, ScopeTable *scopes)
{
    parser->scanner = scanner;
    parser->scopes = scopes;

    parser->current = (struct token) {
        .value = NULL,
        .length = 0,
        .token_capacity = 0,
        .indent_depth = 0,
        .type = TOKEN_ANY,
    };

    parser_advance(parser);
}

int parser_resolve_variable (ScopeTable *scopes, const char *name, ASTSymbolRef *out_ref)
{
    if (out_ref == NULL) {
        return 99;
    }

    *out_ref = (ASTSymbolRef) {0};
    
    if (scopes == NULL || scopes->stack == NULL || name == NULL) {
        return 99;
    }

    SymbolData *symbol = scope_table_search(scopes, name);
    if (symbol == NULL) {
        return 3;
    }

    switch (symbol->sym_type) {
        case S_VAR:
        case S_VAL:
        case S_PARAM:
            break;

        case S_FUNC:
            return 6;

        default:
            return 99;
    }

    SymTable *declaring_scope = scopes->stack;

    while (declaring_scope->parent != NULL) {
        SymbolData *from_parent = st_search(declaring_scope->parent, name);
        if (from_parent != symbol) {
            break;
        }

        declaring_scope = declaring_scope->parent;
    }

    out_ref->symbol = symbol;
    out_ref->declaring_scope = declaring_scope;

    return 0;
}


static void parser_cleanup (Parser *parser)
{
    free_token (&parser->current);
}

static int parser_expect (Parser *parser, enum token_types expected)
{
    if (parser->current.type != expected) {
        fprintf(stderr, "\n[PARSER]\nExpected token [%d], got [%d].\n", (int) expected, (int) parser->current.type);
        return 2;
    }

    parser_advance(parser);
    return 0;
}

static void parser_skip_whitespace (Parser *parser)
{
    while (parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB) {
        parser_advance(parser);
    }
}

static void parser_skip_top_level_space (Parser *parser)
{
    while (parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB || parser->current.type == TOKEN_NEWLINE) {
        parser_advance(parser);
    }
}

// check for whether identifier name matches expected text

static int parser_expect_identifier (Parser *parser, const char *expected_text)
{
    if (parser->current.type != TOKEN_ID) {
        fprintf(stderr, "\n[PARSER]\nExpected an identifier.\n");
        return 2;
    }

    if (parser->current.value == NULL) {
        fprintf(stderr, "\n[PARSER]\nIdentifier contains no text.\n");
        return 99;
    }

    if(strcmp(parser->current.value, expected_text) != 0) {
        fprintf(stderr, "\n[PARSER]\nExpected identifier [%s], got [%s].\n", expected_text, parser->current.value);
        return 2;
    }

    parser_advance(parser);
    return 0;
}

// prologue parsing

static int parser_parse_prologue_content (Parser *parser)
{
    int result = parser_expect(parser, TOKEN_IMPORT);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect_identifier(parser, "ifj26");
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_DOT);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_MULTIPLY);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    if (parser->current.type != TOKEN_NEWLINE &&
        parser->current.type != TOKEN_INDENTATION &&
        parser->current.type != TOKEN_EOF) {
            fprintf(stderr, "\n[PARSER]\nExpected end of line / file after prologue.\n");
            return 2;
        }
    
    return 0;
}

// type parsing

static int parser_parse_type (Parser *parser, DataType *out_type)
{
    DataType parsed_type;

    switch (parser->current.type) {
        case TOKEN_INT:
            parsed_type = T_INT;
            break;
        case TOKEN_DOUBLE:
            parsed_type = T_DOUBLE;
            break;
        case TOKEN_STRING:
            parsed_type = T_STRING;
            break;
        case TOKEN_UNIT:
            parsed_type = T_UNIT;
            break;
        default:
            fprintf(stderr, "\n[PARSER]\nExpected a type.\n");
            return 2;
    }

    *out_type = parsed_type;
    parser_advance(parser);
    return 0;
}

// optional return type parsing

static int parser_parse_return_type_opt (Parser *parser, ASTFunction *function)
{
    function->has_return_type = false;

    if (parser->current.type != TOKEN_COLON) {
        return 0;
    }

    parser_advance(parser);
    parser_skip_whitespace(parser);

    DataType parsed_type;
    int result = parser_parse_type(parser, &parsed_type);

    if (result != 0) {
        return result;
    }

    function->return_type = parsed_type;
    function->has_return_type = true;

    parser_skip_whitespace(parser);

    return 0;
}

// identifier work - saving id name

static int parser_take_identifier (Parser *parser, char **out_name)
{
    *out_name = NULL;

    if (parser->current.type != TOKEN_ID) {
        fprintf(stderr, "\n[PARSER]\nExpected an identifier.\n");
        return 2;
    }

    if (parser->current.value == NULL) {
        fprintf(stderr,  "\n[PARSER]\nIdentifier contains no text.\n");
        return 99;
    }

    size_t length = (size_t) strlen(parser->current.value);
    char *copy = malloc(length + 1);
    if (copy == NULL) {
        fprintf(stderr, "\n[PARSER]\nUnable to allocate identifier text.\n");
        return 99;
    }

    memcpy(copy, parser->current.value, length + 1);
    *out_name = copy;
    parser_advance(parser);

    return 0;
}

static int parser_skip_param_space (Parser *parser, bool *out_had_newline)
{
    bool had_newline = false;
    int indent = 0;

    while (true) {
        switch (parser->current.type) {
            case TOKEN_WHITESPACE:
            case TOKEN_TAB:
                parser_advance(parser);
                break;

            case TOKEN_NEWLINE:
                had_newline = true;
                indent = 0;
                parser_advance(parser);
                break;

            case TOKEN_INDENTATION:
                had_newline = true;
                indent = parser->current.indent_depth;
                parser_advance(parser);
                break;

            default:
                *out_had_newline = had_newline;

                if (had_newline && parser->current.type != TOKEN_EOF && indent == 0) {
                    fprintf(stderr, "\n[PARSER]\nParameter followup must be indented.\n");
                    return 2;
                }
                return 0;
        }
    }
}

// single parameter parsing

static int parser_parse_parameter (Parser *parser, const ASTFunction *function, SymbolData **out_param)
{
    *out_param = NULL;
    char *name = NULL;
    DataType type;
    bool had_newline;
    int result;

    result = parser_take_identifier(parser, &name);
    if (result != 0) {
        free(name);
        return result;
    }

    result = parser_skip_param_space(parser, &had_newline);
    if (result != 0) {
        free(name);
        return result;
    }

    result = parser_expect(parser, TOKEN_COLON);
    if (result != 0) {
        free(name);
        return result;
    }

    result = parser_skip_param_space(parser, &had_newline);
    if (result != 0) {
        free(name);
        return result;
    }

    result = parser_parse_type(parser, &type);
    if (result != 0) {
        free(name);
        return result;
    }

    for (size_t i = 0; i < function->param_count; i++) {
        if (strcmp(function->params[i]->key, name) == 0) {
            result = 4;
            free(name);
            return result;
        }
    }

    result = scope_table_insert(parser->scopes, name, S_PARAM, type);
    if (result != 0) {
        result = 99;
        free(name);
        return result;
    }

    SymbolData *symbol = scope_table_search(parser->scopes, name);
    if (symbol == NULL) {
        result = 99;
        free(name);
        return result;
    }

    *out_param = symbol;

    free(name);
    return 0;
}

// whole param list parsing

static int parser_parse_param_list (Parser *parser, ASTFunction *function)
{
    bool had_newline;
    int result = parser_skip_param_space(parser, &had_newline);

    if (result != 0) {
        return result;
    }

    if (parser->current.type == TOKEN_CLOSE_BRACKET) {
        return 0;
    }

    while (true) {
        SymbolData *param = NULL;

        result = parser_parse_parameter(parser, function, &param);
        if (result != 0) {
            return result;
        }

        if (function->param_count >= SIZE_MAX / sizeof *function->params) {
            return 99;
        }

        size_t new_count = function->param_count + 1;

        SymbolData **new_params = realloc(function->params, new_count * sizeof *function->params);

        if (new_params == NULL) {
            fprintf(stderr, "\n[PARSER]\nUnable to allocate memory for params.\n");
            return 99;
        }

        function->params = new_params;
        function->params[function->param_count] = param;
        function->param_count++;

        result = parser_skip_param_space(parser, &had_newline);
        if (result != 0) {
            return result;
        }
        
        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            return 0;
        }

        result = parser_expect(parser, TOKEN_COMMA);
        if (result != 0) {
            return result;
        }

        result = parser_skip_param_space(parser, &had_newline);
        if (result != 0) {
            return result;
        }

        if (parser->current.type == TOKEN_CLOSE_BRACKET) {
            if (!had_newline) {
                fprintf(stderr, "\n[PARSER]\nTrailing comma requires a newline.\n");
                return 2;
            }

            return 0;
        }
    }
}

// function header parsing

static int parser_parse_function_header (Parser *parser, ASTFunction *out_function)
{
    ASTFunction function;
    ast_function_init(&function);

    int result = parser_expect(parser, TOKEN_DEF);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_take_identifier(parser, &function.name);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_OPEN_BRACKET);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    result = parser_parse_param_list(parser, &function);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    result = parser_expect(parser, TOKEN_CLOSE_BRACKET);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_parse_return_type_opt(parser, &function);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    result = parser_expect(parser, TOKEN_ASSIGN);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    parser_skip_whitespace(parser);

    *out_function = function;
    return 0;
}

static int parser_parse_main_annotation_opt (Parser *parser, bool *out_is_main)
{
    *out_is_main = false;

    if (parser->current.type != TOKEN_AT) {
        return 0;
    }

    parser_advance(parser);

    int result = parser_expect_identifier(parser, "main");
    if (result != 0) {
        return result;
    }

    *out_is_main = true;

    parser_skip_whitespace(parser);

    if (parser->current.type == TOKEN_NEWLINE) {
        parser_advance(parser);
        parser_skip_top_level_space(parser);
    }

    return 0;
}

static int parser_parse_expression_body (Parser *parser, ASTExpression **out_expression)
{
    *out_expression = NULL;
    ASTExpression *expression = NULL;
    int result = expression_parse(parser, &expression);
    if (result != 0) {
        return result;
    }

    if (parser->current.type != TOKEN_NEWLINE &&
        parser->current.type != TOKEN_INDENTATION &&
        parser->current.type != TOKEN_EOF) {
        fprintf(stderr, "\n[PARSER]\nExpected end of line after function body.\n");
        ast_expression_destroy(expression);
        return 2;
    }

    *out_expression = expression;
    return 0;
}

int parser_parse_function (Parser *parser, ASTFunction *out_function)
{
    if (parser == NULL || out_function == NULL || parser->scopes == NULL ||
        parser->scopes->stack == NULL) {
        return 99;
    }

    bool is_main = false;

    int result = parser_parse_main_annotation_opt(parser, &is_main);
    if (result != 0) {
        return result;
    }

    SymTable *function_scope = scope_table_enter_scope(parser->scopes);
    if (function_scope == NULL) {
        return 99;
    }

    ASTFunction function;
    ast_function_init(&function);

    result = parser_parse_function_header(parser, &function);
    function.scope = function_scope;
    if (result != 0) {
        goto cleanup;
    }

    function.is_main = is_main;

    ASTExpression *expression = NULL;

    result = parser_parse_expression_body(parser, &expression);
    if (result != 0) {
        goto cleanup;
    }

    ASTValue *value = ast_value_create_expression(expression);
    if (value == NULL) {
        ast_expression_destroy(expression);
        result = 99;
        goto cleanup;
    }

    ASTBody *body = ast_body_create_value(value);
    if (body == NULL) {
        ast_value_destroy(value);
        result = 99;
        goto cleanup;
    }

    function.body = body;

    *out_function = function;

    ast_function_init(&function);
    result = 0;
    cleanup:
        scope_table_exit_scope(parser->scopes);
        ast_function_clear(&function);
        return result; 
}



