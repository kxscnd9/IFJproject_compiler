/**
 * @file    ast.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 3.11.2026
 * @brief   Header file - AST data structures
 */

#ifndef AST_H
#define AST_H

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

// function structure

typedef struct {
    char *name;

    bool is_main;

    ASTParameter *params;
    int param_count;

    bool has_return_type;
    ASTType return_type;

    ASTExpression *body;
} ASTFunction;

// program root

typedef struct ast_program {
    ASTFunction *functions;
    int function_count;
} ASTProgram;

ASTProgram *ast_program_create (void);
ASTExpression *ast_expression_create_unit (void);
ASTExpression *ast_expression_create_int (int value);
ASTExpression *ast_expression_create_double (double value);
ASTExpression *ast_expression_create_string (const char *value);
ASTExpression *ast_expression_create_id (const char *name);
ASTExpression *ast_expression_create_unary (ASTOperator op, ASTExpression *operand);
ASTExpression *ast_expression_create_binary (ASTOperator op, ASTExpression *left, ASTExpression *right);
void ast_program_destroy (ASTProgram *program);
void ast_function_init (ASTFunction *function);
void ast_function_clear (ASTFunction *function);
void ast_expression_destroy (ASTExpression *expression);


#endif