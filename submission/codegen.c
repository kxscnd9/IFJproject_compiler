/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 17-11-2026
 */

#include "codegen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ir.h"
#include "symtable.h"
#include "tac.h"

#define UNREACHABLE() \
    fprintf(stderr, "Unreachable code reached: %s\n", __func__)

static void generate_builtin_print() {
    const char* print_fun =
        "LABEL $print\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@value_0\n"
        "POPS LF@value_0\n"
        "DEFVAR LF@_type\n"
        "DEFVAR LF@_cmp_res\n"
        "TYPE LF@_type LF@value_0\n"
        "EQ LF@_cmp_res LF@_type string@nil\n"
        "JUMPIFEQ __PRINT_NIL LF@_cmp_res bool@true\n"
        "WRITE LF@value_0\n"
        "JUMP __PRINT_END\n"
        "LABEL __PRINT_NIL\n"
        "WRITE string@()\n"
        "LABEL __PRINT_END\n"
        "PUSHS nil@nil\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", print_fun);
}

static void generate_builtin_readline() {
    const char* readline_fun =
        "LABEL $readLine\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_return\n"
        "READ LF@_return string\n"
        "PUSHS LF@_return\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", readline_fun);
}

static void generate_builtin_readint() {
    const char* readint_fun =
        "LABEL $readInt\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_return\n"
        "DEFVAR LF@_type\n"
        "DEFVAR LF@_cmp_res\n"
        "READ LF@_return int\n"
        "TYPE LF@_type LF@_return\n"
        "EQ LF@_cmp_res LF@_type string@int\n"
        "JUMPIFEQ __READINT_END LF@_cmp_res bool@true\n"
        "MOVE LF@_return int@0\n"
        "LABEL __READINT_END\n"
        "PUSHS LF@_return\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", readint_fun);
}

static void generate_builtin_readdouble() {
    const char* readdouble_fun =
        "LABEL $readDouble\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_return\n"
        "DEFVAR LF@_type\n"
        "DEFVAR LF@_cmp_res\n"
        "READ LF@_return float\n"
        "TYPE LF@_type LF@_return\n"
        "EQ LF@_cmp_res LF@_type string@float\n"
        "JUMPIFEQ __READDOUBLE_END LF@_cmp_res bool@true\n"
        "MOVE LF@_return float@0x0p+0\n"
        "LABEL __READDOUBLE_END\n"
        "PUSHS LF@_return\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", readdouble_fun);
}

static void generate_builtin_to_str() {
    const char* to_str_fun =
        "LABEL $toStr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_value\n"
        "POPS LF@_value\n"
        "DEFVAR LF@_type\n"
        "DEFVAR LF@_cmp_res\n"
        "DEFVAR LF@_return\n"
        "TYPE LF@_type LF@_value\n"
        "EQ LF@_cmp_res LF@_type string@float\n"
        "JUMPIFEQ __TO_STR_DOUBLE LF@_cmp_res bool@true\n"
        "EQ LF@_cmp_res LF@_type string@int\n"
        "JUMPIFEQ __TO_STR_INT LF@_cmp_res bool@true\n"
        "EQ LF@_cmp_res LF@_type string@nil\n"
        "JUMPIFEQ __TO_STR_NIL LF@_cmp_res bool@true\n"
        "MOVE LF@_return LF@_value\n"
        "JUMP __TO_STR_END\n"
        "LABEL __TO_STR_DOUBLE\n"
        "FLOAT2STR LF@_return LF@_value\n"
        "JUMP __TO_STR_END\n"
        "LABEL __TO_STR_INT\n"
        "INT2STR LF@_return LF@_value\n"
        "JUMP __TO_STR_END\n"
        "LABEL __TO_STR_NIL\n"
        "MOVE LF@_return string@()\n"
        "LABEL __TO_STR_END\n"
        "PUSHS LF@_return\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", to_str_fun);
}

static void generate_builtin_to_int() {
    const char* to_int_fun =
        "LABEL $toInt\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_value\n"
        "POPS LF@_value\n"
        "DEFVAR LF@_return\n"
        "FLOAT2INT LF@_return LF@_value\n"
        "PUSHS LF@_return\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", to_int_fun);
}

static void generate_builtin_str_length() {
    const char* str_length_fun =
        "LABEL $strLength\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_value\n"
        "POPS LF@_value\n"
        "DEFVAR LF@_return\n"
        "STRLEN LF@_return LF@_value\n"
        "PUSHS LF@_return\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", str_length_fun);
}

static void generate_builtin_sub_str() {
    const char* sub_str_fun =
        "LABEL $subStr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_value\n"
        "DEFVAR LF@_start\n"
        "DEFVAR LF@_end\n"
        "POPS LF@_end\n"
        "POPS LF@_start\n"
        "POPS LF@_value\n"
        "DEFVAR LF@_return\n"
        "DEFVAR LF@__start_lt\n"
        "DEFVAR LF@__end_lt\n"
        "DEFVAR LF@__start_end\n"
        "DEFVAR LF@__strlen\n"
        "STRLEN LF@__strlen LF@_value\n"
        "DEFVAR LF@__start_strlen\n"
        "DEFVAR LF@__start_strlen_eq\n"
        "DEFVAR LF@__end_strlen\n"
        "DEFVAR LF@_i\n"
        "DEFVAR LF@__char\n"
        "LT LF@__start_lt LF@_start int@0\n"
        "JUMPIFEQ __ERR_SUBSTR LF@__start_lt bool@true\n"
        "LT LF@__end_lt LF@_end int@0\n"
        "JUMPIFEQ __ERR_SUBSTR LF@__end_lt bool@true\n"
        "GT LF@__start_end LF@_start LF@_end\n"
        "JUMPIFEQ __ERR_SUBSTR LF@__start_end bool@true\n"
        "GT LF@__start_strlen LF@_start LF@__strlen\n"
        "JUMPIFEQ __ERR_SUBSTR LF@__start_strlen bool@true\n"
        "EQ LF@__start_strlen_eq LF@_start LF@__strlen\n"
        "JUMPIFEQ __ERR_SUBSTR LF@__start_strlen_eq bool@true\n"
        "GT LF@__end_strlen LF@_end LF@__strlen\n"
        "JUMPIFEQ __ERR_SUBSTR LF@__end_strlen bool@true\n"
        "MOVE LF@_return string@\n"
        "MOVE LF@_i LF@_start\n"
        "LABEL __SUBSTR_LOOP\n"
        "LT LF@__start_end LF@_i LF@_end\n"
        "JUMPIFEQ __SUBSTR_END LF@__start_end bool@false\n"
        "GETCHAR LF@__char LF@_value LF@_i\n"
        "CONCAT LF@_return LF@_return LF@__char\n"
        "ADD LF@_i LF@_i int@1\n"
        "JUMP __SUBSTR_LOOP\n"
        "LABEL __SUBSTR_END\n"
        "PUSHS LF@_return\n"
        "JUMP __END_SUBSTR\n"
        "LABEL __ERR_SUBSTR\n"
        "EXIT int@40\n"
        "LABEL __END_SUBSTR\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", sub_str_fun);
}

static void generate_builtin_ord() {
    const char* ord_fun =
        "LABEL $ord\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_value\n"
        "DEFVAR LF@_index\n"
        "POPS LF@_index\n"
        "POPS LF@_value\n"
        "DEFVAR LF@_return\n"
        "DEFVAR LF@_value_len\n"
        "STRLEN LF@_value_len LF@_value\n"
        "DEFVAR LF@__lt\n"
        "DEFVAR LF@__lt_zero\n"
        "DEFVAR LF@__strlen\n"
        "STRLEN LF@__strlen LF@_value\n"
        "DEFVAR LF@__strlen_zero\n"
        "LT LF@__lt_zero LF@_index int@0\n"
        "JUMPIFEQ __ERR_ORD LF@__lt_zero bool@true\n"
        "LT LF@__lt LF@_index LF@_value_len\n"
        "JUMPIFEQ __ERR_ORD LF@__lt bool@false\n"
        "EQ LF@__strlen_zero LF@__strlen LF@_index\n"
        "JUMPIFEQ __ERR_ORD LF@__strlen_zero bool@true\n"
        "STRI2INT LF@_return LF@_value LF@_index\n"
        "PUSHS LF@_return\n"
        "JUMP __END_ORD\n"
        "LABEL __ERR_ORD\n"
        "PUSHS int@-1\n"
        "LABEL __END_ORD\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", ord_fun);
}

static void generate_builtin_chr() {
    const char* chr_fun =
        "LABEL $chr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@_code\n"
        "POPS LF@_code\n"
        "DEFVAR LF@_return\n"
        "DEFVAR LF@__gt\n"
        "DEFVAR LF@__lt\n"
        "GT LF@__gt LF@_code int@127\n"
        "JUMPIFEQ _ERR_CHR LF@__gt bool@true\n"
        "LT LF@__lt LF@_code int@0\n"
        "JUMPIFEQ _ERR_CHR LF@__lt bool@true\n"
        "INT2CHAR LF@_return LF@_code\n"
        "PUSHS LF@_return\n"
        "JUMP __END_CHR\n"
        "LABEL _ERR_CHR\n"
        "EXIT int@58\n"
        "LABEL __END_CHR\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n";

    printf("%s", chr_fun);
}

void generate_builtins() {
    generate_builtin_print();
    generate_builtin_readline();
    generate_builtin_readint();
    generate_builtin_readdouble();
    generate_builtin_to_str();
    generate_builtin_to_int();
    generate_builtin_str_length();
    generate_builtin_sub_str();
    generate_builtin_ord();
    generate_builtin_chr();
}

static const char* emit_target_symbol_name(Address name_address,
                                           StorageSpecifier storage) {
    // frame specifier(LF, TF, GF): 2 chars
    // _: 1 char,
    // @: 1 char,
    // uint8_t max digit count(255): 3 chars,
    // \0: 1 char
    const size_t additional_space =
        2 + 1 + 1 + 3 + 1;  // compiler will optimize this out anyway
    size_t buf_size = strlen(name_address.as.name->key) + additional_space;
    char* name = calloc(buf_size * sizeof(char), sizeof(char));
    const char* specifier = 0;
    switch (storage) {
        case TF:
            specifier = "TF@";
            break;
        case LF:
            specifier = "LF@";
            break;
        case GF:
            specifier = "GF@";
            break;
        case NONE:
            specifier = "";
            break;
        default:
            specifier = "??";
            break;
    }
    snprintf(name, buf_size, "%s%s_%u", specifier, name_address.as.name->key,
             name_address.as.name->block_id);

    return name;
}

static const char* emit_target_symbol_int_literal(Address int_literal) {
    // int@ (4 chars), 10 digits in Int (10 chars), - (1 char), \0 (1 char)
    const size_t buf_size = 16;
    char* int_buf = calloc(buf_size * sizeof(char), sizeof(char));
    snprintf(int_buf, buf_size, "int@%ld", int_literal.as.constant.as.Int);
    return int_buf;
}

static const char* emit_target_symbol_double_literal(Address double_literal) {
    // float@ (6 chars), 23 digits in double with %a (23 chars), \0 (1 char)
    const size_t buf_size = 30;
    char* double_buf = calloc(buf_size * sizeof(char), sizeof(char));
    snprintf(double_buf, buf_size, "float@%a",
             double_literal.as.constant.as.Double);
    return double_buf;
}

static const char* make_valid_target_string(const char* s) {
    ifj_assert(s != NULL);

    size_t strlen = 0;
    size_t extra_len = 0;

    for (size_t i = 0; s[i] != '\0'; i++) {
        strlen++;
        unsigned char c = (unsigned char)s[i];
        if (c <= 32 || c == 35 || c == 92) {
            extra_len += 3;  // 32 -> \xyz (3 char)
        }
    }

    char* target_str = calloc(strlen + extra_len + 1, sizeof(char));
    if (target_str == NULL) {
        debug_println("Allocation failed, exiting error code with 99");
        exit(99);
    }

    size_t offset = 0;
    for (size_t i = 0; i < strlen; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c <= 32 || c == 35 || c == 92) {
            offset += sprintf(target_str + offset, "\\%.3d", c);
        } else {
            target_str[offset++] = s[i];
        }
    }

    return target_str;
}

static const char* emit_target_symbol_string_literal(Address string_literal) {
    const char* valid_target_string =
        make_valid_target_string(string_literal.as.constant.as.String);
    // string@ (7 chars), \0 (1 char)
    const size_t buf_size = strlen(valid_target_string) + 7 + 1;
    char* string_buf = calloc(buf_size * sizeof(char), sizeof(char));

    snprintf(string_buf, buf_size, "string@%s", valid_target_string);

    return string_buf;
}

static const char* emit_target_symbol_unit_literal() { return "nil@nil"; }

static const char* emit_target_symbol_literal(Address literal) {
    switch (literal.as.constant.kind) {
        case Constant_Int:
            return emit_target_symbol_int_literal(literal);
        case Constant_Double:
            return emit_target_symbol_double_literal(literal);
        case Constant_String:
            return emit_target_symbol_string_literal(literal);
        case Constant_Unit:
            return emit_target_symbol_unit_literal();
        default:
            UNREACHABLE();
            return "??";
    }
}

static const char* emit_target_symbol_temp(Address temp,
                                           StorageSpecifier storage) {
    // frame specifier(LF, TF, GF): 2 chars
    // @: 1 char,
    // %t: 2 chars
    // uint64_t max digit count: 20 chars,
    // \0: 1 char
    const size_t buf_size = 2 + 1 + 2 + 20 + 1;
    char* name = calloc(buf_size * sizeof(char), sizeof(char));
    const char* specifier = 0;
    switch (storage) {
        case TF:
            specifier = "TF";
            break;
        case LF:
            specifier = "LF";
            break;
        case GF:
            specifier = "GF";
            break;
        default:
            specifier = "??";
            break;
    }

    snprintf(name, buf_size, "%s@%%t%lu", specifier, temp.as.temp);

    return name;
}

const char* emit_target_symbol(Address address, StorageSpecifier storage) {
    switch (address.kind) {
        case Addr_Name:
            return emit_target_symbol_name(address, storage);
        case Addr_Constant:
            return emit_target_symbol_literal(address);
        case Addr_Temp:
            return emit_target_symbol_temp(address, storage);
        default:
            UNREACHABLE();
            return "??";
    }
}

static void codegen_emit_implicit_conversion(Instruction instruction) {
    if (instruction.arg1.type == T_DOUBLE && instruction.arg2.type == T_INT) {
        printf("INT2FLOAT %s %s\n", emit_target_symbol(instruction.arg2, LF),
               emit_target_symbol(instruction.arg2, LF));
    }
    if (instruction.arg2.type == T_DOUBLE && instruction.arg1.type == T_INT) {
        printf("INT2FLOAT %s %s\n", emit_target_symbol(instruction.arg1, LF),
               emit_target_symbol(instruction.arg1, LF));
    }
}

void codegen_emit_binary_op(Instruction instruction) {
    ifj_assert(instruction.opcode == Opcode_Binary);

    // I wonder if this is a hack and I should've
    // dont this in IR, or this is okay solution
    switch (instruction.binary_operation) {
        case Op_Add:
        case Op_Sub:
        case Op_Mul:
        case Op_Idiv:
            codegen_emit_implicit_conversion(instruction);
            break;

        default:
            break;
    }
    switch (instruction.binary_operation) {
        case Op_Add:
            // Should be type checked so i can take type
            // of either lhs or rhs
            if (instruction.result.type == T_STRING) {
                printf("CONCAT ");
            } else {
                printf("ADD ");
            }
            break;
        case Op_Sub:
            printf("SUB ");
            break;
        case Op_Mul:
            printf("MUL ");
            break;
        case Op_Idiv:
            printf("IDIV ");
            break;
        case Op_Div:
            printf("DIV ");
            break;
        case Op_Gt:
            printf("GT ");
            break;
        case Op_Gte:
            printf("OR ");
            break;
        case Op_Lt:
            printf("LT ");
            break;
        case Op_Lte:
            printf("OR ");
            break;
        case Op_Eq:
        case Op_Not_Eq:
            printf("EQ ");
            break;
        default:
            debug_println("Compound operation passed");
            exit(99);
    }

    printf("%s %s %s\n", emit_target_symbol(instruction.result, LF),
           emit_target_symbol(instruction.arg1, LF),
           emit_target_symbol(instruction.arg2, LF));

    if (instruction.binary_operation == Op_Not_Eq) {
        printf("NOT %s\n", emit_target_symbol(instruction.result, LF));
    }
}

void codegen_emit_unary_op(Instruction instruction) {
    ifj_assert(instruction.opcode == Opcode_Unary);

    switch (instruction.binary_operation) {
        case Op_Add:
            printf("ADD ");
            break;
        case Op_Sub:
            printf("SUB ");
            break;
        default:
            UNREACHABLE();
            exit(99);
    }

    const char* unary_lit =
        instruction.arg1.type == T_DOUBLE ? "float@0x0p+0" : "int@0";

    printf("%s %s %s\n", emit_target_symbol(instruction.result, LF), unary_lit,
           emit_target_symbol(instruction.arg1, LF));
}

static bool should_copy_implicit_convert(Instruction instruction) {
    bool is_clean_temp = instruction.result.type == T_ANY &&
                         instruction.result.kind == Addr_Temp;
    bool lhs_valid_convert =
        instruction.result.type == T_DOUBLE || is_clean_temp;
    return lhs_valid_convert && instruction.arg1.type == T_INT;
}

void codegen_emit(Instruction instruction) {
    switch (instruction.opcode) {
        case Opcode_Binary:
            codegen_emit_binary_op(instruction);
            break;

        case Opcode_Unary:
            codegen_emit_unary_op(instruction);
            break;

        case Opcode_Copy:
            if (should_copy_implicit_convert(instruction)) {
                printf("INT2FLOAT %s %s\n",
                       emit_target_symbol(instruction.result, LF),
                       emit_target_symbol(instruction.arg1, LF));
            } else {
                printf("MOVE %s %s\n",
                       emit_target_symbol(instruction.result, LF),
                       emit_target_symbol(instruction.arg1, LF));
            }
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

            printf("JUMPIFEQ %s %s bool@false\n", if_true_lbl,
                   emit_target_symbol(instruction.result, LF));
            // printf("JUMP %s\n",if_false_lbl);
        } break;

        case Opcode_Funcall:
            printf("CALL $%s\n", instruction.arg1.as.name->key);
            printf("POPS %s\n", emit_target_symbol(instruction.result, LF));
            break;

        case Opcode_Param:
            printf("PUSHS %s\n", emit_target_symbol(instruction.result, LF));
            break;

        case Opcode_Return:
            if (instruction.result.kind != Addr_None) {
                printf("PUSHS %s\n",
                       emit_target_symbol(instruction.result, LF));
            } else {
                printf("PUSHS nil@nil\n");
            }
            printf("POPFRAME\n");
            printf("RETURN\n");
            break;

        default:
            fprintf(stderr, "Not impelemented yet %d\n", instruction.opcode);
    }
}

void codegen_temp_slot(uint64_t tmp_id) {
    printf("DEFVAR LF@%%t%lu\n", tmp_id);
}

int generate_target_code(IR ir) {
    printf("LABEL $%s\n", ir.function_symbol->key);
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    FunctionSymbolData fun_data = ir.function_symbol->function_data;

    for (size_t i = 0; i < fun_data.params_count; i++) {
        printf("DEFVAR LF@%s_%u\n", fun_data.function_params[i]->key,
               fun_data.function_params[i]->block_id);
    }

    for (size_t i = fun_data.params_count; i > 0; i--) {
        printf("POPS LF@%s_%u\n", fun_data.function_params[i - 1]->key,
               fun_data.function_params[i - 1]->block_id);
    }

    for (uint64_t i = 0; i < ir.ctx->temp_id; i++) {
        codegen_temp_slot(i);
    }

    for (size_t i = 0; i < ir.locals.len; i++) {
        printf("DEFVAR LF@%s\n", ir.locals.names[i].name);
    }

    for (size_t i = 0; i < ir.instructions.len; i++) {
        codegen_emit(ir.instructions.instructions[i]);
    }
    return 0;
}
