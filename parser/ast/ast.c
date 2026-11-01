/**
 * @file    ast.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 22.10.2026
 * @brief   AST node creation and destruction
 */

#include "ast.h"
#include <stdlib.h>

 ASTProgram *ast_program_create(void)
 {
    ASTProgram *program = malloc(sizeof *program);

    if (program == NULL) {
        return NULL;
    }

    program->functions = NULL;
    program->function_count = 0;

    return program;
 }

 ASTExpression *ast_expression_create_unit(void)
 {
    ASTExpression *expression = malloc(sizeof *expression);

    if (expression == NULL) {
        return NULL;
    }

    expression->type = AST_EXPR_UNIT;

    return expression;
 }

 void ast_function_init (ASTFunction *function)
 {
    function->name = NULL;

    function->is_main = false;

    function->params = NULL;
    function->param_count = 0;

    function->has_return_type = false;
    function->return_type = AST_TYPE_UNIT;

    function->body = NULL;
 }

 static void ast_expression_destroy(ASTExpression *expression)
 {
    free(expression);
 }

 void ast_function_clear(ASTFunction *function)
 {
    free(function->name);

    for (int i = 0; i < function->param_count; i++) {
        free(function->params[i].name);
    }

    free(function->params);

    ast_expression_destroy(function->body);
    ast_function_init(function);
 }

 void ast_program_destroy(ASTProgram *program)
 {
    if (program == NULL) {
        return;
    }

    for (int i = 0; i < program->function_count; i++) {
        ast_function_clear(&program->functions[i]);
    }

    free(program->functions);
    free(program);
 }