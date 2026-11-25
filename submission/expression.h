/**
 * @file    expression.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 3.11.2026
 *          Last modified : 24.11.2026
 * @brief   Header file - expression parser
 */

#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "ast.h"
#include "parser.h"

/**
 * @brief parses a complete expression using precedence analysis
 * @param[in,out] parser parser positioned before the expression
 * @param[out] out_expression receives the expression owned by the caller
 *                            or NULL on failure
 * @retval 0 - success
 * @retval 1 - invalid double literal conversion
 * @retval 2 - invalid expression syntax or integer literal
 * @retval 99 - internal error or AST/allocation failure
 */
int expression_parse(Parser* parser, ASTExpression** out_expression);

/**
 * @brief parses an expression with an optional already consumed first operand
 *
 * @note takes ownership of first on entry
 *
 * @param[in,out] parser parser positioned after first, or before the expression
 *                      when first is NULL (in this case it's as if
 * expression_parse is called)
 * @param[in] first Initial operand AST
 * @param[out] out_expression Receives the expression owned by the caller
 *                            or NULL on failure
 * @retval 0 - success
 * @retval 1 - invalid double literal conversion
 * @retval 2 - invalid expression syntax or integer literal
 * @retval 99 - internal error or AST/allocation failure
 */
int expression_parse_from_first(Parser* parser, ASTExpression* first,
                                ASTExpression** out_expression);

/**
 * @brief parses a single term used as a function-call argument
 *
 * accepts an identifier, literal, Unit literal, or a numeric literal
 * preceded by unary minus
 *
 * @param[in,out] parser parser positioned at the term
 * @param[out] out_expression receives the term owned by the caller
 *                            or NULL on failure
 * @retval 0 - success
 * @retval 1 - invalid floating-point literal conversion
 * @retval 2 - invalid term syntax or integer literal
 * @retval 99 - internal error or AST/allocation failure
 */
int expression_parse_term(Parser* parser, ASTExpression** out_expression);

#endif
