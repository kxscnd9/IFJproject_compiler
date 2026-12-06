/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 14-11-2026
 */

#ifndef IR_H__
#define IR_H__

#include <stdint.h>

#include "ast.h"
#include "symtable.h"
#include "tac.h"

typedef struct InstructionArray {
    Instruction* instructions;
    size_t len;
    size_t cap;
} InstructionArray;

typedef struct LocalName {
    char* name;
    DataType type;
} LocalName;

typedef struct LocalNames {
    LocalName* names;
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

/**
 * Creates new IR for a given function specified by it's symbol
 * `function_symbol` with an IR context `ctx`
 *
 * @return IR newly creted IR
 * @return IR(0) on allocation failure
 */
IR ir_new(SymbolData* function_symbol, IR_Context* ctx);

/**
 * Converts `ast_function` to `ir`
 */
void ast_function_to_ir(ASTFunction* ast_function, IR* ir);

#endif  // IR_H__
