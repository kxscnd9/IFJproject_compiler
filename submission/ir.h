/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 14-11-2026
 */

#ifndef IR_H__
#define IR_H__

#include <stdint.h>

#include "../parser/ast/ast.h"
#include "../symtable/symtable.h"
#include "tac.h"

typedef struct InstructionArray {
    Instruction* instructions;
    size_t len;
    size_t cap;
} InstructionArray;

typedef struct LocalNames {
    char** names;
    size_t len;
    size_t cap;
} LocalNames;

typedef struct IR_Context {
    uint64_t temp_id;
    uint64_t label_id;
} IR_Context;

void reset_temporary_count(IR_Context* ctx);

typedef struct IR {
    SymbolData* function_symbol;
    IR_Context* ctx;

    LocalNames locals;
    InstructionArray instructions;
} IR;

IR ir_new(SymbolData* function_symbol, IR_Context* ctx);
void ast_function_to_ir(ASTFunction* ast_function, IR* ir);

#endif  // IR_H__
