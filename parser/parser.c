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

static void parser_init(Parser *parser, struct scanner *scanner)
{
    parser->scanner = scanner;

    parser->current = (struct token) {
        .value = NULL,
        .length = 0,
        .token_capacity = 0,
        .type = TOKEN_ANY,
    };

    parser_advance(parser);
}


static void parser_cleanup(Parser *parser)
{
    free_token (&parser->current);
}

static int parser_expect(Parser *parser, enum token_types expected)
{
    if (parser->current.type != expected) {
        fprintf(stderr, "\n[PARSER]\nExpected token [%d], got [%d].\n", (int) expected, (int) parser->current.type);
        return 2;
    }

    parser_advance(parser);
    return 0;
}

static void parser_skip_whitespace(Parser *parser)
{
    while (parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB) {
        parser_advance(parser);
    }
}

static void parser_skip_top_level_space(Parser *parser)
{
    while (parser->current.type == TOKEN_WHITESPACE || parser->current.type == TOKEN_TAB || parser->current.type == TOKEN_NEWLINE) {
        parser_advance(parser);
    }
}

// check for whether identifier name matches expected text

static int parser_expect_identifier(Parser *parser, const char *expected_text)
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

static int parser_parse_prologue_content(Parser *parser)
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

static int parser_parse_type(Parser *parser, ASTType *out_type)
{
    ASTType parsed_type;

    switch (parser->current.type) {
        case TOKEN_INT:
            parsed_type = AST_TYPE_INT;
            break;
        case TOKEN_DOUBLE:
            parsed_type = AST_TYPE_DOUBLE;
            break;
        case TOKEN_STRING:
            parsed_type = AST_TYPE_STRING;
            break;
        case TOKEN_UNIT:
            parsed_type = AST_TYPE_UNIT;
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

static int parser_parse_return_type_opt(Parser *parser, ASTFunction *function)
{
    function->has_return_type = false;

    if (parser->current.type != TOKEN_COLON) {
        return 0;
    }

    parser_advance(parser);
    parser_skip_whitespace(parser);

    ASTType parsed_type;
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

static int parser_parse_parameter (Parser *parser, ASTParameter *out_parameter)
{
    char *name = NULL;
    ASTType type;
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

    out_parameter->name = name;
    out_parameter->type = type;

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
        ASTParameter parameter = {.name = NULL, .type = AST_TYPE_UNIT};

        result = parser_parse_parameter(parser, &parameter);
        if (result != 0) {
            return result;
        }

        if (function->param_count >= SIZE_MAX / sizeof *function->params) {
            free(parameter.name);
            return 99;
        }

        size_t new_count = function->param_count + 1;

        ASTParameter *new_params = realloc(function->params, new_count * sizeof(*function->params));

        if (new_params == NULL) {
            free(parameter.name);
            fprintf(stderr, "\n[PARSER]\nUnable to allocate memory for params.\n");
            return 99;
        }

        function->params = new_params;
        function->params[function->param_count] = parameter;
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

static int parser_parse_unit_body (Parser *parser, ASTExpression **out_body)
{
    *out_body = NULL;

    int result = parser_expect(parser, TOKEN_OPEN_BRACKET);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    result = parser_expect(parser, TOKEN_CLOSE_BRACKET);
    if (result != 0) {
        return result;
    }

    parser_skip_whitespace(parser);

    if (parser->current.type != TOKEN_NEWLINE && parser->current.type != TOKEN_EOF) {
        fprintf(stderr, "\n[PARSER]\nExpected end of line / file after Unit body.\n");
        return 2;
    }

    ASTExpression *body = ast_expression_create_unit();
    if (body == NULL) {
        fprintf(stderr, "\n[PARSER]\nUnable to allocate Unit expression.\n");
        return 99;
    }

    *out_body = body;
    return 0;
}

static int parser_parse_function (Parser *parser, ASTFunction *out_function)
{
    bool is_main = false;

    int result = parser_parse_main_annotation_opt(parser, &is_main);
    if (result != 0) {
        return result;
    }

    ASTFunction function;

    result = parser_parse_function_header(parser, &function);
    if (result != 0) {
        return result;
    }

    function.is_main = is_main;

    ASTExpression *unit_expression = NULL;

    result = parser_parse_unit_body(parser, &unit_expression);
    if (result != 0) {
        ast_function_clear(&function);
        return result;
    }

    ASTValue *value = ast_value_create_expression(unit_expression);
    if (value == NULL) {
        ast_expression_destroy(unit_expression);
        ast_function_clear(&function);
        return 99;
    }

    ASTBody *body = ast_body_create_value(value);
    if (body == NULL) {
        ast_value_destroy(value);
        ast_function_clear(&function);
        return 99;
    }

    function.body = body;

    *out_function = function;
    return 0;
}




