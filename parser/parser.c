/**
 * @file    parser.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 22.10.2026
 *          Last modified : 22.10.2026
 * @brief   AST construction, syntax analysis implementation
 */

#include "parser.h"
#include "../compiler/scanner.h"

#include <stdio.h>

typedef struct {
    struct scanner *scanner;
    struct token current;
} Parser;

static void parser_advance (Parser *parser)
{
    free_token(&parser->current);

    parser->current = get_next_token(parser->scanner);
}

static void parser_init (Parser *parser, struct scanner *scanner)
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


static void parser_cleanup (Parser *parser)
{
    free_token (&parser->current);
}

static int parser_expect(Parser *parser, enum token_types expected)
{
    if (parser->current.type != expected) {
        fprintf(stderr, "[PARSER ERROR]\nExpected token %d, got %d.\n", (int) expected, (int) parser->current.type);
        return 2;
    }

    parser_advance(parser);
    return 0;
}