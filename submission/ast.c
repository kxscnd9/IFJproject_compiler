/**
 * @file    ast.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 3.11.2026
 * @brief   AST node creation and destruction
 */

#include "ast.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

ASTProgram* ast_program_create(void) {
    ASTProgram* program = malloc(sizeof *program);

    if (program == NULL) {
        return NULL;
    }

    *program = (ASTProgram){0};

    return program;
}

ASTExpression* ast_expression_create_unit(void) {
    ASTExpression* expression = malloc(sizeof *expression);

    if (expression == NULL) {
        return NULL;
    }

    expression->type = AST_EXPR_UNIT;

    return expression;
}

ASTExpression* ast_expression_create_int(int value) {
    ASTExpression* expression = malloc(sizeof *expression);
    if (expression == NULL) {
        return NULL;
    }

    expression->type = AST_EXPR_INT;
    expression->data.int_value = value;

    return expression;
}

ASTExpression* ast_expression_create_double(double value) {
    ASTExpression* expression = malloc(sizeof *expression);
    if (expression == NULL) {
        return NULL;
    }

    expression->type = AST_EXPR_DOUBLE;
    expression->data.double_value = value;

    return expression;
}

static char* ast_copy_text(const char* text) {
    size_t length = strlen(text);

    char* copy = malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, text, length + 1);
    return copy;
}

static void* ast_reserve_space(void* items, size_t count, size_t* capacity,
                               size_t item_size) {
    if (count < *capacity) {
        return items;
    }

    size_t max_capacity = SIZE_MAX / item_size;

    if (count >= max_capacity) {
        return NULL;
    }

    size_t new_capacity;

    if (*capacity == 0) {
        new_capacity = max_capacity < 8 ? max_capacity : 8;
    } else if (*capacity > max_capacity / 2) {
        new_capacity = max_capacity;
    } else {
        new_capacity = *capacity * 2;
    }

    if (new_capacity <= count) {
        return NULL;
    }

    void* new_items = realloc(items, new_capacity * item_size);
    if (new_items == NULL) {
        return NULL;
    }

    *capacity = new_capacity;
    return new_items;
}

ASTExpression* ast_expression_create_string(const char* value) {
    ASTExpression* expression = malloc(sizeof *expression);
    if (expression == NULL) {
        return NULL;
    }

    char* copy = ast_copy_text(value);
    if (copy == NULL) {
        return NULL;
    }

    expression->type = AST_EXPR_STRING;
    expression->data.string_value = copy;

    return expression;
}

ASTExpression* ast_expression_create_id(SymbolData* symbol) {
    if (symbol == NULL) {
        return NULL;
    }

    ASTExpression* expression = malloc(sizeof *expression);
    if (expression == NULL) {
        return NULL;
    }

    expression->type = AST_EXPR_ID;
    expression->data.identifier = symbol;

    return expression;
}

ASTExpression* ast_expression_create_unary(ASTOperator op,
                                           ASTExpression* operand) {
    ASTExpression* expression = malloc(sizeof *expression);
    if (expression == NULL) {
        return NULL;
    }

    expression->type = AST_EXPR_UNARY;
    expression->data.unary.operator = op;
    expression->data.unary.operand = operand;

    return expression;
}

ASTExpression* ast_expression_create_binary(ASTOperator op, ASTExpression* left,
                                            ASTExpression* right) {
    ASTExpression* expression = malloc(sizeof *expression);
    if (expression == NULL) {
        return NULL;
    }

    expression->type = AST_EXPR_BINARY;
    expression->data.binary.operator = op;
    expression->data.binary.left = left;
    expression->data.binary.right = right;

    return expression;
}

void ast_function_init(ASTFunction* function) { *function = (ASTFunction){0}; }

void ast_expression_destroy(ASTExpression* expression) {
    if (expression == NULL) {
        return;
    }

    switch (expression->type) {
        case AST_EXPR_UNIT:
        case AST_EXPR_INT:
        case AST_EXPR_DOUBLE:
            break;

        case AST_EXPR_STRING:
            free(expression->data.string_value);
            break;

        case AST_EXPR_ID:
            break;

        case AST_EXPR_UNARY:
            ast_expression_destroy(expression->data.unary.operand);
            break;

        case AST_EXPR_BINARY:
            ast_expression_destroy(expression->data.binary.left);
            ast_expression_destroy(expression->data.binary.right);
            break;
    }

    free(expression);
}

void ast_function_clear(ASTFunction* function) {
    if (function == NULL) {
        return;
    }

    ast_body_destroy(function->body);
    free(function->params);
    if (function->scope != NULL) {
        st_destroy(function->scope);
    }

    ast_function_init(function);
}

void ast_program_destroy(ASTProgram* program) {
    if (program == NULL) {
        return;
    }

    for (size_t i = 0; i < program->function_count; i++) {
        ast_function_clear(&program->functions[i]);
    }

    free(program->functions);

    if (program->global_scope != NULL) {
        st_destroy(program->global_scope);
    }

    free(program);
}

ASTCall* ast_call_create(SymbolData* function_symbol, bool is_builtin) {
    if (function_symbol == NULL || function_symbol->sym_type != S_FUNC) {
        return NULL;
    }

    ASTCall* call = malloc(sizeof *call);
    if (call == NULL) {
        return NULL;
    }

    *call = (ASTCall){.function_symbol = function_symbol,
                      .is_builtin = is_builtin,
                      .arguments = NULL,
                      .arg_count = 0,
                      .arg_capacity = 0};

    return call;
}

int ast_call_append_arg(ASTCall* call, ASTExpression* argument) {
    ASTExpression** new_arguments =
        ast_reserve_space(call->arguments, call->arg_count, &call->arg_capacity,
                          sizeof *call->arguments);

    if (new_arguments == NULL) {
        return 99;
    }

    call->arguments = new_arguments;
    call->arguments[call->arg_count] = argument;
    call->arg_count++;

    return 0;
}

void ast_call_destroy(ASTCall* call) {
    if (call == NULL) {
        return;
    }

    for (size_t i = 0; i < call->arg_count; i++) {
        ast_expression_destroy(call->arguments[i]);
    }

    free(call->arguments);
    free(call);
}

ASTValue* ast_value_create_expression(ASTExpression* expression) {
    ASTValue* value = malloc(sizeof *value);
    if (value == NULL) {
        return NULL;
    }

    value->kind = AST_VALUE_EXPRESSION;
    value->data.expression = expression;

    return value;
}

ASTValue* ast_value_create_call(ASTCall* call) {
    ASTValue* value = malloc(sizeof *value);
    if (value == NULL) {
        return NULL;
    }

    value->kind = AST_VALUE_CALL;
    value->data.call = call;

    return value;
}

void ast_value_destroy(ASTValue* value) {
    if (value == NULL) {
        return;
    }

    switch (value->kind) {
        case AST_VALUE_EXPRESSION:
            ast_expression_destroy(value->data.expression);
            break;
        case AST_VALUE_CALL:
            ast_call_destroy(value->data.call);
            break;
    }

    free(value);
}

ASTStatement* ast_stmt_create(ASTStatementKind kind) {
    ASTStatement* statement = malloc(sizeof *statement);
    if (statement == NULL) {
        return NULL;
    }

    switch (kind) {
        case AST_STMT_VARIABLE_DEF:
            *statement = (ASTStatement){
                .kind = kind,
                .data.variable_def = {.symbol = (SymbolData*){0},
                                      .initializer = NULL},
            };
            break;

        case AST_STMT_ASSIGNMENT:
            *statement = (ASTStatement){
                .kind = kind,
                .data.assignment = {.target_symbol = (SymbolData*){0},
                                    .value = NULL},
            };
            break;

        case AST_STMT_RETURN:
            *statement = (ASTStatement){
                .kind = kind,
                .data.return_stmt = {.value = NULL},
            };
            break;

        case AST_STMT_VALUE:
            *statement = (ASTStatement){
                .kind = kind,
                .data.value_stmt =
                    {
                        .value = NULL,
                    },
            };
            break;

        case AST_STMT_IF:
            *statement = (ASTStatement){
                .kind = kind,
                .data.if_stmt = {.condition = NULL,
                                 .then_branch = NULL,
                                 .else_branch = NULL},
            };
            break;

        case AST_STMT_WHILE:
            *statement = (ASTStatement){
                .kind = kind,
                .data.while_stmt = {.condition = NULL, .body = NULL},
            };
            break;

        default:
            return NULL;
    }

    return statement;
}

void ast_stmt_destroy(ASTStatement* statement) {
    if (statement == NULL) {
        return;
    }

    switch (statement->kind) {
        case AST_STMT_VARIABLE_DEF:
            ast_value_destroy(statement->data.variable_def.initializer);
            break;

        case AST_STMT_ASSIGNMENT:
            ast_value_destroy(statement->data.assignment.value);
            break;

        case AST_STMT_RETURN:
            ast_value_destroy(statement->data.return_stmt.value);
            break;

        case AST_STMT_VALUE:
            ast_value_destroy(statement->data.value_stmt.value);
            break;

        case AST_STMT_IF:
            ast_expression_destroy(statement->data.if_stmt.condition);
            ast_block_destroy(statement->data.if_stmt.then_branch);
            ast_block_destroy(statement->data.if_stmt.else_branch);
            break;

        case AST_STMT_WHILE:
            ast_expression_destroy(statement->data.while_stmt.condition);
            ast_block_destroy(statement->data.while_stmt.body);
            break;
    }

    free(statement);
}

ASTBlock* ast_block_create(void) {
    ASTBlock* block = malloc(sizeof *block);
    if (block == NULL) {
        return NULL;
    }

    *block = (ASTBlock){0};

    return block;
}

int ast_block_append_stmt(ASTBlock* block, ASTStatement* statement) {
    ASTStatement** new_statements =
        ast_reserve_space(block->statements, block->stmt_count,
                          &block->stmt_capacity, sizeof *block->statements);
    if (new_statements == NULL) {
        return 99;
    }

    block->statements = new_statements;
    block->statements[block->stmt_count] = statement;
    block->stmt_count++;

    return 0;
}

void ast_block_destroy(ASTBlock* block) {
    if (block == NULL) {
        return;
    }

    for (size_t i = 0; i < block->stmt_count; i++) {
        ast_stmt_destroy(block->statements[i]);
    }

    free(block->statements);

    if (block->owns_scope && block->scope != NULL) {
        st_destroy(block->scope);
    }

    free(block);
}

ASTBody* ast_body_create_value(ASTValue* value) {
    ASTBody* body = malloc(sizeof *body);
    if (body == NULL) {
        return NULL;
    }

    body->kind = AST_BODY_VALUE;
    body->data.value = value;
    return body;
}

ASTBody* ast_body_create_block(ASTBlock* block) {
    ASTBody* body = malloc(sizeof *body);
    if (body == NULL) {
        return NULL;
    }

    body->kind = AST_BODY_BLOCK;
    body->data.block = block;

    return body;
}

void ast_body_destroy(ASTBody* body) {
    if (body == NULL) {
        return;
    }

    switch (body->kind) {
        case AST_BODY_VALUE:
            ast_value_destroy(body->data.value);
            break;

        case AST_BODY_BLOCK:
            ast_block_destroy(body->data.block);
            break;
    }

    free(body);
}

int ast_program_append_function(ASTProgram* program, ASTFunction* function) {
    if (function->symbol == NULL) {
        return 99;
    }

    for (size_t i = 0; i < program->function_count; i++) {
        if (program->functions[i].symbol == function->symbol) {
            return 4;
        }
    }

    if (program->function_count == SIZE_MAX) {
        return 99;
    }

    size_t new_count = program->function_count + 1;

    if (new_count > SIZE_MAX / sizeof *program->functions) {
        return 99;
    }

    ASTFunction* new_functions =
        realloc(program->functions, new_count * sizeof *program->functions);
    if (new_functions == NULL) {
        return 99;
    }

    program->functions = new_functions;
    program->functions[program->function_count] = *function;
    program->function_count++;

    ast_function_init(function);
    return 0;
}
