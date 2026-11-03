/**
 * @file    ast.c
 * @author  Petr Kolar <xkolarp00>
 * @date    Created : 20.10.2026
 *          Last modified : 3.11.2026
 * @brief   AST node creation and destruction
 */

#include "ast.h"
#include <stdlib.h>
#include <string.h>

ASTProgram *ast_program_create (void)
{
   ASTProgram *program = malloc(sizeof *program);

   if (program == NULL) {
       return NULL;
   }

   program->functions = NULL;
   program->function_count = 0;

   return program;
}

ASTExpression *ast_expression_create_unit (void)
{
   ASTExpression *expression = malloc(sizeof *expression);

   if (expression == NULL) {
       return NULL;
   }

   expression->type = AST_EXPR_UNIT;

   return expression;
}

ASTExpression *ast_expression_create_int (int value)
{
   ASTExpression *expression = malloc(sizeof *expression);
   if (expression == NULL) {
      return NULL;
   }

   expression->type = AST_EXPR_INT;
   expression->data.int_value = value;

   return expression;
}

ASTExpression *ast_expression_create_double (double value)
{
   ASTExpression *expression = malloc(sizeof *expression);
   if (expression == NULL) {
      return NULL;
   }

   expression->type = AST_EXPR_DOUBLE;
   expression->data.double_value = value;

   return expression;
}

static char *ast_copy_text (const char *text)
{
   size_t length = strlen(text);

   char *copy = malloc(length + 1);
   if (copy == NULL) {
      return NULL;
   }

   memcpy(copy, text, length + 1);
   return copy;
}

ASTExpression *ast_expression_create_string (const char *value)
{
   ASTExpression *expression = malloc(sizeof *expression);
   if (expression == NULL) {
      return NULL;
   }

   char *copy = ast_copy_text(value);
   if (copy == NULL) {
      free(expression);
      return NULL;
   }
   
   expression->type = AST_EXPR_STRING;
   expression->data.string_value = copy;

   return expression;
}

ASTExpression *ast_expression_create_id (const char *name)
{
   ASTExpression *expression = malloc(sizeof *expression);
   if (expression == NULL) {
      return NULL;
   }

   char *copy = ast_copy_text(name);
   if (copy == NULL) {
      free(expression);
      return NULL;
   }

   expression->type = AST_EXPR_ID;
   expression->data.identifier = copy;

   return expression;
}

ASTExpression *ast_expression_create_unary (ASTOperator op, ASTExpression *operand)
{
   ASTExpression *expression = malloc(sizeof *expression);
   if (expression == NULL) {
      return NULL;
   }

   expression->type = AST_EXPR_UNARY;
   expression->data.unary.operator = op;
   expression->data.unary.operand = operand;

   return expression;
}

ASTExpression *ast_expression_create_binary (ASTOperator op, ASTExpression *left, ASTExpression *right)
{
   ASTExpression *expression = malloc(sizeof *expression);
   if (expression == NULL) {
      return NULL;
   }

   expression->type = AST_EXPR_BINARY;
   expression->data.binary.operator = op;
   expression->data.binary.left = left;
   expression->data.binary.right = right;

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

void ast_expression_destroy (ASTExpression *expression)
{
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
         free(expression->data.identifier);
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

void ast_function_clear (ASTFunction *function)
{
   free(function->name);

   for (int i = 0; i < function->param_count; i++) {
       free(function->params[i].name);
   }

   free(function->params);

   ast_expression_destroy(function->body);
   ast_function_init(function);
}

void ast_program_destroy (ASTProgram *program)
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