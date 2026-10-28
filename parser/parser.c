/**
 * @file    parser.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 22.10.2026
 *          Last modified : 28.10.2026
 * @brief   AST construction, syntax analysis implementation
 */

#include "parser.h"
#include "../compiler/scanner.h"
#include "ast/ast.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <stdint.h>

typedef struct {
    struct scanner *scanner;
    struct token current;
} Parser;

static void parser_advance(Parser *parser)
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
        fprintf(stderr, "[PARSER]\nExpected token [%d], got [%d].\n", (int) expected, (int) parser->current.type);
        return 2;
    }

    parser_advance(parser);
    return 0;
}

static void parser_skip_whitespace(Parser *parser)
{
    while (parser->current.type == TOKEN_WHITESPACE) {
        parser_advance(parser);
    }
}

static int parser_expect_identifier(Parser *parser, const char *expected_text)
{
    if (parser->current.type != TOKEN_ID) {
        fprintf(stderr, "[PARSER]\nExpected an identifier.\n");
        return 2;
    }

    if (parser->current.value == NULL) {
        fprintf(stderr, "[PARSER]\nIdentifier contains no text.\n");
        return 99;
    }

    if(strcmp(parser->current.value, expected_text) != 0) {
        fprintf(stderr, "[PARSER]\nExpected identifier [%s], got [%s].\n", expected_text, parser->current.value);
        return 2;
    }

    parser_advance(parser);
    return 0;
}

// Prologue parsing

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
            fprintf(stderr, "[PARSER]\nExpected end of line / file after prologue.\n");
            return 2;
        }
    
    return 0;
}

// Type parsing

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
            fprintf(stderr, "[PARSER]\nExpected a type.\n");
            return 2;
    }

    *out_type = parsed_type;
    parser_advance(parser);
    return 0;
}

// Optional return type parsing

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



