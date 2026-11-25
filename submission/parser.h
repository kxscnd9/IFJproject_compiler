/**
 * @file    parser.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 25.11.2026
 * @brief   Header file - syntax analysis
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "scanner.h"
#include "scope_table.h"

struct scanner;
struct ast_program;

typedef struct {
    struct scanner* scanner;
    struct token current;

    ScopeTable* scopes;

    size_t line_indent;
    bool at_line_start;
} Parser;

/**
 * @brief releases the current token and reads the next
 *
 * @note updates logical-line indentation and line-start tracking
 *
 * @param[in,out] parser initialized parser
 */
void parser_advance(Parser* parser);

/**
 * @brief parses the input program and constructs its AST
 *
 * @note creates the global symtable scope, registers built-ins, and parses the
 * prologue followed by function definitions
 *
 * @param[in,out] scanner input scanner
 * @param[out] ast_out receives the program AST
 * @return 0 - success
 * @note in case of error detection, terminates process and returns its
 * respective error code
 */
int parser_function(struct scanner* scanner, struct ast_program** ast_out);

/**
 * @brief parses a function definition
 *
 * @note creates the function scope, parses its header and body, and applies
 * the implemented Unit-return transformations to block bodies
 *
 * @param[in,out] parser parser positioned at the annotation or def keyword
 * @param[out] out_function receives the parsed function
 * @return 0 - success
 * @note detected errors terminate the process
 */
int parser_parse_function(Parser* parser, ASTFunction* out_function);

#endif
