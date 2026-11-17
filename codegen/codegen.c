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

const char* codegen_get_address(Address address)
{
    char* buf = calloc(256, sizeof(char));
    switch (address.kind) {
        case Addr_Name:
            sprintf(buf, "LF@%s_%u", address.as.name->key, address.as.name->block_id);
            return buf;

        case Addr_Constant: {
            switch (address.as.constant.kind) {
                case Constant_Int:
                    sprintf(buf, "int@%d", address.as.constant.as.Int);
                return buf;

                default:
                    return "const ??";
            }
        }

        case Addr_Temp:
            sprintf(buf, "LF@%%t%lu", address.as.temp);
            return buf;

        default:
            return "nah!";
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
                codegen_get_address(instruction.result),
                codegen_get_address(instruction.arg1),
                codegen_get_address(instruction.arg2)
            );

        break;

        case Opcode_Copy:
            printf("MOVE %s %s\n",
                    codegen_get_address(instruction.result),
                    codegen_get_address(instruction.arg1));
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
                codegen_get_address(instruction.result)
            );
            printf("JUMP %s\n",if_false_lbl);
        } break;

        case Opcode_Funcall:
        case Opcode_Param:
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

    for (uint64_t i = 0; i < ir.ctx.temp_id; i++) {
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
