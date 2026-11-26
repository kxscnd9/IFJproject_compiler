/**
 * @file    sem_analyzer.c
 * @author  Kristian Duzek <xduzekk00>
 * @date    Created : 15.11.2026
 * 			Last modified : 23.11.2026
 * @brief   Implementation of the semantic analyzer
 */

#include "sem_analyzer.h"

#include <assert.h>
#include <stdio.h>

#include "ast.h"
#include "symtable.h"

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

        // NOTE: for now
        // if (!function->has_return_type) {
        //     function->symbol->data_type = out_type;
        // } else if (!types_compatible(function->symbol->data_type, out_type))
        // {
        //     return 10;
        // }
    }
    return 0;
}

static bool is_same_type(DataType dest, DataType expr) {
    assert(dest != T_INFERRED);
    assert(expr != T_INFERRED);

    return dest == expr;
}

int analyze_statement(const ASTStatement* stmt, ASTFunction* current_function) {
    ifj_assert(stmt != NULL);
    ifj_assert(current_function != NULL);

    DataType sem_type;
    bool can_assign;
    ASTExpression* expression = NULL;
    ASTValue* value = NULL;
    int result;

    switch (stmt->kind) {
        case AST_STMT_ASSIGNMENT:
            ifj_assert(stmt->data.assignment.target_symbol != NULL);

            if (stmt->data.assignment.target_symbol->sym_type != S_VAR) {
                return 7;
            }

            value = stmt->data.assignment.value;
            sem_type = type_check_value(value, &result);
            if (result != 0) {
                return result;
            }

            can_assign = is_same_type(
                stmt->data.assignment.target_symbol->data_type, sem_type);
            if (can_assign == false) {
                return 6;
            }
            break;

        case AST_STMT_VALUE:
            value = stmt->data.value_stmt.value;
            sem_type = type_check_value(value, &result);
            if (result != 0) {
                return result;
            }
            break;

        case AST_STMT_VARIABLE_DEF:
            ifj_assert(stmt->data.assignment.target_symbol != NULL);

            value = stmt->data.variable_def.initializer;
            sem_type = type_check_value(value, &result);
            if (result != 0) {
                return result;
            }

            if (stmt->data.variable_def.symbol->data_type == T_INFERRED) {
                stmt->data.variable_def.symbol->data_type = sem_type;
            }

            can_assign = is_same_type(stmt->data.variable_def.symbol->data_type,
                                      sem_type);
            if (can_assign == false) {
                return 6;
            }
            break;

        case AST_STMT_RETURN:
            value = stmt->data.return_stmt.value;
            if (value != NULL) {
                sem_type = type_check_value(value, &result);
                if (result != 0) {
                    return result;
                }

                // NOTE:
                // problem of inferring here, is that by rule 4 in sec. 2.3
                // there might be paths of ifs that arent unit
                // and when that is true, that is a semantic error
                // but for testing right now i leave it here
                if (current_function->symbol->data_type == T_INFERRED) {
                    current_function->symbol->data_type = sem_type;
                    return 0;
                }

                if (!is_same_type(current_function->symbol->data_type,
                                  sem_type)) {
                    fprintf(stderr,
                            "Return type doesnt match header and cannot be "
                            "inferred\n");
                    return 10;
                }
            }

            // Same as above
            if (current_function->symbol->data_type == T_INFERRED) {
                current_function->symbol->data_type = T_UNIT;
                return 0;
            }

            if (current_function->symbol->data_type != T_UNIT) {
                fprintf(stderr,
                        "Return of type Unit in function declared with other "
                        "type\n");
                return 10;
            }

            break;

        case AST_STMT_IF:
            expression = stmt->data.if_stmt.condition;
            sem_type = type_check_expression(expression, &result);
            if (result != 0) {
                return result;
            }

            if (sem_type != T_BOOL) {
                return 6;
            }

            result = analyze_block(stmt->data.if_stmt.then_branch,
                                   current_function, &sem_type);
            if (result != 0) {
                return result;
            }

            if (stmt->data.if_stmt.else_branch != NULL &&
                (result = analyze_block(stmt->data.if_stmt.else_branch,
                                        current_function, &sem_type)) != 0) {
                return result;
            }
            break;

        case AST_STMT_WHILE:
            expression = stmt->data.while_stmt.condition;
            sem_type = type_check_expression(expression, &result);
            if (result != 0) {
                return result;
            }

            if (sem_type != T_BOOL) {
                return 6;
            }

            result = analyze_block(stmt->data.while_stmt.body, current_function,
                                   &sem_type);
            if (result != 0) {
                return result;
            }
            break;

        default:
            ifj_assert("Unreachable");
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

// int analyze_value(const ASTValue* value, ASTFunction* current_function,
//                   DataType* out_type) {
//     if (value == NULL || out_type == NULL) {
//         return 99;
//     }
//
//     if (value->kind == AST_VALUE_EXPRESSION) {
//         return analyze_expression_type(value->data.expression, out_type);
//     } else if (value->kind == AST_VALUE_CALL) {
//         ASTCall* call = value->data.call;
//
//         if (call == NULL) {
//             return 99;
//         }
//
//         if (call->function_symbol == NULL) {
//             return 3;
//         }
//
//         if (call->function_symbol->sym_type != S_FUNC) {
//             return 3;
//         }
//
//         if (call->arg_count !=
//             call->function_symbol->function_data.params_count) {
//             return 5;
//         }
//         if (call->arg_count > 0 &&
//             (call->arguments == NULL ||
//              call->function_symbol->function_data.function_params == NULL)) {
//             return 99;
//         }
//
//         for (size_t i = 0; i < call->arg_count; ++i) {
//             DataType argument_type;
//             SymbolData* parameter =
//                 call->function_symbol->function_data.function_params[i];
//
//             if (parameter == NULL || call->arguments[i] == NULL) {
//                 return 99;
//             }
//
//             int result =
//                 analyze_expression_type(call->arguments[i], &argument_type);
//             if (result != 0) {
//                 return result;
//             }
//
//             if (parameter->data_type != T_ANY &&
//                 !types_compatible(parameter->data_type, argument_type)) {
//                 return 5;
//             }
//         }
//
//         *out_type = call->function_symbol->data_type;
//         return 0;
//     }
//
//     return 99;
// }

int analyze_body(const ASTBody* body, ASTFunction* current_function,
                 DataType* out_type) {
    if (body == NULL || current_function == NULL || out_type == NULL) {
        return 99;
    }

    int result = 0;

    switch (body->kind) {
        case AST_BODY_VALUE: {
            ASTValue* value = body->data.value;

            if (value == NULL) {
                return 99;
            }

            *out_type = type_check_value(value, &result);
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

        int result = analyze_statement(block->statements[i], current_function);
        if (result != 0) {
            return result;
        }
    }

    return 0;
}

//
// static bool is_numeric_type(DataType type) {
//     return type == T_INT || type == T_DOUBLE;
// }
//
//
// static bool is_equality_comparable_type(DataType type) {
//     return type == T_INT || type == T_DOUBLE || type == T_STRING ||
//            type == T_BOOL || type == T_UNIT;
// }
//
//
// static bool are_comparable_types(ASTOperator operator, DataType left,
//                                  DataType right) {
//     if (is_numeric_type(left) && is_numeric_type(right)) {
//         return true;
//     }
//
//     if (left != right) {
//         return false;
//     }
//
//     if (operator == AST_OP_EQUAL || operator == AST_OP_NOT_EQUAL) {
//         return is_equality_comparable_type(left);
//     }
//
//     return left == T_STRING;
// }

DataType type_check_expression(ASTExpression* expr, int* err);

struct TypeCheckOps {
    unsigned int ops_mask;
};

#define OP_BIT(op) (1u << (op))

#define NUMERIC_OPS_MASK                                                       \
    (OP_BIT(AST_OP_ADD) | OP_BIT(AST_OP_SUBTRACT) | OP_BIT(AST_OP_MULTIPLY) |  \
     OP_BIT(AST_OP_DIVIDE) | OP_BIT(AST_OP_LESS) | OP_BIT(AST_OP_LESS_EQUAL) | \
     OP_BIT(AST_OP_GREATER) | OP_BIT(AST_OP_GREATER_EQUAL) |                   \
     OP_BIT(AST_OP_EQUAL) | OP_BIT(AST_OP_NOT_EQUAL))

#define STRING_OPS_MASK                                                  \
    (OP_BIT(AST_OP_ADD) | OP_BIT(AST_OP_LESS) | OP_BIT(AST_OP_GREATER) | \
     OP_BIT(AST_OP_LESS_EQUAL) | OP_BIT(AST_OP_GREATER_EQUAL) |          \
     OP_BIT(AST_OP_EQUAL) | OP_BIT(AST_OP_NOT_EQUAL))

#define UNIT_OPS_MASK (OP_BIT(AST_OP_EQUAL) | OP_BIT(AST_OP_NOT_EQUAL))

static struct TypeCheckOps type_table[4][4] = {
    {
        {NUMERIC_OPS_MASK},  // INT INT
        {NUMERIC_OPS_MASK},  // INT DOUBLE
        {0},                 // INT STRING
        {0}                  // INT UNIT
    },
    {
        {NUMERIC_OPS_MASK},  // DOUBLE INT
        {NUMERIC_OPS_MASK},  // DOUBLE DOUBLE
        {0},                 // DOUBLE STRING
        {0}                  // DOUBEL UNIT
    },
    {
        {0},                // STRING INT
        {0},                // STRING DOUBLE
        {STRING_OPS_MASK},  // STRING STRING
        {0},                // STRING UNIT
    },
    {
        {0},              // UNIT INT
        {0},              // UNIT DOUBLE
        {0},              // UNIT STRING
        {UNIT_OPS_MASK},  // UNIT UNIT
    }};

bool is_binary_operation_valid(DataType lhs, DataType rhs, ASTOperator op) {
    return (type_table[lhs][rhs].ops_mask & OP_BIT(op)) != 0;
}

static DataType type_check_binary_expression(ASTExpression* expr, int* err) {
    assert(expr != NULL);
    assert(err != NULL);

    DataType lhs_type = type_check_expression(expr->data.binary.left, err);
    DataType rhs_type = type_check_expression(expr->data.binary.right, err);

    bool valid_type = is_binary_operation_valid(lhs_type, rhs_type,
                                                expr->data.binary.operator);
    if (valid_type == false) {
        fprintf(stderr, "Binary operation has invalid operand types\n");
        *err = 6;
        return T_ERROR;
    }

    *err = 0;
    // If one or the other is T_DOUBLE becuase types are valid
    // one can be T_INT, so promote it to T_DOUBLE
    // NOTE: maybe should add AST_IMPLICIT_CONVERT or something
    if (lhs_type == T_DOUBLE || rhs_type == T_DOUBLE) {
        return T_DOUBLE;
    }
    // If they are not numberic types, they have to be the same type
    // then i can return either
    return lhs_type;
}

static DataType type_check_unary_expression(ASTExpression* expr, int* err) {
    DataType value_data_type =
        type_check_expression(expr->data.unary.operand, err);
    switch (value_data_type) {
        case T_ANY:
        case T_INFERRED:
        case T_ERROR:
            fprintf(stderr, "Somehow unary got operand inferred or any?\n");
            *err = 99;
            return T_ERROR;
        case T_UNIT:
        case T_BOOL:
        case T_STRING:
            fprintf(stderr,
                    "Cannot perform unary operation on String or Bool or Unit "
                    "type\n");
            *err = 6;
            return T_ERROR;
        case T_INT:
        case T_DOUBLE:
            *err = 0;
            return value_data_type;
    }
}

DataType type_check_expression(ASTExpression* expr, int* err) {
    assert(expr != NULL);
    assert(err != NULL);

    switch (expr->type) {
        case AST_EXPR_UNIT:
            *err = 0;
            return T_UNIT;

        case AST_EXPR_INT:
            *err = 0;
            return T_INT;

        case AST_EXPR_DOUBLE:
            *err = 0;
            return T_DOUBLE;

        case AST_EXPR_STRING:
            *err = 0;
            return T_STRING;

        case AST_EXPR_ID:
            assert(expr->data.identifier->data_type != T_INFERRED &&
                   "Shouldnt be possible to use a name of a variable that has"
                   "yet to have its type inferred");
            *err = 0;
            return expr->data.identifier->data_type;

        case AST_EXPR_UNARY:
            return type_check_unary_expression(expr, err);
        case AST_EXPR_BINARY:
            return type_check_binary_expression(expr, err);
    }
}

static DataType type_check_call(ASTCall* call, int* err) {
    assert(call->function_symbol != NULL);

    SymbolData* symbol = call->function_symbol;
    if (symbol->function_data.params_count != call->arg_count) {
        *err = 5;
        return T_ERROR;
    }
    for (size_t i = 0; i < symbol->function_data.params_count; i++) {
        if (symbol->function_data.function_params[i]->data_type !=
            type_check_expression(call->arguments[i], err)) {
            fprintf(stderr, "Call argument has non matching type\n");
            *err = 5;
            return T_ERROR;
        }
    }
    *err = 0;
    // TODO: this code will most likely need change
    // when it comes to infering types, but not right now
    return symbol->data_type;
}

DataType type_check_value(ASTValue* value, int* err) {
    switch (value->kind) {
        case AST_VALUE_CALL:
            return type_check_call(value->data.call, err);
        case AST_VALUE_EXPRESSION:
            return type_check_expression(value->data.expression, err);
    }

    assert(0 && "unreachable");
}

// static int analyze_expression_type(const ASTExpression* expr,
//                                    DataType* out_type) {
//     if (expr == NULL || out_type == NULL) {
//         return 99;
//     }
//
//     switch (expr->type) {
//         case AST_EXPR_INT:
//             *out_type = T_INT;
//             return 0;
//
//         case AST_EXPR_DOUBLE:
//             *out_type = T_DOUBLE;
//             return 0;
//
//         case AST_EXPR_STRING:
//             *out_type = T_STRING;
//             return 0;
//
//         case AST_EXPR_UNIT:
//             *out_type = T_UNIT;
//             return 0;
//
//         case AST_EXPR_ID: {
//             if (expr->data.identifier == NULL) {
//                 return 3;
//             }
//
//             switch (expr->data.identifier->data_type) {
//                 case T_INT:
//                     *out_type = T_INT;
//                     return 0;
//                 case T_DOUBLE:
//                     *out_type = T_DOUBLE;
//                     return 0;
//                 case T_STRING:
//                     *out_type = T_STRING;
//                     return 0;
//                 case T_UNIT:
//                     *out_type = T_UNIT;
//                     return 0;
//                 case T_BOOL:
//                     *out_type = T_BOOL;
//                     return 0;
//                 case T_INFERRED:
//                 default:
//                     return 6;
//             }
//         }
//
//         case AST_EXPR_UNARY: {
//             int result =
//                 analyze_expression_type(expr->data.unary.operand, out_type);
//             if (result != 0) {
//                 return result;
//             }
//
//             switch (expr->data.unary.operator) {
//                 case AST_OP_SUBTRACT:
//                     if (*out_type != T_INT && *out_type != T_DOUBLE) {
//                         return 6;
//                     }
//                     break;
//
//                 case AST_OP_NEGATE:
//                     if (*out_type != T_BOOL) {
//                         return 6;
//                     }
//                     break;
//                 default:
//                     return 99;
//             }
//             return 0;
//         }
//
//         case AST_EXPR_BINARY: {
//             if (expr->data.binary.left == NULL ||
//                 expr->data.binary.right == NULL) {
//                 return 99;
//             }
//
//             DataType left;
//             int result = analyze_expression_type(expr->data.binary.left,
//             &left); if (result != 0) {
//                 return result;
//             }
//
//             DataType right;
//             result = analyze_expression_type(expr->data.binary.right,
//             &right); if (result != 0) {
//                 return result;
//             }
//
//             switch (expr->data.binary.operator) {
//                 case AST_OP_ADD:
//                 case AST_OP_SUBTRACT:
//                 case AST_OP_MULTIPLY:
//                 case AST_OP_DIVIDE:
//                     if (left == T_INT && right == T_INT) {
//                         *out_type = T_INT;
//                     } else if ((left == T_INT || left == T_DOUBLE) &&
//                                (right == T_INT || right == T_DOUBLE)) {
//                         *out_type = T_DOUBLE;
//                     } else {
//                         return 6;
//                     }
//                     break;
//
//                 case AST_OP_LESS:
//                 case AST_OP_LESS_EQUAL:
//                 case AST_OP_GREATER:
//                 case AST_OP_GREATER_EQUAL:
//                 case AST_OP_EQUAL:
//                 case AST_OP_NOT_EQUAL:
//                     if (are_comparable_types(expr->data.binary.operator,
//                     left,
//                                              right)) {
//                         *out_type = T_BOOL;
//                     } else {
//                         return 6;
//                     }
//                     return 0;
//
//                 default:
//                     return 99;
//             }
//             return 0;
//         }
//
//         default:
//             return 99;
//     }
// }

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
