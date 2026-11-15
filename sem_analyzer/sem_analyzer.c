#include "sem_analyzer.h"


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
			if (expr->data.identifier.symbol == NULL) {
				return 6;
			}

			switch (expr->data.identifier.symbol->data_type) {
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