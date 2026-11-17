/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 14-11-2026
 */

#ifndef IR_H__
#define IR_H__

#include <stdint.h>

#include "../symtable/symtable.h"
#include "../parser/ast/ast.h"
#include "tac.h"

typedef struct InstructionArray {
    Instruction* instructions;
    size_t len;
    size_t cap;
} InstructionArray;

InstructionArray instruction_array_new(size_t cap);
int instruction_array_append(InstructionArray* instructions, Instruction ist);
void instruction_array_destroy(InstructionArray* instructions);

typedef struct LocalNames {
    char** names;
    size_t len;
    size_t cap;
} LocalNames ;

LocalNames local_names_new(size_t cap);
int local_name_create(LocalNames* names, SymbolData* symbol);
void local_names_destroy(LocalNames* names);

typedef struct IR_Context {
    uint64_t temp_id;
    uint64_t label_id;
} IR_Context;

typedef struct IR {
    SymbolData* function_symbol;
    IR_Context ctx;

    LocalNames locals;
    InstructionArray instructions;
} IR;

IR ast_function_to_ir(ASTFunction* ast_function);

#endif//IR_H__
