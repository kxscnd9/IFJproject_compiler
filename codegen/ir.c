/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 14-11-2026
 */

#include <complex.h>
#include <stdlib.h>
#include <stdio.h>

#include "ir.h"
#include "../parser/ast/ast.h"

#define debug_println(msg) \
    fprintf(stderr, "%s %s\n", __func__, (msg));

#define INIT_INSTRUCTIONS_CAP 64

IR ir_new(SymbolData* function_symbol)
{
    IR res = {0};
    // Zero out the counters
    res.ctx = (IR_Context){0};
    res.instructions = malloc(INIT_INSTRUCTIONS_CAP * sizeof(Instruction));
    if (res.instructions == NULL) {
        debug_println("Allocation of IR memory failed, exiting with 99");
        exit(99);
    }
    res.len = 0;
    res.cap = INIT_INSTRUCTIONS_CAP;

    return res;
}

static int ir_maybe_realloc(IR* ir)
{
    if (ir->len < ir->cap) {
        return 0;
    }
    size_t new_cap = ir->cap * 2;
    Instruction* tmp = realloc(ir->instructions, new_cap * sizeof(Instruction));
    if (tmp == NULL) {
        return -1;
    }

    ir->instructions = tmp;
    ir->cap = new_cap;

    return 0;
}

void ir_add_instruction(IR* ir, Instruction ist)
{
    int ok = ir_maybe_realloc(ir);
    if (ok == -1) {
        debug_println("Allocation of IR memory failed, exiting with 99");
        exit(99);
    }
    ir->instructions[ir->len++] = ist;
}

uint64_t new_label(IR_Context* ctx)
{
    return ctx->label_id++;
}

uint64_t new_temp(IR_Context* ctx)
{
    return ctx->temp_id++;
}

Address address_name(SymbolData* name_symbol)
{
    return (Address){ .kind = Addr_Name, .as.name = name_symbol };
}

Address address_int_constant(int32_t int_constant)
{
    return (Address){
        .kind = Addr_Constant,
        {
            .constant.kind = Constant_Int,
            .constant.as.Int = int_constant
        }
    };
}

Address address_double_constant(double double_constant)
{
    return (Address){
        .kind = Addr_Constant,
        {
            .constant.kind = Constant_Double,
            .constant.as.Double = double_constant
        }
    };
}

Address address_string_constant(char* string_constant)
{
    return (Address){
        .kind = Addr_Constant,
        {
            .constant.kind = Constant_String,
            .constant.as.String = string_constant
        }
    };
}

Address address_unit_constant()
{
    return (Address){
        .kind = Addr_Constant,
        {
            .constant.kind = Constant_Unit
        }
    };
}

Address address_temp(IR_Context* ctx)
{
    return (Address){ .kind = Addr_Temp, .as.temp = new_temp(ctx) };
}

Address address_label(IR_Context* ctx)
{
    return (Address){ .kind = Addr_Label, .as.label = new_label(ctx) };
}

Instruction instruction_binary(Address result, BinaryOperation op, Address arg1, Address arg2)
{
    return (Instruction){
        .result = result,
        .opcode = Opcode_Binary,
        .binary_operation = op,
        .arg1 = arg1,
        .arg2 = arg2
    };
}

Instruction instruction_copy(Address dest, Address source)
{
    return (Instruction){
        .result = dest,
        .opcode = Opcode_Copy,
        .arg1 = source
    };
}

Instruction instruction_label(IR_Context* ctx)
{
    return (Instruction){
        .result = address_label(ctx),
        .opcode = Opcode_Label
    };
}

Instruction instruction_uncond_jmp(IR_Context* ctx)
{
    return (Instruction){
        .result = address_label(ctx),
        .opcode = Opcode_Uncond_Jmp
    };
}

Instruction instruction_cond_jmp(Address cond, IR_Context* ctx)
{
    return (Instruction){
        .result = cond,
        .opcode = Opcode_Cond_Jmp,
        .arg1 = address_label(ctx),
        .arg2 = address_label(ctx)
    };
}

// Maybe result should just be a compiler temporary right away?
Instruction instruction_funcall(Address result, Address fun_name, Address param_count)
{
    return (Instruction){
        .result = result,
        .opcode = Opcode_Funcall,
        .arg1 = fun_name,
        .arg2 = param_count
    };
}

Instruction instruction_param(Address param)
{
    return (Instruction){ .result = param, .opcode = Opcode_Param };
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////// AST TO IR LOWERING ///////////////////////////////
////////////////////////////////////////////////////////////////////////////////

Address ast_expression_to_ir(ASTExpression* ast_expr, IR* ir)
{
    Address source = {0};
    switch (ast_expr->type) {
        case AST_EXPR_UNIT:
            source = address_unit_constant();
        break;

        case AST_EXPR_INT:
            source = address_int_constant(ast_expr->data.int_value);
        break;

        case AST_EXPR_DOUBLE:
            source = address_double_constant(ast_expr->data.double_value);
        break;

        case AST_EXPR_STRING:
            source = address_string_constant(ast_expr->data.string_value);
        break;

        case AST_EXPR_ID:
        break;

        case AST_EXPR_UNARY:
        break;

        case AST_EXPR_BINARY:
        break;
    }
}

