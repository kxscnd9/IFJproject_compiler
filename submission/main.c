/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 16-11-2026
 */

#include <stdlib.h>

#include "ast.h"
#include "codegen.h"
#include "ir.h"
#include "parser.h"
#include "semantic_analysis.h"

const char* get_main_function_name(ASTProgram* ast) {
    for (size_t i = 0; i < ast->function_count; i++) {
        if (ast->functions[i].is_main) {
            return ast->functions[i].symbol->key;
        }
    }
    return NULL;
}

int main() {
    struct scanner lexer = {0};
    init_scanner(&lexer, stdin);

    ASTProgram* ast = 0;

    int ok = parser_function(&lexer, &ast);
    if (ok != 0) {
        fprintf(stderr, "Failed to parse\n");
        return ok;
    }

    ok = semantic_main_function_pass(ast);
    if (ok != 0) {
        fprintf(stderr,
                "Semantic analysis failure in function @main error code %d\n",
                ok);
        return ok;
    }

    ok = type_check_program(ast);
    if (ok != 0) {
        fprintf(stderr, "Semantic analysis failure exiting with %d\n", ok);
        return ok;
    }

    IR_Context ctx = {0};

    printf(".IFJcode26\n");

    const char* main_fun_name = get_main_function_name(ast);
    if (main_fun_name == NULL) {
        fprintf(stderr, "No function marked with @main specifier\n");
        return 3;
    }

    printf("JUMP $%s\n\n", main_fun_name);

    generate_builtins();

    for (size_t i = 0; i < ast->function_count; i++) {
        IR fun_ir = ir_new(ast->functions[i].symbol, &ctx);
        ast_function_to_ir(&ast->functions[i], &fun_ir);
        generate_target_code(fun_ir);
        printf("\n");

        reset_temporary_count(&ctx);
    }
    printf("\n");

    return 0;
}
