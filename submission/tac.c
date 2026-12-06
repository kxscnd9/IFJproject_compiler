/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 16-11-2026
 */

#include "tac.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Address address_name(SymbolData* name_symbol) {
    return (Address){.kind = Addr_Name,
                     .type = name_symbol->data_type,
                     .as.name = name_symbol};
}

Address address_int_constant(int32_t int_constant) {
    return (Address){
        .kind = Addr_Constant,
        .type = T_ANY,
        {.constant.kind = Constant_Int, .constant.as.Int = int_constant}};
}

Address address_double_constant(double double_constant) {
    return (Address){.kind = Addr_Constant,
                     .type = T_ANY,
                     {.constant.kind = Constant_Double,
                      .constant.as.Double = double_constant}};
}

Address address_string_constant(char* string_constant) {
    return (Address){.kind = Addr_Constant,
                     .type = T_ANY,
                     {.constant.kind = Constant_String,
                      .constant.as.String = string_constant}};
}

Address address_unit_constant() {
    return (Address){
        .kind = Addr_Constant, .type = T_ANY, {.constant.kind = Constant_Unit}};
}

Address address_temp(uint64_t temp_number) {
    return (Address){.kind = Addr_Temp, .type = T_ANY, .as.temp = temp_number};
}

Address address_label(uint64_t label_id) {
    return (Address){.kind = Addr_Label, .as.label = label_id};
}

void address_print(Address address) {
    switch (address.kind) {
        case Addr_Name: {
            size_t len = strlen(address.as.name->key) + 1 + 3 + 1;
            char* buf = malloc(len * sizeof(char));
            sprintf(buf, "%s#%u", address.as.name->key,
                    address.as.name->block_id);
            printf("%s", buf);
        } break;

        case Addr_Constant:
            switch (address.as.constant.kind) {
                case Constant_Int:
                    printf("%ld", address.as.constant.as.Int);
                    break;

                case Constant_Double:
                    printf("%lf", address.as.constant.as.Double);
                    break;

                case Constant_String:
                    printf("%s", address.as.constant.as.String);
                    break;

                case Constant_Unit:
                    printf("()");
                    break;
            }
            break;

        case Addr_Temp: {
            char buf[2 + 20 + 1] = {0};
            sprintf(buf, "%%t%lu", address.as.temp);
            printf("%s", buf);
        } break;

        case Addr_Label:
            printf("%lu", address.as.label);
            break;

        default:
            printf("??");
    }
}

Instruction instruction_binary(Address result, BinaryOperation op, Address arg1,
                               Address arg2) {
    return (Instruction){.result = result,
                         .opcode = Opcode_Binary,
                         .binary_operation = op,
                         .arg1 = arg1,
                         .arg2 = arg2};
}

Instruction instruction_unary(Address result, BinaryOperation op,
                              Address arg1) {
    return (Instruction){.result = result,
                         .opcode = Opcode_Unary,
                         .binary_operation = op,
                         .arg1 = arg1};
}

Instruction instruction_copy(Address dest, Address source) {
    return (Instruction){.result = dest, .opcode = Opcode_Copy, .arg1 = source};
}

Instruction instruction_label(Address lbl) {
    return (Instruction){.result = lbl, .opcode = Opcode_Label};
}

Instruction instruction_uncond_jmp(Address lbl) {
    return (Instruction){.result = lbl, .opcode = Opcode_Uncond_Jmp};
}

Instruction instruction_cond_jmp(Address cond, Address if_true_lbl,
                                 Address if_false_lbl) {
    return (Instruction){.result = cond,
                         .opcode = Opcode_Cond_Jmp,
                         .arg1 = if_true_lbl,
                         .arg2 = if_false_lbl};
}

Instruction instruction_funcall(Address result, Address fun_name,
                                Address param_count) {
    return (Instruction){.result = result,
                         .opcode = Opcode_Funcall,
                         .arg1 = fun_name,
                         .arg2 = param_count};
}

Instruction instruction_param(Address param, Address param_name) {
    return (Instruction){
        .result = param, .opcode = Opcode_Param, .arg1 = param_name};
}

Instruction instruction_return(Address value) {
    return (Instruction){
        .result = value,
        .opcode = Opcode_Return,
    };
}

static const char* ir_op_to_str[] = {
    [Op_Add] = "+",  [Op_Sub] = "-", [Op_Mul] = "*", [Op_Div] = "/",
    [Op_Idiv] = "/", [Op_Gt] = ">",  [Op_Lt] = "<",  [Op_Eq] = "==",
};

void instruction_print(Instruction instruction) {
    switch (instruction.opcode) {
        case Opcode_Binary:
            address_print(instruction.result);
            printf(" = ");
            address_print(instruction.arg1);
            printf(" %s ", ir_op_to_str[instruction.binary_operation]);
            address_print(instruction.arg2);
            printf("\n");
            break;

        case Opcode_Copy:
            address_print(instruction.result);
            printf(" = ");
            address_print(instruction.arg1);
            printf("\n");
            break;

        case Opcode_Label:
            printf("LB_");
            address_print(instruction.result);
            printf(":\n");
            break;

        case Opcode_Uncond_Jmp:
            printf("jmp LB_");
            address_print(instruction.result);
            printf("\n");
            break;

        case Opcode_Cond_Jmp:
            printf("br ");
            address_print(instruction.result);
            printf(", LB_");
            address_print(instruction.arg1);
            printf(", LB_");
            address_print(instruction.arg2);
            printf("\n");

            break;

        case Opcode_Funcall:
            printf("call ");
            // NOTE (Filip Nyahay, 17-11-2026): hacky, cuz of mangling
            // because of always mangling the name in address_print
            printf("%s", instruction.arg1.as.name->key);
            printf(", ");
            address_print(instruction.arg2);
            printf("\n");
            break;

        case Opcode_Param:
            printf("param ");
            address_print(instruction.result);
            printf("\n");
            break;

        case Opcode_Return:
            printf("ret ");
            address_print(instruction.arg1);
            printf("\n");
            break;

        default:
            printf("??\n");
    }
}
