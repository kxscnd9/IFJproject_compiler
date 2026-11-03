/**
 * @file    expression.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 3.11.2026
 *          Last modified : 3.11.2026
 * @brief   Header file - expression parser
 */

#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "parser.h"
#include "ast/ast.h"

int expression_parse(Parser *parser, ASTExpression **out_expression);

#endif
