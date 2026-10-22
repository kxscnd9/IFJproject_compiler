/**
 * @file    parser.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 22.10.2026
 * @brief   Header file - syntax analysis and AST construction
 */

#ifndef PARSER_H
#define PARSER_H

struct scanner;
struct ast_program;

int parser_function(
    struct scanner *scanner,
    struct ast_program **ast_out
);

#endif