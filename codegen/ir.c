/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 14-11-2026
 */

#include "ir.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../parser/ast/ast.h"
#include "tac.h"

#define INIT_INSTRUCTIONS_CAP 64

InstructionArray instruction_array_new(size_t cap) {
    InstructionArray res = {0};
    res.instructions = malloc(cap * sizeof(Instruction));
    if (res.instructions == NULL) {
        return res;
    }
    res.len = 0;
    res.cap = cap;

    return res;
}

static int instruction_array_maybe_realloc(InstructionArray* instructions) {
    if (instructions->len < instructions->cap) {
        return 0;
    }

    size_t new_cap = instructions->cap * 2;
    Instruction* tmp =
        realloc(instructions->instructions, new_cap * sizeof(Instruction));
    if (tmp == NULL) {
        return 1;
    }

    instructions->instructions = tmp;
    instructions->cap = new_cap;

    return 0;
}

int instruction_array_append(InstructionArray* instructions, Instruction ist) {
    int ok = instruction_array_maybe_realloc(instructions);
    if (ok != 0) {
        // this could return non zero, if we want to do cleanup
        debug_println(
            "Allocation of IR memory failed, exiting with error code 99");
        exit(99);
    }
    instructions->instructions[instructions->len++] = ist;
    return 0;
}

LocalNames local_names_new(size_t cap) {
    LocalNames res = {0};
    res.names = malloc(cap * sizeof(char*));
    if (res.names == NULL) {
        return res;
    }
    res.len = 0;
    res.cap = cap;

    return res;
}

static int local_names_maybe_realloc(LocalNames* names) {
    if (names->len < names->cap) {
        return 0;
    }

    size_t new_cap = names->cap * 2;
    char** tmp = realloc(names->names, new_cap * sizeof(char*));
    if (tmp == NULL) {
        return 1;
    }

    names->names = tmp;
    names->cap = new_cap;

    return 0;
}

static char* mangle_symbol(SymbolData* symbol) {
    size_t mangled_len = strlen(symbol->key);
    // original + _(1) + uint8_t (3) + \0 (1)
    mangled_len += 1 + 3 + 1;
    char* mangled_name = malloc(mangled_len * sizeof(char));
    // TODO: i would like to have block id in hex for readibility
    snprintf(mangled_name, mangled_len, "%s_%u", symbol->key, symbol->block_id);

    return mangled_name;
}

int local_name_create(LocalNames* names, SymbolData* symbol) {
    int ok = local_names_maybe_realloc(names);
    if (ok != 0) {
        debug_println(
            "Allocation of IR memory failed, exiting with error code 99");
        exit(99);
    }
    char* mangled_symbol_name = mangle_symbol(symbol);
    names->names[names->len++] = mangled_symbol_name;
    return 0;
}

uint64_t new_label(IR_Context* ctx) { return ctx->label_id++; }

uint64_t new_temp(IR_Context* ctx) { return ctx->temp_id++; }

void temporaries_reset(IR_Context* ctx) { ctx->temp_id = 0; }

void reset_temporary_count(IR_Context* ctx) { ctx->temp_id = 0; }

IR ir_new(SymbolData* function_symbol, IR_Context* ctx) {
    IR res = {0};
    res.ctx = ctx;
    res.locals = local_names_new(INIT_INSTRUCTIONS_CAP);
    res.instructions = instruction_array_new(INIT_INSTRUCTIONS_CAP);

    if (res.locals.names == 0 || res.instructions.instructions == 0) {
        debug_println(
            "Allocation of IR memory failed, exiting with error code 99");
        exit(99);
    }

    res.function_symbol = function_symbol;

    return res;
}

void ir_add_instruction(IR* ir, Instruction ist) {
    if (instruction_array_append(&ir->instructions, ist) != 0) {
        exit(99);
    }
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////// AST TO IR LOWERING ///////////////////////////////
////////////////////////////////////////////////////////////////////////////////

// forward declare necessary function
Address ast_expression_to_ir(ASTExpression* ast_expr, IR* ir);
void ast_block_to_ir(ASTBlock* ast_block, IR* ir);

const BinaryOperation ast_expr_op_to_ir_op[] = {[AST_OP_ADD] = Op_Add,
                                                [AST_OP_SUBTRACT] = Op_Sub,
                                                [AST_OP_MULTIPLY] = Op_Mul,
                                                [AST_OP_DIVIDE] = Op_Div,
                                                [AST_OP_LESS] = Op_Lt,
                                                [AST_OP_LESS_EQUAL] = Op_Gte,
                                                [AST_OP_GREATER] = Op_Gt,
                                                [AST_OP_GREATER_EQUAL] = Op_Lte,
                                                [AST_OP_EQUAL] = Op_Eq,
                                                [AST_OP_NOT_EQUAL] = Op_Not_Eq,
                                                // Negate is a unary sub
                                                [AST_OP_NEGATE] = Op_Sub};

static Address ast_expression_binary_to_ir(ASTExpression* ast_expr, IR* ir) {
    ifj_assert(ast_expr->type == AST_EXPR_BINARY);
    // Lets see if i can lover Gte, Lte and Not_Eq in codegen
    Address lhs = ast_expression_to_ir(ast_expr->data.binary.left, ir);
    Address rhs = ast_expression_to_ir(ast_expr->data.binary.right, ir);
    BinaryOperation op = ast_expr_op_to_ir_op[ast_expr->data.binary.operator];
    Address res = address_temp(new_temp(ir->ctx));

    Instruction binary_operation = instruction_binary(res, op, lhs, rhs);
    ir_add_instruction(ir, binary_operation);

    return res;
}

static Address ast_expression_compound_relop_to_ir(ASTExpression* ast_expr,
                                                   IR* ir) {
    ifj_assert(ast_expr->type == AST_EXPR_BINARY &&
                   (ast_expr->data.binary.operator == AST_OP_GREATER_EQUAL ||
                    ast_expr->data.binary.operator == AST_OP_LESS_EQUAL),
               "Only compound relation operators");

    BinaryOperation relop =
        ast_expr->data.binary.operator == AST_OP_GREATER_EQUAL ? Op_Gt : Op_Lt;

    BinaryOperation relop_eq =
        ast_expr->data.binary.operator == AST_OP_GREATER_EQUAL ? Op_Gte
                                                               : Op_Lte;

    Address lhs = ast_expression_to_ir(ast_expr->data.binary.left, ir);
    Address rhs = ast_expression_to_ir(ast_expr->data.binary.right, ir);

    Address relop_res = address_temp(new_temp(ir->ctx));
    Instruction relop_inst = instruction_binary(relop_res, relop, lhs, rhs);
    ir_add_instruction(ir, relop_inst);

    Address eq_res = address_temp(new_temp(ir->ctx));
    Instruction eq = instruction_binary(eq_res, Op_Eq, lhs, rhs);
    ir_add_instruction(ir, eq);

    Address relop_eq_res = address_temp(new_temp(ir->ctx));
    Instruction relop_eq_inst =
        instruction_binary(relop_eq_res, relop_eq, relop_res, eq_res);
    ir_add_instruction(ir, relop_inst);

    return relop_eq_res;
}

static Address ast_expression_unary_to_ir(ASTExpression* ast_expr, IR* ir) {
    ifj_assert(ast_expr->type == AST_EXPR_UNARY);

    Address expr = ast_expression_to_ir(ast_expr->data.unary.operand, ir);
    BinaryOperation op = ast_expr_op_to_ir_op[ast_expr->data.unary.operator];
    Address res = address_temp(new_temp(ir->ctx));

    Instruction unary_operation = instruction_unary(res, op, expr);
    ir_add_instruction(ir, unary_operation);

    return res;
}

Address ast_expression_to_ir(ASTExpression* ast_expr, IR* ir) {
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
            source = address_name(ast_expr->data.identifier);
            break;

        case AST_EXPR_UNARY: {
            switch (ast_expr->data.unary.operator) {
                case AST_OP_ADD:
                case AST_OP_NEGATE:
                    return ast_expression_unary_to_ir(ast_expr, ir);
                default:
                    debug_println("Unary: Unreachable");
                    printf("ASTOperator: %d\n", ast_expr->data.unary.operator);
                    exit(99);
            }
        } break;

        case AST_EXPR_BINARY:
            switch (ast_expr->data.binary.operator) {
                case AST_OP_GREATER_EQUAL:
                case AST_OP_LESS_EQUAL:
                    return ast_expression_compound_relop_to_ir(ast_expr, ir);
                default:
                    return ast_expression_binary_to_ir(ast_expr, ir);
            }

        default:
            debug_println("Unreachable");
            exit(99);
    }
    Address dest = address_temp(new_temp(ir->ctx));
    ir_add_instruction(ir, instruction_copy(dest, source));
    return dest;
}

// Right now alternative calling convetion where params go onto
// the stack
Address ast_call_to_ir(ASTCall* ast_call, IR* ir) {
    // also could just eval first onto a stack, and then do all param one after
    // another but for now not necessary
    for (size_t i = 0; i < ast_call->arg_count; i++) {
        Address param_res = ast_expression_to_ir(ast_call->arguments[i], ir);
        // make instruction_param only take only 1 param
        // no need for param_name
        ir_add_instruction(ir, instruction_param(param_res, param_res));
    }
    Address fun_name = address_name(ast_call->function_symbol);
    Address param_count = address_int_constant(ast_call->arg_count);
    Address res = address_temp(new_temp(ir->ctx));

    ir_add_instruction(ir, instruction_funcall(res, fun_name, param_count));

    return res;
}

Address ast_value_to_ir(ASTValue* ast_value, IR* ir) {
    switch (ast_value->kind) {
        case AST_VALUE_EXPRESSION:
            return ast_expression_to_ir(ast_value->data.expression, ir);

        case AST_VALUE_CALL:
            return ast_call_to_ir(ast_value->data.call, ir);
    }
    return (Address){.kind = Addr_None};
}

void ast_var_def_to_ir(ASTStatement* ast_stmt, IR* ir) {
    Address initializer =
        ast_value_to_ir(ast_stmt->data.variable_def.initializer, ir);
    Address dest = address_name(ast_stmt->data.variable_def.symbol);

    local_name_create(&ir->locals, ast_stmt->data.variable_def.symbol);
    ir_add_instruction(ir, instruction_copy(dest, initializer));
}

void ast_assign_to_ir(ASTStatement* ast_stmt, IR* ir) {
    Address source = ast_value_to_ir(ast_stmt->data.assignment.value, ir);
    Address dest = address_name(ast_stmt->data.assignment.target_symbol);

    ir_add_instruction(ir, instruction_copy(dest, source));
}

void ast_return_to_ir(ASTStatement* ast_stmt, IR* ir) {
    Address return_value = {.kind = Addr_None};
    if (ast_stmt->data.return_stmt.value != NULL) {
        return_value = ast_value_to_ir(ast_stmt->data.return_stmt.value, ir);
    }

    ir_add_instruction(ir, instruction_return(return_value));
}

// NOTE: there might be a need to add a copy at the end but not sure now
void ast_value_stmt_to_ir(ASTStatement* ast_stmt, IR* ir) {
    ast_value_to_ir(ast_stmt->data.value_stmt.value, ir);
}

void ast_if_to_ir(ASTStatement* ast_stmt, IR* ir) {
    Address cond = ast_expression_to_ir(ast_stmt->data.if_stmt.condition, ir);

    Address if_else = address_label(new_label(ir->ctx));
    Address if_end = address_label(new_label(ir->ctx));

    ir_add_instruction(ir, instruction_cond_jmp(cond, if_else, if_end));

    ast_block_to_ir(ast_stmt->data.if_stmt.then_branch, ir);
    ir_add_instruction(ir, instruction_uncond_jmp(if_end));
    ir_add_instruction(ir, instruction_label(if_else));

    if (ast_stmt->data.if_stmt.else_branch != NULL) {
        ast_block_to_ir(ast_stmt->data.if_stmt.else_branch, ir);
    }

    ir_add_instruction(ir, instruction_label(if_end));
}

void ast_while_to_ir(ASTStatement* ast_stmt, IR* ir) {
    Address start = address_label(new_label(ir->ctx));
    ir_add_instruction(ir, instruction_label(start));

    Address cond =
        ast_expression_to_ir(ast_stmt->data.while_stmt.condition, ir);

    Address body = address_label(new_label(ir->ctx));
    Address end = address_label(new_label(ir->ctx));

    ir_add_instruction(ir, instruction_cond_jmp(cond, end, body));
    ir_add_instruction(ir, instruction_label(body));

    ast_block_to_ir(ast_stmt->data.while_stmt.body, ir);

    ir_add_instruction(ir, instruction_uncond_jmp(start));
    ir_add_instruction(ir, instruction_label(end));
}

void ast_stmt_to_ir(ASTStatement* ast_stmt, IR* ir) {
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
            ast_value_stmt_to_ir(ast_stmt, ir);
            break;

        case AST_STMT_IF:
            ast_if_to_ir(ast_stmt, ir);
            break;

        case AST_STMT_WHILE:
            ast_while_to_ir(ast_stmt, ir);
            break;
    }
}

void ast_block_to_ir(ASTBlock* ast_block, IR* ir) {
    for (size_t i = 0; i < ast_block->stmt_count; i++) {
        ast_stmt_to_ir(ast_block->statements[i], ir);
    }
}

void ast_body_to_ir(ASTBody* ast_body, IR* ir) {
    switch (ast_body->kind) {
        case AST_BODY_VALUE:
            ast_value_to_ir(ast_body->data.value, ir);
            break;

        case AST_BODY_BLOCK:
            ast_block_to_ir(ast_body->data.block, ir);
            break;
    }
}

static Instruction ir_last_istruction(IR* ir) {
    return ir->instructions.instructions[ir->instructions.len - 1];
}

void ast_function_to_ir(ASTFunction* ast_function, IR* ir) {
    ast_body_to_ir(ast_function->body, ir);
    Instruction last = ir_last_istruction(ir);
    if (last.opcode != Opcode_Return && ast_function->is_main == false) {
        // TODO: ir_add_return();
        switch (last.opcode) {
            case Opcode_Binary:
            case Opcode_Unary:
            case Opcode_Copy:
            case Opcode_Funcall:
                ir_add_instruction(ir, instruction_return(last.result));
                break;

            default:
                fprintf(stderr, "%d\n", last.opcode);
                debug_println("not implemented");
        }
    }
}
