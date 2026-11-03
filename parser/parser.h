/**
 * @file    parser.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 11.3.2026
 * @brief   Header file - syntax analysis and AST construction
 */

#ifndef PARSER_H
#define PARSER_H

#include "../compiler/scanner.h"

struct scanner;
struct ast_program;

typedef struct {
    struct scanner *scanner;
    struct token current;
} Parser;

void parser_advance(Parser *parser);

int parser_function(
    struct scanner *scanner,
    struct ast_program **ast_out
);

#endif