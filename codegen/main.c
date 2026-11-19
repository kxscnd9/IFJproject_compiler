/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 16-11-2026
 */

#include <stdlib.h>

#include "../parser/parser.h"
#include "ir.h"
#include "codegen.h"

void print_ir(IR ir) {
    for (size_t i = 0; i < ir.instructions.len; i++) {
        instruction_print(ir.instructions.instructions[i]);
    }
}

int main(int argc, char** argv) {
    struct scanner lexer = {0};
    init_scanner(&lexer, stdin);

    ASTProgram* ast = 0;

    int ok = parser_function(&lexer, &ast);
    if (ok != 0) {
        fprintf(stderr, "Failed to parse\n");
        return ok;
    }

    IR_Context ctx = {0};
    IR fun_ir = ir_new(ast->functions[0].symbol, &ctx);
    ast_function_to_ir(&ast->functions[0], &fun_ir);

    // print_ir(fun_ir);
    // printf("\n");

    printf(".IFJcode26\n");
    printf("JUMP $f\n\n");
    // printf("CREATEFRAME\n");

    generate_builtins(stdout);

    generate_target_code(fun_ir, stdout);
    printf("\n");

    return 0;
}
