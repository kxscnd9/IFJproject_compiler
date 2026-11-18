#include "sem_analyzer.h"



int semantic_analyze(ASTProgram *program)
{
	if (program == NULL) {
		return 6;
	}
	
	for (size_t i = 0; i < program->function_count; ++i) {
		ASTFunction *function = &program->functions[i];
		if (function == NULL || function->body == NULL) {
			return 6;
		}
		
		ASTBody *body = function->body;
		if (analyze_body(body) != 0) {
			return 6;
		}
	}
	return 0;
}


int analyze_statement(const ASTStatement *stmt)
{
	if (stmt == NULL) {
		return 6;
	}

	SemType sem_type;
	ASTExpression *expression = NULL;
	ASTValue *value = NULL;

	switch (stmt->kind) {
		case AST_STMT_ASSIGNMENT:
			value = stmt->data.assignment.value;
			if (analyze_value(value, &sem_type) != 0) {
				return 6;
			}
			break;
		
		case AST_STMT_VALUE:
			value = stmt->data.value_stmt.value;
			if (analyze_value(value, &sem_type) != 0) {
				return 6;
			}
			break;

		case AST_STMT_VARIABLE_DEF:
			value = stmt->data.variable_def.initializer;
			if (analyze_value(value, &sem_type) != 0) {
				return 6;
			}
			break; 
		
		case AST_STMT_RETURN:
			value = stmt->data.return_stmt.value;
			if (value != NULL && analyze_value(value, &sem_type) != 0) {
				return 6;
			}
			break;
		
		case AST_STMT_IF: {
			expression = stmt->data.if_stmt.condition;
			if (analyze_expression_type(expression, &sem_type) != 0) {
				return 6;
			}
			
			if (sem_type != SEM_TYPE_BOOL) {
				return 6;
			}

		if (analyze_block(stmt->data.if_stmt.then_branch) != 0) {
			return 6;
		}

		if (stmt->data.if_stmt.else_branch != NULL &&
			analyze_block(stmt->data.if_stmt.else_branch) != 0) {
			return 6;
		}
			break;
		}
		
		case AST_STMT_WHILE: {
			expression = stmt->data.while_stmt.condition;
			if (analyze_expression_type(expression, &sem_type) != 0) {
				return 6;
			}
			
			if (sem_type != SEM_TYPE_BOOL) {
				return 6;
			}
			
			if (analyze_block(stmt->data.while_stmt.body) != 0) {
				return 6;
			}
			break;
		}

		
		default:
			return 6;

	}

	return 0;
}

int analyze_value(const ASTValue *value, SemType *out_type)
{
	if (value == NULL){
		return 6;
	}

	if (value->kind == AST_VALUE_EXPRESSION)
	{
		ASTExpression *expression = value->data.expression;
	
		if (analyze_expression_type(expression, out_type) != 0) {
					return 6;
		}

	}
	else if (value->kind == AST_VALUE_CALL)
	{
		
	}
	return 0;
}

int analyze_body(const ASTBody *body)
{
	if (body == NULL) {
		return 6;
	}

	switch (body->kind) {
				case AST_BODY_VALUE: {
					ASTValue *value = body->data.value;
					
					if (value == NULL) {
						return 6;
					}

					SemType sem_type;
					if (analyze_value(value, &sem_type) != 0) {
						return 6;
					}
					break;
				}
				case AST_BODY_BLOCK: {
					ASTBlock *block = body->data.block;
					
					if (block == NULL) {
						return 6;
					}

					if (analyze_block(block) != 0) {
						return 6;
					}
					
					break;
				}
			default:
				return 6;

		}

	return 0;
}

int analyze_block(const ASTBlock *block)
{
	if (block == NULL) {
		return 6;
	}

	for (size_t i = 0; i < block->stmt_count; ++i) {
		if (block->statements[i] == NULL ||
			analyze_statement(block->statements[i]) != 0) {
			return 6;
		}
	}

	return 0;
}

static int analyze_expression_type(const ASTExpression *expr, SemType *out_type)
{
	if (expr == NULL || out_type == NULL) {
		return 6;
	}

	switch (expr->type) {
		case AST_EXPR_INT:
			*out_type = SEM_TYPE_INT;
			return 0;
		
		case AST_EXPR_DOUBLE:
			*out_type = SEM_TYPE_DOUBLE;
			return 0;

		case AST_EXPR_STRING:
			*out_type = SEM_TYPE_STRING;
			return 0;

		case AST_EXPR_UNIT:
			*out_type = SEM_TYPE_UNIT;
			return 0;

		case AST_EXPR_ID: {
			if (expr->data.identifier == NULL) {
				return 6;
			}

			switch (expr->data.identifier->data_type) {
				case T_INT:
					*out_type = SEM_TYPE_INT;
					return 0;
				case T_DOUBLE:
					*out_type = SEM_TYPE_DOUBLE;
					return 0;
				case T_STRING:
					*out_type = SEM_TYPE_STRING;
					return 0;
				case T_UNIT:
					*out_type = SEM_TYPE_UNIT;
					return 0;
				case T_INFERRED:
				default:
					*out_type = SEM_TYPE_UNKNOWN;
					return 6;
			}
		}

		case AST_EXPR_UNARY: {
			if (analyze_expression_type(expr->data.unary.operand, out_type) != 0) {
				return 6;
			}

			switch (expr->data.unary.operator) {
				case AST_OP_SUBTRACT:
					if (*out_type != SEM_TYPE_INT && *out_type != SEM_TYPE_DOUBLE) {
						return 6;
					}
					break;

				case AST_OP_NEGATE:
					if (*out_type != SEM_TYPE_BOOL) {
						return 6;
					}
					break;
				default:
					return 6;
			}
			return 0;
		}

		case AST_EXPR_BINARY: {
			if (expr->data.binary.left == NULL || expr->data.binary.right == NULL) {
				return 6;
			}

			SemType left;
			if (analyze_expression_type(expr->data.binary.left, &left) != 0) {
				return 6;
			}

			SemType right;
			if (analyze_expression_type(expr->data.binary.right, &right) != 0) {
				return 6;
			}

			switch (expr->data.binary.operator) {
				case AST_OP_ADD:
				case AST_OP_SUBTRACT:
				case AST_OP_MULTIPLY:
				case AST_OP_DIVIDE:
					if (left == SEM_TYPE_INT && right == SEM_TYPE_INT) {
						*out_type = SEM_TYPE_INT;
					} else if ((left == SEM_TYPE_INT || left == SEM_TYPE_DOUBLE) &&
							   (right == SEM_TYPE_INT || right == SEM_TYPE_DOUBLE)) {
						*out_type = SEM_TYPE_DOUBLE;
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
					if ((left == SEM_TYPE_INT || left == SEM_TYPE_DOUBLE) &&
						(right == SEM_TYPE_INT || right == SEM_TYPE_DOUBLE)) {
						*out_type = SEM_TYPE_BOOL;
					} else {
						return 6;
					}
					return 0;

				default:
					return 6;
			}
			return 0;
		}

		default:
			return 6;
	}
}
