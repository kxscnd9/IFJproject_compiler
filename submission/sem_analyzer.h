/**
 * @file    sem_analyzer.h
 * @author  Kristian Duzek <xduzekk00>, Filip Nyahay <xnyahaf00>
 * @date    Created : 15.11.2026
 *          Last modified : 23.11.2026
 * @brief   Header file for the semantic analyzer
 */

#ifndef SEM_ANALYZER_H
#define SEM_ANALYZER_H

#include "ast.h"

/**
 * @brief Performs semantic analysis of all functions in a program.
 *
 * Each function body is checked for valid expressions, statements and
 * type relationships.
 *
 * @param program AST representation of the whole program.
 * @return 0 when the program is semantically valid, otherwise the relevant
 *         semantic error code or 99 for an invalid AST.
 */
int semantic_analyze(ASTProgram* program);

/**
 * @brief Checks one statement and all expressions used by that statement.
 *
 * The function validates assignments, variable definitions, return values,
 * conditions and nested blocks. It also performs type inference for variables
 * declared with T_INFERRED.
 *
 * @param stmt Statement to analyze.
 * @return 0 when the statement is valid, otherwise the relevant semantic
 *         error code or 99 for an invalid AST.
 */

// int analyze_statement(const ASTStatement* stmt, ASTFunction*
// current_function, DataType* out_type);

/**
 * @brief Tests whether a value of one type can be used where another is
 * expected.
 *
 * Exact type matches are accepted. An integer can additionally be used where
 * a double is expected; unknown and unresolved inferred types are rejected.
 *
 * @param expected Type required by the context.
 * @param actual Type of the analyzed value.
 * @return true when the types are compatible, otherwise false.
 */
static bool types_compatible(DataType expected, DataType actual);

/**
 * @brief Determines the semantic type of an AST value and analyzes it.
 *
 * Values can contain either an expression or a function call. For calls, the
 * function symbol, argument count and argument types are checked as well.
 *
 * @param value Value to analyze.
 * @param out_type Destination for the resulting type.
 * @return 0 when the value is valid, otherwise the relevant semantic error
 *         code or 99 for an invalid AST.
 */
int analyze_value(const ASTValue* value, ASTFunction* current_function,
                  DataType* out_type);

/**
 * @brief Analyzes a function body represented by an AST body node.
 *
 * A body may contain one value or a block of statements. The corresponding
 * nested analyzer is called according to the body kind.
 *
 * @param body Function body to analyze.
 * @return 0 when the body is valid, otherwise the relevant semantic error
 *         code or 99 for an invalid AST.
 */
int analyze_body(const ASTBody* body, ASTFunction* current_function,
                 DataType* out_type);

/**
 * @brief Analyzes every statement in a block in source order.
 *
 * The analysis stops at the first missing or invalid statement.
 *
 * @param block Block of statements to analyze.
 * @return 0 when all statements are valid, otherwise the relevant semantic
 *         error code or 99 for an invalid AST.
 */
int analyze_block(const ASTBlock* block, ASTFunction* current_function,
                  DataType* out_type);

/**
 * @brief Checks whether a data type is numeric.
 *
 * @param type Type to test.
 * @return true for integer and double types, otherwise false.
 */
static bool is_numeric_type(DataType type);

/**
 * @brief Checks whether a data type supports equality comparison.
 *
 * @param type Type to test.
 * @return true when equality and inequality are defined for the type.
 */
static bool is_equality_comparable_type(DataType type);

/**
 * @brief Checks whether two operand types may be used with an operator.
 *
 * Numeric types are mutually comparable. Other types must match exactly;
 * equality operators support the listed equality-comparable types, while
 * ordering operators are supported for strings.
 *
 * @param operator Operator that will be applied to the operands.
 * @param left Type of the left operand.
 * @param right Type of the right operand.
 * @return true when the operands are valid for the operator, otherwise false.
 */
static bool are_comparable_types(ASTOperator operator, DataType left,
                                 DataType right);

/**
 * @brief Infers and validates the semantic type of an expression.
 *
 * The function recursively analyzes identifiers, unary expressions and binary
 * expressions, and verifies that every operator is used with valid operand
 * types.
 *
 * @param expr Expression to analyze.
 * @param out_type Destination for the inferred expression type.
 * @return 0 when the expression is valid, otherwise the relevant semantic
 *         error code or 99 for an invalid AST.
 */
static int analyze_expression_type(const ASTExpression* expr,
                                   DataType* out_type);

int semantic_main_function_pass(ASTProgram* program);

DataType type_check_expression(ASTExpression* expr, int* err);
DataType type_check_value(ASTValue* value, int* err);
#endif
