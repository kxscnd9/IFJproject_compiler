/**
 * @file    ast.h
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 22.10.2026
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

//parametr funkce

typedef struct {
    char *name;
    ASTType type;
} ASTParameter;

//typy vyrazu, doplnim

typedef enum {
    AST_EXPR_UNIT
} ASTExpressionType;

//vyraz - zatim tam neni nic extra, unit nepotrebuje nic dalsiho

typedef struct ast_expression {
    ASTExpressionType type;
} ASTExpression;

//definice funkce

typedef struct {
    char *name;

    bool is_main;

    ASTParameter *params;
    int param_count;

    bool has_return_type;
    ASTType return_type;

    ASTExpression *body;
} ASTFunction;

//koren celeho programu

typedef struct ast_program {
    ASTFunction *functions;
    int function_count;
} ASTProgram;

ASTProgram *ast_program_create(void);
ASTExpression *ast_expression_create_unit(void);
void ast_program_destroy (ASTProgram *program);
void ast_function_init (ASTFunction *function);
void ast_function_clear(ASTFunction *function);

#endif