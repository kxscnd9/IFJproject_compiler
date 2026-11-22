/**
 * @file    expression.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 3.11.2026
 *          Last modified : 13.11.2026
 * @brief   Header file - expression parser
 */

#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "ast/ast.h"
#include "parser.h"

int expression_parse(Parser* parser, ASTExpression** out_expression);
int expression_parse_from_first(Parser* parser, ASTExpression* first,
                                ASTExpression** out_expression);
int expression_parse_term(Parser* parser, ASTExpression** out_expression);

#endif
