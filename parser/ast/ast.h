/**
 * @file    ast.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 3.11.2026
 * @brief   Header file - AST data structures
 */

#ifndef AST_H
#define AST_H

#include <stddef.h>

typedef enum {
    AST_TYPE_INT,
    AST_TYPE_DOUBLE,
    AST_TYPE_STRING,
    AST_TYPE_UNIT,
} ASTType;

// function parameter

typedef struct {
    char *name;
    ASTType type;
} ASTParameter;

// expression node types

typedef enum {
    AST_EXPR_UNIT,
    AST_EXPR_INT,
    AST_EXPR_DOUBLE,
    AST_EXPR_STRING,
    AST_EXPR_ID,
    AST_EXPR_UNARY,
    AST_EXPR_BINARY,
} ASTExpressionType;

// supported operators

typedef enum {
    AST_OP_ADD,
    AST_OP_SUBTRACT,
    AST_OP_MULTIPLY,
    AST_OP_DIVIDE,

    AST_OP_LESS,
    AST_OP_LESS_EQUAL,
    AST_OP_GREATER,
    AST_OP_GREATER_EQUAL,
    AST_OP_EQUAL,
    AST_OP_NOT_EQUAL,

    AST_OP_NEGATE,
} ASTOperator;

typedef struct ast_expression {
    ASTExpressionType type;

    union {
        int int_value;
        double double_value;

        char *string_value;
        char *identifier;

        struct {
            ASTOperator operator;
            struct ast_expression *operand;
        } unary;

        struct {
            ASTOperator operator;
            struct ast_expression *left;
            struct ast_expression *right;
        } binary;
    } data;
} ASTExpression;

typedef struct {
    char *name;
    ASTExpression **arguments;
    size_t arg_count;
    size_t arg_capacity;
} ASTCall;

typedef enum {
    AST_VALUE_EXPRESSION,
    AST_VALUE_CALL
} ASTValueKind;

typedef struct {
    ASTValueKind kind;

    union {
        ASTExpression *expression;
        ASTCall *call;
    } data;
} ASTValue;

typedef struct ast_statement ASTStatement;
typedef struct ast_block ASTBlock;

typedef enum {
    AST_STMT_VARIABLE_DEF,
    AST_STMT_ASSIGNMENT,
    AST_STMT_RETURN,
    AST_STMT_VALUE,
    AST_STMT_IF,
    AST_STMT_WHILE
} ASTStatementKind;

struct ast_statement {
    ASTStatementKind kind;

    union {
        struct {
            char *name;

            // true -> var, false -> val
            bool is_mutable;
            bool has_declared_type;
            ASTType declared_type;

            ASTValue *initializer;
        } variable_def;

        struct {
            char *name;
            ASTValue *value;
        } assignment;

        struct {

            // null == only 'return'
            ASTValue *value;
        } return_stmt;

        struct {
            ASTValue *value;
        } value_stmt;

        struct {
            ASTExpression *condition;

            ASTBlock *then_branch;
            ASTBlock *else_branch;
        } if_stmt;

        struct {
            ASTExpression *condition;
            ASTBlock *body;
        } while_stmt;
    } data;
};

struct ast_block {
    ASTStatement **statements;
    size_t stmt_count;
    size_t stmt_capacity;
};

typedef enum {
    AST_BODY_VALUE,
    AST_BODY_BLOCK
} ASTBodyKind;

typedef struct {
    ASTBodyKind kind;

    union {
        ASTValue *value;
        ASTBlock *block;
    } data;
} ASTBody;

// function structure

typedef struct {
    char *name;

    bool is_main;

    ASTParameter *params;
    size_t param_count;

    bool has_return_type;
    ASTType return_type;

    ASTBody *body;
} ASTFunction;

// program root

typedef struct ast_program {
    ASTFunction *functions;
    size_t function_count;
} ASTProgram;

ASTProgram *ast_program_create (void);
int ast_program_append_function (ASTProgram *program, ASTFunction *function);
void ast_program_destroy (ASTProgram *program);

ASTExpression *ast_expression_create_unit (void);
ASTExpression *ast_expression_create_int (int value);
ASTExpression *ast_expression_create_double (double value);
ASTExpression *ast_expression_create_string (const char *value);
ASTExpression *ast_expression_create_id (const char *name);
ASTExpression *ast_expression_create_unary (ASTOperator op, ASTExpression *operand);
ASTExpression *ast_expression_create_binary (ASTOperator op, ASTExpression *left, ASTExpression *right);
void ast_expression_destroy (ASTExpression *expression);

void ast_function_init (ASTFunction *function);
void ast_function_clear (ASTFunction *function);

ASTCall *ast_call_create (const char *name);
int ast_call_append_arg (ASTCall *call, ASTExpression *argument);
void ast_call_destroy(ASTCall *call);

ASTValue *ast_value_create_expression (ASTExpression *expression);
ASTValue *ast_value_create_call (ASTCall *call);
void ast_value_destroy (ASTValue *value);

ASTStatement *ast_stmt_create (ASTStatementKind kind);
void ast_stmt_destroy (ASTStatement *statement);

ASTBlock *ast_block_create (void);
int ast_block_append_stmt (ASTBlock *block, ASTStatement *statement);
void ast_block_destroy (ASTBlock *block);

ASTBody *ast_body_create_value (ASTValue *value);
ASTBody *ast_body_create_block (ASTBlock *block);
void ast_body_destroy (ASTBody *body);

#endif
