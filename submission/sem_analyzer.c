/**
 * @file    sem_analyzer.c
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 15.11.2026
 * 			Last modified : 23.11.2026
 * @brief   Implementation of the semantic analyzer
 */

#include "sem_analyzer.h"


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
        DataType out_type = T_UNIT;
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


static bool types_compatible(DataType expected, DataType actual) {
    if (expected == T_INFERRED || actual == T_INFERRED) {
        return false;
    }

    if (expected == actual) {
        return true;
    }

    return expected == T_DOUBLE && actual == T_INT;
}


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


static bool is_numeric_type(DataType type) {
    return type == T_INT || type == T_DOUBLE;
}


static bool is_equality_comparable_type(DataType type) {
    return type == T_INT || type == T_DOUBLE || type == T_STRING ||
           type == T_BOOL || type == T_UNIT;
}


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
