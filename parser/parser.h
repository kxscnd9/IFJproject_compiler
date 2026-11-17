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
#include "../symtable/scope_table.h"
#include "ast/ast.h"

struct scanner;
struct ast_program;

typedef struct {
    struct scanner *scanner;
    struct token current;

    ScopeTable *scopes;

    size_t line_indent;
    bool at_line_start;
} Parser;

void parser_advance(Parser *parser);
int parser_function(struct scanner *scanner,struct ast_program **ast_out);
int parser_resolve_variable(ScopeTable *scopes, const char *name, SymbolData* out_ref);
int parser_parse_function (Parser *parser, ASTFunction *out_function);

#endif
