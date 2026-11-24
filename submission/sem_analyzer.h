/**
 * @file    sem_analyzer.h
 * @author  Kristian Duzek <xduzekk00>, Filip Nyahay <xnyahaf00>
 * @date    Created : 15.11.2026
 *          Last modified : 23.11.2026
 * @brief   Header file for the semantic analyzer
 */

#ifndef SEM_ANALYZER_H
#define SEM_ANALYZER_H

#include "../parser/ast/ast.h"

int semantic_analyze(ASTProgram* program);
int analyze_statement(const ASTStatement* stmt, ASTFunction* current_function,
                      DataType* out_type);
int analyze_value(const ASTValue* value, ASTFunction* current_function,
                  DataType* out_type);
int analyze_body(const ASTBody* body, ASTFunction* current_function,
                 DataType* out_type);
int analyze_block(const ASTBlock* block, ASTFunction* current_function,
                  DataType* out_type);
static int analyze_expression_type(const ASTExpression* expr,
                                   DataType* out_type);
static bool types_compatible(DataType expected, DataType actual);
static int analyze_expression_type(const ASTExpression* expr,
                                   DataType* out_type);

int semantic_main_function_pass(ASTProgram* program);

#endif
