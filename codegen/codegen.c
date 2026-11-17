/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 17-11-2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tac.h"
#include "ir.h"
#include "codegen.h"

#define UNREACHABLE() \
    fprintf(stderr, "Unreachable code reached: %s\n", __func__)

static void generate_builtin_print(FILE* output_file)
{
    const char* print_fun =
    "LABEL $print\n"
    "DEFVAR TF@value\n"
    "MOVE TF@value TF@%p_value\n"
    "PUSHFRAME\n"
    "WRITE LF@value\n"
    "RETURN\n"
    "\n";

    printf("%s", print_fun);
}

void generate_builtins(FILE* output_file)
{
    generate_builtin_print(output_file);
}

static const char* emit_target_symbol_name(Address name_address, StorageSpecifier storage)
{
    // frame specifier(LF, TF, GF): 2 chars
    // _: 1 char,
    // @: 1 char,
    // uint8_t max digit count(255): 3 chars,
    // \0: 1 char
    const size_t additional_space = 2 + 1 + 1 + 3 + 1; // compiler will optimize this out anyway
    size_t buf_size = strlen(name_address.as.name->key) + additional_space;
    char* name = calloc(buf_size * sizeof(char), sizeof(char));
    const char* specifier = 0;
    switch (storage) {
        case TF: specifier = "TF"; break;
        case LF: specifier = "LF"; break;
        case GF: specifier = "GF"; break;
        default: specifier = "??"; break;
    }
    snprintf(name, buf_size, "%s@%s_%u",
            specifier,
            name_address.as.name->key,
            name_address.as.name->block_id);

    return name;
}

static const char* emit_target_symbol_int_literal(Address int_literal)
{
    // int@ (4 chars), 10 digits in Int (10 chars), - (1 char), \0 (1 char)
    const size_t buf_size = 16;
    char* int_buf = calloc(buf_size * sizeof(char), sizeof(char));
    snprintf(int_buf, buf_size, "int@%ld", int_literal.as.constant.as.Int);
    return int_buf;
}

static const char* emit_target_symbol_double_literal(Address double_literal)
{
    // float@ (6 chars), 23 digits in double with %a (23 chars), \0 (1 char)
    const size_t buf_size = 30;
    char* double_buf = calloc(buf_size * sizeof(char), sizeof(char));
    snprintf(double_buf, buf_size, "float@%a", double_literal.as.constant.as.Double);
    return double_buf;
}

static const char* emit_target_symbol_string_literal(Address string_literal)
{
    // string@ (7 chars), \0 (1 char)
    const size_t buf_size = strlen(string_literal.as.constant.as.String) + 7 + 1;
    char* string_buf = calloc(buf_size * sizeof(char), sizeof(char));
    snprintf(string_buf, buf_size, "string@%s", string_literal.as.constant.as.String);
    return string_buf;
}

static const char* emit_target_symbol_unit_literal(Address unit_literal)
{
    fprintf(stderr, "i dont know man");
    return "??";
}

static const char* emit_target_symbol_literal(Address literal)
{
    switch (literal.as.constant.kind) {
        case Constant_Int: return emit_target_symbol_int_literal(literal);
        case Constant_Double: return emit_target_symbol_double_literal(literal);
        case Constant_String: return emit_target_symbol_string_literal(literal);
        case Constant_Unit: return emit_target_symbol_unit_literal(literal);
        default:
            UNREACHABLE();
            return "??";
    }
}

static const char* emit_target_symbol_temp(Address temp, StorageSpecifier storage)
{
    // frame specifier(LF, TF, GF): 2 chars
    // @: 1 char,
    // %t: 2 chars
    // uint64_t max digit count: 20 chars,
    // \0: 1 char
    const size_t buf_size = 2 + 1 + 2 + 20 + 1;
    char* name = calloc(buf_size * sizeof(char), sizeof(char));
    const char* specifier = 0;
    switch (storage) {
        case TF: specifier = "TF"; break;
        case LF: specifier = "LF"; break;
        case GF: specifier = "GF"; break;
        default: specifier = "??"; break;
    }

    snprintf(name, buf_size, "%s@%%t%lu", specifier, temp.as.temp);

    return name;
}

const char* emit_target_symbol(Address address, StorageSpecifier storage)
{
    switch (address.kind) {
        case Addr_Name: return emit_target_symbol_name(address, storage);
        case Addr_Constant: return emit_target_symbol_literal(address);
        case Addr_Temp: return emit_target_symbol_temp(address, storage);
        default:
            UNREACHABLE();
            return "??";
    }
}

void codegen_emit(Instruction instruction, FILE* output_file)
{
    switch (instruction.opcode) {
        case Opcode_Binary:
            switch (instruction.binary_operation) {
                case Op_Add: printf("ADD "); break;
                case Op_Sub: printf("SUB "); break;
                case Op_Mul: printf("MUL "); break;
                case Op_Div: printf("IDIV "); break;
                case Op_Gt: printf("GT "); break;
                case Op_Lt: printf("LT "); break;
                case Op_Eq: printf("EQ "); break;
                default:
                    printf("Not yet\n");
                    return;
            }
            printf("%s %s %s\n",
                emit_target_symbol(instruction.result, LF),
                emit_target_symbol(instruction.arg1, LF),
                emit_target_symbol(instruction.arg2, LF)
            );

        break;

        case Opcode_Copy:
            printf("MOVE %s %s\n",
                    emit_target_symbol(instruction.result, LF),
                    emit_target_symbol(instruction.arg1, LF)
            );
        break;

        case Opcode_Label: {
            // max 20 digits in uint64, 4 chars in .LB_ and a null terminator
            char lbl_buf[20 + 4 + 1] = {0};
            sprintf(lbl_buf, "LB_%lu", instruction.result.as.label);
            printf("LABEL %s\n", lbl_buf);
        } break;

        case Opcode_Uncond_Jmp: {
            char lbl_buf[20 + 4 + 1] = {0};
            sprintf(lbl_buf, "LB_%lu", instruction.result.as.label);
            printf("JUMP %s\n", lbl_buf);
        } break;

        case Opcode_Cond_Jmp: {
            char if_true_lbl[20 + 4 + 1] = {0};
            sprintf(if_true_lbl, "LB_%lu", instruction.arg1.as.label);

            char if_false_lbl[20 + 4 + 1] = {0};
            sprintf(if_false_lbl, "LB_%lu", instruction.arg2.as.label);

            printf("JUMPIFEQ %s %s bool@true\n",
                if_true_lbl,
                emit_target_symbol(instruction.result, LF)
            );
            //printf("JUMP %s\n",if_false_lbl);
        } break;

        case Opcode_Funcall:
            printf("CALL $%s\n", instruction.arg1.as.name->key);
            // if there is a return handle it here
            printf("POPFRAME\n");
        break;

        case Opcode_Param:
            if (instruction.result.kind == Addr_None) {
                printf("CREATEFRAME\n");
                for (size_t i = 0;
                     i < instruction.arg1.as.name->function_data.params_count;
                     i++)
                {
                    printf("DEFVAR TF@%%p_%s\n",
                            instruction.arg1.as.name->function_data.function_params[i]->key);
                }
            }
            else {
                printf("MOVE TF@%%p_%s %s\n",
                        instruction.arg1.as.name->key,
                        emit_target_symbol(instruction.result, LF));
            }
        break;

        default:
            fprintf(stderr, "Not impelemented yet\n");
    }
}

void codegen_temp_slot(uint64_t tmp_id, FILE* out)
{
    if (out == NULL) {
        fprintf(stderr, "Provide valid output FILE*");
        return;
    }
    printf("DEFVAR LF@%%t%lu\n", tmp_id);
}

int generate_target_code(IR ir, FILE* out)
{
    printf("LABEL $%s\n", ir.function_symbol->key);

    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    for (uint64_t i = 0; i < ir.ctx->temp_id; i++) {
        codegen_temp_slot(i, out);
    }

    for (size_t i = 0; i < ir.locals.len; i++) {
        printf("DEFVAR LF@%s\n", ir.locals.names[i]);
    }

    for (size_t i = 0; i < ir.instructions.len; i++) {
        codegen_emit(ir.instructions.instructions[i], out);
    }
    return 0;
}
