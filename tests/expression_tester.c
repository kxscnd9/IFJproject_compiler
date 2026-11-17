// AI-generated test driver for the expression parser.

#include "../parser/expression.h"

#include <stdio.h>

static const char *binary_operator_name(ASTOperator op)
{
    switch (op) {
        case AST_OP_ADD:           return "+";
        case AST_OP_SUBTRACT:      return "-";
        case AST_OP_MULTIPLY:      return "*";
        case AST_OP_DIVIDE:        return "/";
        case AST_OP_LESS:          return "<";
        case AST_OP_LESS_EQUAL:    return "<=";
        case AST_OP_GREATER:       return ">";
        case AST_OP_GREATER_EQUAL: return ">=";
        case AST_OP_EQUAL:         return "==";
        case AST_OP_NOT_EQUAL:     return "!=";
        default:                  return NULL;
    }
}

/*
 * This tester creates exactly one scope.
 * Every identifier in a successful expression must refer to it.
 */
static bool valid_expression(
    const ASTExpression *expression,
    SymTable *scope
)
{
    if (expression == NULL) {
        return false;
    }

    switch (expression->type) {
        case AST_EXPR_UNIT:
        case AST_EXPR_INT:
        case AST_EXPR_DOUBLE:
            return true;

        case AST_EXPR_STRING:
            return expression->data.string_value != NULL;

        case AST_EXPR_ID: {
            ASTSymbolRef reference = expression->data.identifier;

            if (reference.symbol == NULL ||
                reference.declaring_scope != scope ||
                reference.symbol->key == NULL) {
                return false;
            }

            SymbolType kind = reference.symbol->sym_type;

            if (kind != S_VAR && kind != S_VAL && kind != S_PARAM) {
                return false;
            }

            return st_search(scope, reference.symbol->key) ==
                   reference.symbol;
        }

        case AST_EXPR_UNARY:
            return expression->data.unary.operator == AST_OP_NEGATE &&
                   valid_expression(
                       expression->data.unary.operand,
                       scope
                   );

        case AST_EXPR_BINARY:
            return binary_operator_name(
                       expression->data.binary.operator
                   ) != NULL &&
                   valid_expression(
                       expression->data.binary.left,
                       scope
                   ) &&
                   valid_expression(
                       expression->data.binary.right,
                       scope
                   );

        default:
            return false;
    }
}

static void print_string(const char *value)
{
    putchar('"');

    for (const unsigned char *p = (const unsigned char *)value;
         *p != '\0';
         ++p) {
        switch (*p) {
            case '\n':
                fputs("\\n", stdout);
                break;

            case '\r':
                fputs("\\r", stdout);
                break;

            case '\t':
                fputs("\\t", stdout);
                break;

            case '\\':
                fputs("\\\\", stdout);
                break;

            case '"':
                fputs("\\\"", stdout);
                break;

            default:
                if (*p < 32 || *p == 127) {
                    printf("\\x%02X", (unsigned int)*p);
                } else {
                    putchar(*p);
                }
                break;
        }
    }

    putchar('"');
}

/* Called only after the AST has passed valid_expression(). */
static void print_expression(const ASTExpression *expression)
{
    switch (expression->type) {
        case AST_EXPR_UNIT:
            fputs("()", stdout);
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
            printf("id(%s)", expression->data.identifier.symbol->key);
            break;

        case AST_EXPR_UNARY:
            fputs("(neg ", stdout);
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
    }
}

/*
 * Fixed declarations for the existing expression test suite.
 * Unknown identifiers are not automatically declared.
 */
static int prepare_symbols(ScopeTable *scopes)
{
    static const char *const names[] = {
        "value",
        "other",
        "a",
        "b"
    };

    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
        if (scope_table_insert(scopes, names[i], S_VAR, T_INT) != 0) {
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
        fprintf(stderr, "Test driver: cannot create symbol table.\n");
        return 99;
    }

    int result = prepare_symbols(&scopes);

    if (result != 0) {
        st_destroy(scopes.stack);
        return result;
    }

    struct scanner scanner;
    init_scanner(&scanner, stdin);

    /*
     * parser_init() is private to parser.c, so initialize the public
     * Parser structure here. Unspecified fields are zero-initialized.
     * TOKEN_ANY tells parser_advance() this is the first token.
     */
    Parser parser = {
        .scanner = &scanner,
        .current = {
            .type = TOKEN_ANY
        },
        .scopes = &scopes,
        .line_indent = 0,
        .at_line_start = true
    };

    parser_advance(&parser);

    ASTExpression *expression = NULL;
    result = expression_parse(&parser, &expression);

    if (result == 0) {
        if (!valid_expression(expression, scopes.stack)) {
            fprintf(
                stderr,
                "Test driver: invalid AST or symbol reference.\n"
            );
            result = 99;
        }
    } else if (expression != NULL) {
        fprintf(
            stderr,
            "Test driver: parser failed but returned an AST.\n"
        );
        result = 99;
    }

    /*
     * Keep stdout compatible with expression_parser_test.sh.
     * Diagnostic messages belong on stderr.
     */
    printf("result: %d\n", result);
    printf(
        "remaining: %s\n",
        token_type_to_string(parser.current.type)
    );

    fputs("ast: ", stdout);

    if (result == 0) {
        print_expression(expression);
    } else {
        fputs("<null>", stdout);
    }

    putchar('\n');

    /*
     * AST identifiers borrow symbols from the table.
     * Destroy the AST before destroying its symbols.
     */
    ast_expression_destroy(expression);
    free_token(&parser.current);
    st_destroy(scopes.stack);

    return result;
}