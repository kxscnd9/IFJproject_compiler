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

    parser_function(&lexer, &ast);

    IR ir = ast_function_to_ir(&ast->functions[0]);

    printf(".IFJcode26\n\n");
    generate_target_code(ir, stdout);
    printf("\n");

    return 0;
}
