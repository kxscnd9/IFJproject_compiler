// ai generated tester na expressionparser

#include "../parser/expression.h"

#include <stdio.h>

static const char *binary_operator_name(ASTOperator op)
{
    switch (op) {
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

static void print_string(const char *value)
{
    if (value == NULL) {
        printf("<null-string>");
        return;
    }

    putchar('"');

    for (
        const unsigned char *character =
            (const unsigned char *)value;
        *character != '\0';
        character++
    ) {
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

static void print_expression(const ASTExpression *expression)
{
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

        case AST_EXPR_ID: {
            const SymbolData *symbol =
                expression->data.identifier.symbol;

            if (symbol == NULL || symbol->key == NULL) {
                printf("id(<null>)");
            } else {
                printf("id(%s)", symbol->key);
            }

            break;
        }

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
                binary_operator_name(
                    expression->data.binary.operator
                )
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

/*
 * Prepare declarations used by the existing test script.
 * This is test setup, not automatic declaration of unknown names
 * in the compiler.
 */
static int prepare_symbols(ScopeTable *scopes)
{
    static const char *const names[] = {
        "value",
        "other",
        "a",
        "b"
    };

    size_t count = sizeof names / sizeof names[0];

    for (size_t i = 0; i < count; i++) {
        int result = scope_table_insert(
            scopes,
            names[i],
            S_VAR,
            T_INT
        );

        if (result != 0) {
            fprintf(
                stderr,
                "Test driver: cannot declare fixture symbol '%s'.\n",
                names[i]
            );

            return 99;
        }
    }

    return 0;
}

int main(void)
{
    ScopeTable scopes = scope_table_create();

    if (scopes.stack == NULL) {
        fprintf(
            stderr,
            "Test driver: cannot create the symbol table.\n"
        );

        return 99;
    }

    int setup_result = prepare_symbols(&scopes);

    if (setup_result != 0) {
        st_destroy(scopes.stack);
        return setup_result;
    }

    struct scanner scanner;
    init_scanner(&scanner, stdin);

    Parser parser = {
        .scanner = &scanner,
        .current = {
            .value = NULL,
            .length = 0,
            .token_capacity = 0,
            .indent_depth = 0,
            .type = TOKEN_ANY
        },
        .scopes = &scopes
    };

    parser_advance(&parser);

    ASTExpression *expression = NULL;

    int parse_result = expression_parse(
        &parser,
        &expression
    );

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

    /*
     * AST identifiers borrow symbols from the table.
     * Destroy the AST before destroying the table.
     *
     * This fixture creates exactly one scope and never enters
     * a nested scope, so destroying scopes.stack is sufficient.
     */
    ast_expression_destroy(expression);
    free_token(&parser.current);
    st_destroy(scopes.stack);

    return exit_code;
}