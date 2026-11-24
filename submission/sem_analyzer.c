/**
 * @file    sem_analyzer.c
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 15.11.2026
 * 			Last modified : 23.11.2026
 * @brief   Implementation of the semantic analyzer
 */

#include "sem_analyzer.h"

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
int semantic_analyze(ASTProgram* program) {
    if (program == NULL) {
        return 99;
    }
    if (program->function_count > 0 && program->functions == NULL) {
        return 99;
    }

    int main_function_semantic_control = semantic_main_function_pass(program);
    if (main_function_semantic_control != 0) {
        return main_function_semantic_control;
    }

    // Analyze each function in the program
    for (size_t i = 0; i < program->function_count; ++i) {
        ASTFunction* function = &program->functions[i];
        if (function == NULL || function->body == NULL) {
            return 99;
        }

        ASTBody* body = function->body;
        DataType out_type;
        int result = analyze_body(body, function, &out_type);
        if (result != 0) {
            return result;
        }

        if (!function->has_return_type) {
            function->symbol->data_type = out_type;
        } else if (!types_compatible(function->symbol->data_type, out_type)) {
            return 10;
        }
    }
    return 0;
}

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
int analyze_statement(const ASTStatement* stmt, ASTFunction* current_function,
                      DataType* out_type) {
    if (stmt == NULL || current_function == NULL || out_type == NULL) {
        return 99;
    }

    DataType sem_type;
    ASTExpression* expression = NULL;
    ASTValue* value = NULL;
    int result;

    switch (stmt->kind) {
        case AST_STMT_ASSIGNMENT:
            if (stmt->data.assignment.target_symbol == NULL) {
                return 99;
            }
            if (stmt->data.assignment.target_symbol->sym_type != S_VAR) {
                return 7;
            }

            value = stmt->data.assignment.value;
            result = analyze_value(value, current_function, &sem_type);
            if (result != 0) {
                return result;
            }

            if (!types_compatible(
                    stmt->data.assignment.target_symbol->data_type, sem_type)) {
                return 6;
            }
            break;

        case AST_STMT_VALUE:
            value = stmt->data.value_stmt.value;
            result = analyze_value(value, current_function, &sem_type);
            if (result != 0) {
                return result;
            }
            break;

        case AST_STMT_VARIABLE_DEF:
            if (stmt->data.variable_def.symbol == NULL) {
                return 99;
            }

            value = stmt->data.variable_def.initializer;
            result = analyze_value(value, current_function, &sem_type);
            if (result != 0) {
                return result;
            }

            if (stmt->data.variable_def.symbol->data_type == T_INFERRED) {
                stmt->data.variable_def.symbol->data_type = sem_type;
            }

            else if (!types_compatible(
                         stmt->data.variable_def.symbol->data_type, sem_type)) {
                return 6;
            }
            break;

        case AST_STMT_RETURN:
            value = stmt->data.return_stmt.value;
            if (value != NULL) {
                result = analyze_value(value, current_function, out_type);

                if (result != 0) {
                    return result;
                }

                if (current_function->symbol->data_type != T_INFERRED &&
                    !types_compatible(current_function->symbol->data_type,
                                      *out_type)) {
                    return 10;  // non-matching return type
                }

            } else {
                *out_type = T_UNIT;
                if (current_function->symbol->data_type != T_INFERRED &&
                    current_function->symbol->data_type != T_UNIT) {
                    return 10;
                }
            }
            break;

        case AST_STMT_IF: {
            expression = stmt->data.if_stmt.condition;
            result = analyze_expression_type(expression, &sem_type);
            if (result != 0) {
                return result;
            }

            if (sem_type != T_BOOL) {
                return 6;
            }

            result = analyze_block(stmt->data.if_stmt.then_branch,
                                   current_function, out_type);
            if (result != 0) {
                return result;
            }

            if (stmt->data.if_stmt.else_branch != NULL &&
                (result = analyze_block(stmt->data.if_stmt.else_branch,
                                        current_function, out_type)) != 0) {
                return result;
            }
            break;
        }

        case AST_STMT_WHILE: {
            expression = stmt->data.while_stmt.condition;
            result = analyze_expression_type(expression, &sem_type);
            if (result != 0) {
                return result;
            }

            if (sem_type != T_BOOL) {
                return 6;
            }

            result = analyze_block(stmt->data.while_stmt.body, current_function,
                                   out_type);
            if (result != 0) {
                return result;
            }
            break;
        }

        default:
            return 99;
    }

    return 0;
}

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
static bool types_compatible(DataType expected, DataType actual) {
    if (expected == T_INFERRED || actual == T_INFERRED) {
        return false;
    }

    if (expected == actual) {
        return true;
    }

    return expected == T_DOUBLE && actual == T_INT;
}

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
                  DataType* out_type) {
    if (value == NULL || out_type == NULL) {
        return 99;
    }

    if (value->kind == AST_VALUE_EXPRESSION) {
        return analyze_expression_type(value->data.expression, out_type);
    } else if (value->kind == AST_VALUE_CALL) {
        ASTCall* call = value->data.call;

        if (call == NULL) {
            return 99;
        }

        if (call->function_symbol == NULL) {
            return 3;
        }

        if (call->function_symbol->sym_type != S_FUNC) {
            return 3;
        }

        if (call->arg_count !=
            call->function_symbol->function_data.params_count) {
            return 5;
        }
        if (call->arg_count > 0 &&
            (call->arguments == NULL ||
             call->function_symbol->function_data.function_params == NULL)) {
            return 99;
        }

        for (size_t i = 0; i < call->arg_count; ++i) {
            DataType argument_type;
            SymbolData* parameter =
                call->function_symbol->function_data.function_params[i];

            if (parameter == NULL || call->arguments[i] == NULL) {
                return 99;
            }

            int result =
                analyze_expression_type(call->arguments[i], &argument_type);
            if (result != 0) {
                return result;
            }

            if (parameter->data_type != T_ANY &&
                !types_compatible(parameter->data_type, argument_type)) {
                return 5;
            }
        }

        *out_type = call->function_symbol->data_type;
        return 0;
    }

    return 99;
}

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
                 DataType* out_type) {
    if (body == NULL || current_function == NULL || out_type == NULL) {
        return 99;
    }

    switch (body->kind) {
        case AST_BODY_VALUE: {
            ASTValue* value = body->data.value;

            if (value == NULL) {
                return 99;
            }

            int result = analyze_value(value, current_function, out_type);
            if (result != 0) {
                return result;
            }
            break;
        }
        case AST_BODY_BLOCK: {
            ASTBlock* block = body->data.block;

            if (block == NULL) {
                return 99;
            }

            int result = analyze_block(block, current_function, out_type);
            if (result != 0) {
                return result;
            }

            break;
        }
        default:
            return 99;
    }

    return 0;
}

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
                  DataType* out_type) {
    if (block == NULL || out_type == NULL) {
        return 99;
    }

    for (size_t i = 0; i < block->stmt_count; ++i) {
        if (block->statements == NULL || block->statements[i] == NULL) {
            return 99;
        }

        int result =
            analyze_statement(block->statements[i], current_function, out_type);
        if (result != 0) {
            return result;
        }
    }

    return 0;
}

/**
 * @brief Checks whether a data type is numeric.
 *
 * @param type Type to test.
 * @return true for integer and double types, otherwise false.
 */
static bool is_numeric_type(DataType type) {
    return type == T_INT || type == T_DOUBLE;
}

/**
 * @brief Checks whether a data type supports equality comparison.
 *
 * @param type Type to test.
 * @return true when equality and inequality are defined for the type.
 */
static bool is_equality_comparable_type(DataType type) {
    return type == T_INT || type == T_DOUBLE || type == T_STRING ||
           type == T_BOOL || type == T_UNIT;
}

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
                                 DataType right) {
    if (is_numeric_type(left) && is_numeric_type(right)) {
        return true;
    }

    if (left != right) {
        return false;
    }

    if (operator == AST_OP_EQUAL || operator == AST_OP_NOT_EQUAL) {
        return is_equality_comparable_type(left);
    }

    return left == T_STRING;
}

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
                                   DataType* out_type) {
    if (expr == NULL || out_type == NULL) {
        return 99;
    }

    switch (expr->type) {
        case AST_EXPR_INT:
            *out_type = T_INT;
            return 0;

        case AST_EXPR_DOUBLE:
            *out_type = T_DOUBLE;
            return 0;

        case AST_EXPR_STRING:
            *out_type = T_STRING;
            return 0;

        case AST_EXPR_UNIT:
            *out_type = T_UNIT;
            return 0;

        case AST_EXPR_ID: {
            if (expr->data.identifier == NULL) {
                return 3;
            }

            switch (expr->data.identifier->data_type) {
                case T_INT:
                    *out_type = T_INT;
                    return 0;
                case T_DOUBLE:
                    *out_type = T_DOUBLE;
                    return 0;
                case T_STRING:
                    *out_type = T_STRING;
                    return 0;
                case T_UNIT:
                    *out_type = T_UNIT;
                    return 0;
                case T_BOOL:
                    *out_type = T_BOOL;
                    return 0;
                case T_INFERRED:
                default:
                    return 6;
            }
        }

        case AST_EXPR_UNARY: {
            int result =
                analyze_expression_type(expr->data.unary.operand, out_type);
            if (result != 0) {
                return result;
            }

            switch (expr->data.unary.operator) {
                case AST_OP_SUBTRACT:
                    if (*out_type != T_INT && *out_type != T_DOUBLE) {
                        return 6;
                    }
                    break;

                case AST_OP_NEGATE:
                    if (*out_type != T_BOOL) {
                        return 6;
                    }
                    break;
                default:
                    return 99;
            }
            return 0;
        }

        case AST_EXPR_BINARY: {
            if (expr->data.binary.left == NULL ||
                expr->data.binary.right == NULL) {
                return 99;
            }

            DataType left;
            int result = analyze_expression_type(expr->data.binary.left, &left);
            if (result != 0) {
                return result;
            }

            DataType right;
            result = analyze_expression_type(expr->data.binary.right, &right);
            if (result != 0) {
                return result;
            }

            switch (expr->data.binary.operator) {
                case AST_OP_ADD:
                case AST_OP_SUBTRACT:
                case AST_OP_MULTIPLY:
                case AST_OP_DIVIDE:
                    if (left == T_INT && right == T_INT) {
                        *out_type = T_INT;
                    } else if ((left == T_INT || left == T_DOUBLE) &&
                               (right == T_INT || right == T_DOUBLE)) {
                        *out_type = T_DOUBLE;
                    } else {
                        return 6;
                    }
                    break;

                case AST_OP_LESS:
                case AST_OP_LESS_EQUAL:
                case AST_OP_GREATER:
                case AST_OP_GREATER_EQUAL:
                case AST_OP_EQUAL:
                case AST_OP_NOT_EQUAL:
                    if (are_comparable_types(expr->data.binary.operator, left,
                                             right)) {
                        *out_type = T_BOOL;
                    } else {
                        return 6;
                    }
                    return 0;

                default:
                    return 99;
            }
            return 0;
        }

        default:
            return 99;
    }
}

int semantic_main_function_pass(ASTProgram* program) {
    ASTFunction main_function;

    int count = 0;
    for (size_t i = 0; i < program->function_count; i++) {
        if (program->functions[i].is_main) {
            main_function = program->functions[i];
            count++;
        }
    }

    switch (count) {
        case 0:
            return 3;
        case 1:
            break;
        default:
            return 4;
    }

    if (main_function.param_count != 0) {
        return 5;
    }

    if (main_function.symbol->data_type != T_UNIT) {
        return 6;
    }

    return 0;
}
