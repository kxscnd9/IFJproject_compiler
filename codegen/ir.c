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

Instruction instruction_label(Address lbl)
{
    return (Instruction){
        .result = lbl,
        .opcode = Opcode_Label
    };
}

Instruction instruction_uncond_jmp(Address lbl)
{
    return (Instruction){
        .result = lbl,
        .opcode = Opcode_Uncond_Jmp
    };
}

Instruction instruction_cond_jmp(Address cond, Address if_true_lbl, Address if_false_lbl)
{
    return (Instruction){
        .result = cond,
        .opcode = Opcode_Cond_Jmp,
        .arg1 = if_true_lbl,
        .arg2 = if_false_lbl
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

// forward declare necessary function
Address ast_expression_to_ir(ASTExpression* ast_expr, IR* ir);

const BinaryOperation ast_expr_op_to_ir_op[] = {
    [AST_OP_ADD]           = Op_Add,
    [AST_OP_SUBTRACT]      = Op_Sub,
    [AST_OP_MULTIPLY]      = Op_Mul,
    [AST_OP_DIVIDE]        = Op_Div,
    [AST_OP_LESS]          = Op_Lt,
    [AST_OP_LESS_EQUAL]    = Op_None,
    [AST_OP_GREATER]       = Op_Gt,
    [AST_OP_GREATER_EQUAL] = Op_None,
    [AST_OP_EQUAL]         = Op_Eq,
    [AST_OP_NOT_EQUAL]     = Op_None,
    [AST_OP_NEGATE]        = Op_Not
};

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
            source = address_name(ast_expr->data.identifier.symbol);
        break;

        case AST_EXPR_UNARY: {
            debug_println("Not implemented need unary instruction");
            exit(99);
        } break;

        // TODO: add special lowering step for rel. ops (Lte, Gte, Not_Eq)
        case AST_EXPR_BINARY: {
            Address lhs = ast_expression_to_ir(ast_expr->data.binary.left, ir);
            Address rhs = ast_expression_to_ir(ast_expr->data.binary.right, ir);
            BinaryOperation op = ast_expr_op_to_ir_op[ast_expr->data.binary.operator];
            Address res = address_temp(&ir->ctx);

            Instruction binary_operation = instruction_binary(res, op, lhs, rhs);
            ir_add_instruction(ir, binary_operation);

            return res;
        } break;

        default:
            debug_println("Unreachable");
            exit(99);
    }
    Address dest = address_temp(&ir->ctx);
    ir_add_instruction(ir, instruction_copy(dest, source));
    return dest;
}

Address ast_call_to_ir(ASTCall* ast_call, IR* ir)
{
    for (size_t i = 0; i < ast_call->arg_count; i++) {
        Address param_res = ast_expression_to_ir(ast_call->arguments[i], ir);
        ir_add_instruction(ir, instruction_param(param_res));
    }

    Address fun_name = address_name(ast_call->function.symbol);
    // NOTE: maybe add special address for param count, right now narrowing size_t -> int32
    Address param_count = address_int_constant(ast_call->arg_count);
    Address res = address_temp(&ir->ctx);

    ir_add_instruction(ir, instruction_funcall(res, fun_name, param_count));

    return res;
}

void ast_var_def_to_ir(ASTStatement* ast_stmt, IR* ir)
{
    Address initializer = {0};
    switch (ast_stmt->data.variable_def.initializer->kind) {
        case AST_VALUE_EXPRESSION:
            initializer = ast_expression_to_ir(
                    ast_stmt->data.variable_def.initializer->data.expression,
                    ir
            );
        break;

        case AST_VALUE_CALL:
            initializer = ast_call_to_ir(
                    ast_stmt->data.variable_def.initializer->data.call,
                    ir
            );
        break;
    }
    Address dest = address_name(ast_stmt->data.variable_def.symbol.symbol);

    ir_add_instruction(ir, instruction_copy(dest, initializer));
}

void ast_assign_to_ir(ASTStatement* ast_stmt, IR* ir)
{
    Address source = {0};
    switch (ast_stmt->data.assignment.value->kind) {
        case AST_VALUE_EXPRESSION:
            source = ast_expression_to_ir(
                    ast_stmt->data.assignment.value->data.expression,
                    ir
            );
        break;

        case AST_VALUE_CALL:
            source = ast_call_to_ir(
                    ast_stmt->data.assignment.value->data.call,
                    ir
            );
        break;
    }
    Address dest = address_name(ast_stmt->data.assignment.target.symbol);

    ir_add_instruction(ir, instruction_copy(dest, source));
}

void ast_return_to_ir(ASTStatement* ast_stmt, IR* ir)
{
    debug_println("Not implemented");
    exit(99);
}

// NOTE: there might be a need to add a copy at the end but not sure now
void ast_value_to_ir(ASTStatement* ast_stmt, IR* ir)
{
    switch (ast_stmt->data.value_stmt.value->kind) {
        case AST_VALUE_EXPRESSION:
            ast_expression_to_ir(ast_stmt->data.value_stmt.value->data.expression, ir);
        break;

        case AST_VALUE_CALL:
            ast_call_to_ir(ast_stmt->data.value_stmt.value->data.call, ir);
        break;
    }
}

void ast_if_to_ir(ASTStatement* ast_stmt, IR* ir)
{
    Address cond = ast_expression_to_ir(ast_stmt->data.if_stmt.condition, ir);

    Address if_true = address_label(&ir->ctx);
    Address if_false = address_label(&ir->ctx);

    ir_add_instruction(ir, instruction_cond_jmp(cond, if_true, if_false));
    ir_add_instruction(ir, instruction_label(if_true));

    // ast_block_to_ir();

    ir_add_instruction(ir, instruction_label(if_false));

    if (ast_stmt->data.if_stmt.else_branch != NULL) {
        // ast_block_to_ir();
    }
}

void ast_while_to_ir(ASTStatement* ast_stmt, IR* ir)
{
    Address start = address_label(&ir->ctx);
    ir_add_instruction(ir, instruction_label(start));

    Address cond = ast_expression_to_ir(ast_stmt->data.while_stmt.condition, ir);

    Address body = address_label(&ir->ctx);
    Address end = address_label(&ir->ctx);

    ir_add_instruction(ir, instruction_cond_jmp(cond, body, end));
    ir_add_instruction(ir, instruction_label(body));

    // ast_block_to_ir();

    ir_add_instruction(ir, instruction_uncond_jmp(start));
    ir_add_instruction(ir, instruction_label(end));
}

void ast_stmt_to_ir(ASTStatement* ast_stmt, IR* ir)
{
    switch (ast_stmt->kind) {
        case AST_STMT_VARIABLE_DEF:
            ast_var_def_to_ir(ast_stmt, ir);
        break;

        case AST_STMT_ASSIGNMENT:
            ast_assign_to_ir(ast_stmt, ir);
        break;

        case AST_STMT_RETURN:
            ast_return_to_ir(ast_stmt, ir);
        break;

        case AST_STMT_VALUE:
            ast_value_to_ir(ast_stmt, ir);
        break;

        case AST_STMT_IF:
            ast_if_to_ir(ast_stmt, ir);
        break;

        case AST_STMT_WHILE:
            ast_while_to_ir(ast_stmt, ir);
        break;
    }
}

void ast_block_to_ir(ASTBlock* ast_block, IR* ir)
{
    // generate_local_var_slots(ast_block, ir);
    for (size_t i = 0; i < ast_block->stmt_count; i++) {
        ast_stmt_to_ir(ast_block->statements[i], ir);
    }
}
