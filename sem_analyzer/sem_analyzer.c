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

	DataType sem_type;
	ASTExpression *expression = NULL;
	ASTValue *value = NULL;

	switch (stmt->kind) {
		case AST_STMT_ASSIGNMENT:
			if (stmt->data.assignment.target_symbol == NULL ||
				stmt->data.assignment.target_symbol->sym_type != S_VAR) {
				return 6;
			}

			value = stmt->data.assignment.value;
			if (analyze_value(value, &sem_type) != 0) {
				return 6;
			}

			if (!types_compatible(
					stmt->data.assignment.target_symbol->data_type,
					sem_type
				)) {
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
			if (stmt->data.variable_def.symbol == NULL) {
				return 6;
			}

			value = stmt->data.variable_def.initializer;
			if (analyze_value(value, &sem_type) != 0) {
				return 6;
			}

			if (stmt->data.variable_def.symbol->data_type == T_INFERRED) {
				if (sem_type == T_UNKNOWN) {
					return 6;
				}

				stmt->data.variable_def.symbol->data_type =
					sem_type;
			} else if (!types_compatible(
					stmt->data.variable_def.symbol->data_type,
					sem_type
				)) {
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
			
			if (sem_type != T_BOOL) {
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
			
			if (sem_type != T_BOOL) {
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

static bool types_compatible(DataType expected, DataType actual)
{
	if (expected == T_UNKNOWN || actual == T_UNKNOWN ||
		expected == T_INFERRED || actual == T_INFERRED) {
		return false;
	}

	if (expected == actual) {
		return true;
	}

	return expected == T_DOUBLE && actual == T_INT;
}

int analyze_value(const ASTValue *value, DataType *out_type)
{
	if (value == NULL || out_type == NULL) {
		return 6;
	}

	if (value->kind == AST_VALUE_EXPRESSION) {
		return analyze_expression_type(value->data.expression, out_type);
	} else if (value->kind == AST_VALUE_CALL) {
		ASTCall *call = value->data.call;

		if (call == NULL || call->function_symbol == NULL ||
			call->function_symbol->sym_type != S_FUNC) {
			return 6;
		}

		if (call->arg_count != call->function_symbol->function_data.params_count) {
			return 6;
		}

		for (size_t i = 0; i < call->arg_count; ++i) {
			DataType argument_type;
			SymbolData *parameter = call->function_symbol
				->function_data.function_params[i];

			if (parameter == NULL || call->arguments[i] == NULL ||
				analyze_expression_type(call->arguments[i], &argument_type) != 0) {
				return 6;
			}

			if (parameter->data_type != T_ANY &&
				!types_compatible(
					parameter->data_type,
					argument_type
				)) {
				return 6;
			}
		}

		*out_type = call->function_symbol->data_type;
		return 0;
	}

	return 6;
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

					DataType sem_type;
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

static bool is_numeric_type(DataType type)
{
	return type == T_INT || type == T_DOUBLE;
}

static bool is_equality_comparable_type(DataType type)
{
	return type == T_INT || type == T_DOUBLE ||
	       type == T_STRING || type == T_BOOL || type == T_UNIT;
}

static bool are_comparable_types(
	ASTOperator operator,
	DataType left,
	DataType right
)
{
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

static int analyze_expression_type(const ASTExpression *expr, DataType *out_type)
{
	if (expr == NULL || out_type == NULL) {
		return 6;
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
				return 6;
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
					*out_type = T_UNKNOWN;
					return 6;
			}
		}

		case AST_EXPR_UNARY: {
			if (analyze_expression_type(expr->data.unary.operand, out_type) != 0) {
				return 6;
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
					return 6;
			}
			return 0;
		}

		case AST_EXPR_BINARY: {
			if (expr->data.binary.left == NULL || expr->data.binary.right == NULL) {
				return 6;
			}

			DataType left;
			if (analyze_expression_type(expr->data.binary.left, &left) != 0) {
				return 6;
			}

			DataType right;
			if (analyze_expression_type(expr->data.binary.right, &right) != 0) {
				return 6;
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
				if (are_comparable_types(
						expr->data.binary.operator,
						left,
						right
					)) {
						*out_type = T_BOOL;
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
