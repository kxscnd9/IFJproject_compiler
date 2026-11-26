/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 25-11-2026
 */

#include <assert.h>
#include <stdio.h>

#include "ast.h"
#include "symtable.h"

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
        fprintf(stderr, "Main cant have any params\n");
        return 5;
    }

    if (main_function.symbol->data_type != T_UNIT) {
        return 6;
    }

    return 0;
}

static bool is_same_type(DataType dest, DataType expr) {
    assert(dest != T_INFERRED);
    assert(expr != T_INFERRED);

    return dest == expr;
}

static bool can_implicit_convert(DataType dest, DataType expr) {
    return dest == T_DOUBLE && expr == T_INT;
}

static DataType type_check_expression(ASTExpression* expr, int* err);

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

enum table_type { TT_INT = 0, TT_DOUBLE, TT_STRING, TT_UNIT };

static enum table_type data_type_to_table_type(DataType type) {
    assert(type == T_INT || type == T_DOUBLE || type == T_STRING ||
           type == T_UNIT);

    switch (type) {
        case T_INT:
            return TT_INT;
        case T_DOUBLE:
            return TT_DOUBLE;
        case T_STRING:
            return TT_STRING;
        case T_UNIT:
            return TT_UNIT;
        default:
            fprintf(stderr, "Invalid type in type talbe\n");
            exit(99);
    }
}

bool is_binary_operation_valid(enum table_type lhs, enum table_type rhs,
                               ASTOperator op) {
    return (type_table[lhs][rhs].ops_mask & OP_BIT(op)) != 0;
}

static DataType type_check_binary_expression(ASTExpression* expr, int* err) {
    assert(expr != NULL);
    assert(err != NULL);

    DataType lhs_type = type_check_expression(expr->data.binary.left, err);
    DataType rhs_type = type_check_expression(expr->data.binary.right, err);

    bool valid_type = is_binary_operation_valid(
        data_type_to_table_type(lhs_type), data_type_to_table_type(rhs_type),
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
    // Get rid of warning
    fprintf(stderr, "%s: Unreachable\n", __func__);
    *err = 99;
    return T_ERROR;
}

static DataType type_check_expression(ASTExpression* expr, int* err) {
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
            *err = 0;
            return expr->data.identifier->data_type;

        case AST_EXPR_UNARY:
            return type_check_unary_expression(expr, err);
        case AST_EXPR_BINARY:
            return type_check_binary_expression(expr, err);
    }

    // Get rid of gcc warnings
    fprintf(stderr, "%s: Unreachable\n", __func__);
    *err = 99;
    return T_ERROR;
}

static DataType type_check_call(ASTCall* call, int* err) {
    assert(call->function_symbol != NULL);

    SymbolData* symbol = call->function_symbol;
    if (symbol->function_data.params_count != call->arg_count) {
        *err = 5;
        return T_ERROR;
    }
    for (size_t i = 0; i < symbol->function_data.params_count; i++) {
        // builtin functions have T_ANY, but user defined ones, cant have it
        if (symbol->function_data.function_params[i]->data_type == T_ANY) {
            continue;
        }
        if (symbol->function_data.function_params[i]->data_type !=
            type_check_expression(call->arguments[i], err)) {
            fprintf(stderr, "Call argument has non matching type\n");
            *err = 5;
            return T_ERROR;
        }
    }
    *err = 0;
    return symbol->data_type;
}

static DataType type_check_value(ASTValue* value, int* err) {
    switch (value->kind) {
        case AST_VALUE_CALL:
            return type_check_call(value->data.call, err);
        case AST_VALUE_EXPRESSION:
            return type_check_expression(value->data.expression, err);
    }

    assert(0 && "unreachable");
}

int type_check_block(ASTBlock* block);

int type_check_variable_def(ASTStatement* var_def) {
    int ok = 0;
    DataType init_type =
        type_check_value(var_def->data.variable_def.initializer, &ok);
    if (ok != 0) {
        return ok;
    }
    DataType var_def_type = var_def->data.variable_def.symbol->data_type;
    if (var_def_type == T_INFERRED) {
        var_def->data.variable_def.symbol->data_type = init_type;
        return 0;
    }
    if (can_implicit_convert(var_def_type, init_type)) {
        return 0;
    }
    if (!is_same_type(var_def_type, init_type)) {
        fprintf(stderr, "Cannot initialize variable of type %d with type %d\n",
                var_def_type, init_type);
        return 6;
    }
    return 0;
}

int type_check_assignment(ASTStatement* assign) {
    int ok = 0;
    DataType expr_type = type_check_value(assign->data.assignment.value, &ok);
    if (ok != 0) {
        fprintf(stderr, "Typecheck error with rhs of asssingment\n");
        return 6;
    }
    // The only implicit conversion
    if (assign->data.assignment.target_symbol->data_type == T_DOUBLE &&
        expr_type == T_INT) {
        return 0;
    }
    if (assign->data.assignment.target_symbol->data_type != expr_type) {
        return 6;
    }
    return ok;
}

int type_check_return(ASTStatement* return_stmt) {
    int ok = 0;
    if (return_stmt->data.return_stmt.value != 0) {
        DataType expr_type =
            type_check_value(return_stmt->data.return_stmt.value, &ok);
    }
    return ok;
}

int type_check_if(ASTStatement* if_stmt) {
    int ok = 0;
    DataType cond_type =
        type_check_expression(if_stmt->data.if_stmt.condition, &ok);
    if (ok != 0 || cond_type != T_BOOL) {
        return ok;
    }

    ok = type_check_block(if_stmt->data.if_stmt.then_branch);
    if (ok != 0) {
        return ok;
    }
    ok = type_check_block(if_stmt->data.if_stmt.else_branch);
    return ok;
}

int type_check_while(ASTStatement* while_stmt) {
    int ok = 0;
    DataType cond_type =
        type_check_expression(while_stmt->data.while_stmt.condition, &ok);
    if (ok != 0 || cond_type != T_BOOL) {
        return ok;
    }

    ok = type_check_block(while_stmt->data.while_stmt.body);
    return ok;
}

int type_check_statement(ASTStatement* statement) {
    switch (statement->kind) {
        case AST_STMT_VARIABLE_DEF:
            return type_check_variable_def(statement);
        case AST_STMT_ASSIGNMENT:
            return type_check_assignment(statement);
        case AST_STMT_RETURN:
            return type_check_return(statement);
        case AST_STMT_VALUE: {
            int ok = 0;
            type_check_value(statement->data.value_stmt.value, &ok);
            return ok;
        } break;
        case AST_STMT_IF:
            return type_check_if(statement);
        case AST_STMT_WHILE:
            return type_check_while(statement);
    }

    fprintf(stderr, "Unreachable\n");
    return 99;
}

int type_check_block(ASTBlock* block) {
    for (size_t i = 0; i < block->stmt_count; i++) {
        int result = type_check_statement(block->statements[i]);
        if (result != 0) {
            return result;
        }
    }

    return 0;
}

int type_check_function(ASTFunction* function) {
    ifj_assert(function->body->kind != AST_BODY_VALUE &&
               "This should not be possible after changes to parser");

    ASTBlock* function_body = function->body->data.block;
    for (size_t i = 0; i < function_body->stmt_count; i++) {
        int result = type_check_statement(function_body->statements[i]);
        if (result != 0) {
            return result;
        }
    }

    return 0;
}

int type_check_program(ASTProgram* ast) {
    for (size_t i = 0; i < ast->function_count; i++) {
        int result = type_check_function(&ast->functions[i]);
        if (result != 0) {
            return result;
        }
    }
    return 0;
}
