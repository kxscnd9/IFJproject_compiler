#include "../parser/expression.h"

#include <stdio.h>


// ai generated testovaci program pro expression parser

static const char *binary_operator_name(ASTOperator operator) {
    switch (operator) {
        case AST_OP_ADD:
            return "+";

        case AST_OP_SUBTRACT:
            return "-";

        case AST_OP_MULTIPLY:
            return "*";

        case AST_OP_DIVIDE:
            return "/";

        case AST_OP_LESS:
            return "<";

        case AST_OP_LESS_EQUAL:
            return "<=";

        case AST_OP_GREATER:
            return ">";

        case AST_OP_GREATER_EQUAL:
            return ">=";

        case AST_OP_EQUAL:
            return "==";

        case AST_OP_NOT_EQUAL:
            return "!=";

        default:
            return "<unsupported-operator>";
    }
}

static void print_string(const char *value) {
    if (value == NULL) {
        printf("<null-string>");
        return;
    }

    putchar('"');

    for (const unsigned char *character =
             (const unsigned char *)value;
         *character != '\0';
         character++) {
        switch (*character) {
            case '\n':
                printf("\\n");
                break;

            case '\r':
                printf("\\r");
                break;

            case '\t':
                printf("\\t");
                break;

            case '\\':
                printf("\\\\");
                break;

            case '"':
                printf("\\\"");
                break;

            default:
                if (*character < 32 || *character == 127) {
                    printf("\\x%02X", (unsigned int)*character);
                } else {
                    putchar(*character);
                }

                break;
        }
    }

    putchar('"');
}

static void print_expression(const ASTExpression *expression) {
    if (expression == NULL) {
        printf("<null>");
        return;
    }

    switch (expression->type) {
        case AST_EXPR_UNIT:
            printf("()");
            break;

        case AST_EXPR_INT:
            printf("%d", expression->data.int_value);
            break;

        case AST_EXPR_DOUBLE:
            printf("double(%.17g)", expression->data.double_value);
            break;

        case AST_EXPR_STRING:
            print_string(expression->data.string_value);
            break;

        case AST_EXPR_ID:
            if (expression->data.identifier == NULL) {
                printf("id(<null>)");
            } else {
                printf("id(%s)", expression->data.identifier);
            }

            break;

        case AST_EXPR_UNARY:
            if (expression->data.unary.operator == AST_OP_NEGATE) {
                printf("(neg ");
            } else {
                printf("(<unsupported-unary-operator> ");
            }

            print_expression(expression->data.unary.operand);
            putchar(')');
            break;

        case AST_EXPR_BINARY:
            printf(
                "(%s ",
                binary_operator_name(expression->data.binary.operator)
            );

            print_expression(expression->data.binary.left);
            putchar(' ');
            print_expression(expression->data.binary.right);
            putchar(')');
            break;

        default:
            printf("<unsupported-node>");
            break;
    }
}

int main(void) {
    struct scanner scanner;
    init_scanner(&scanner, stdin);

    Parser parser = {
        .scanner = &scanner,
        .current = {
            .value = NULL,
            .length = 0,
            .token_capacity = 0,
            .indent_depth = 0,
            .type = TOKEN_ANY,
        },
    };

    parser_advance(&parser);

    ASTExpression *expression = NULL;

    int parse_result = expression_parse(&parser, &expression);

    printf("result: %d\n", parse_result);
    printf(
        "remaining: %s\n",
        token_type_to_string(parser.current.type)
    );

    printf("ast: ");
    print_expression(expression);
    putchar('\n');

    int exit_code = parse_result;

    if (parse_result == 0 && expression == NULL) {
        fprintf(
            stderr,
            "Test driver: parser succeeded but returned no AST.\n"
        );

        exit_code = 99;
    } else if (parse_result != 0 && expression != NULL) {
        fprintf(
            stderr,
            "Test driver: parser failed but returned an AST.\n"
        );

        exit_code = 99;
    }

    ast_expression_destroy(expression);
    free_token(&parser.current);

    return exit_code;
}