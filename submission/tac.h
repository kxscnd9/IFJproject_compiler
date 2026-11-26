/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 16-11-2026
 */

#ifndef TAC_H__
#define TAC_H__

#include <stdint.h>

#include "symtable.h"

/**
 * Assert macro for ifj compiler project
 * used to assert the state of the program
 * like validity of passed arguments.
 *
 * when assertion failes, the macro calls
 * exit with code 99, meaning internal compiler error
 */
#define ifj_assert(_e, ...)                                           \
    if (!(_e)) {                                                      \
        fprintf(stderr, "assertion failed (%s.c): " __VA_ARGS__ "\n", \
                __func__);                                            \
        exit(99);                                                     \
    }

#define debug_println(msg) fprintf(stderr, "%s %s\n", __func__, (msg));

// Three Address Code (TAC) Intermediate Representation
// Heavily inspired by chapter 6 in the dragon Compiler book

typedef enum AddressKind {
    Addr_None = 0,
    Addr_Name,
    Addr_Constant,
    Addr_Temp,
    Addr_Label,  // Helper
} AddressKind;

typedef enum ConstantKind {
    Constant_Int,
    Constant_Double,
    Constant_String,
    Constant_Unit,  // Idk if this is necessary
} ConstantKind;

typedef struct AddressConstant {
    ConstantKind kind;
    union {
        int64_t Int;
        double Double;
        char* String;
    } as;
} AddressConstant;

typedef struct Address {
    AddressKind kind;
    DataType type;
    union {
        SymbolData* name;
        AddressConstant constant;
        uint64_t temp;
        uint64_t label;
    } as;
} Address;

Address address_name(SymbolData* name_symbol);
Address address_int_constant(int32_t int_constant);
Address address_double_constant(double double_constant);
Address address_string_constant(char* string_constant);
Address address_unit_constant();
Address address_temp(uint64_t temp_number);
Address address_label(uint64_t label_id);

void address_print(Address address);

typedef enum Opcode {
    Opcode_None = 0,
    Opcode_Binary,
    Opcode_Unary,
    Opcode_Copy,
    Opcode_Label,
    Opcode_Uncond_Jmp,
    Opcode_Cond_Jmp,
    Opcode_Funcall,
    Opcode_Param,
    Opcode_Return,
} Opcode;

typedef enum BinaryOperation {
    Op_None = 0,
    Op_Add,
    Op_Sub,
    Op_Mul,
    Op_Idiv,
    Op_Div,
    Op_Gt,
    Op_Gte,
    Op_Lt,
    Op_Lte,
    Op_Eq,
    Op_Not_Eq,
    Op_Not,
} BinaryOperation;

// Representation of a TAC Quadruplet
typedef struct Instruction {
    Opcode opcode;
    BinaryOperation binary_operation;
    Address result, arg1, arg2;
} Instruction;

Instruction instruction_binary(Address result, BinaryOperation op, Address arg1,
                               Address arg2);
// NOTE (Filip Nyahay, 24-11-2026): BinaryOperation enum name
// is kind of misleading, since its also used for unary operation
Instruction instruction_unary(Address result, BinaryOperation op, Address arg1);
Instruction instruction_copy(Address dest, Address source);
Instruction instruction_label(Address lbl);
Instruction instruction_uncond_jmp(Address lbl);
Instruction instruction_cond_jmp(Address cond, Address if_true_label,
                                 Address if_false_lbl);
Instruction instruction_funcall(Address result, Address fun_name,
                                Address param_count);
Instruction instruction_param(Address param, Address param_name);
Instruction instruction_return(Address value);

void instruction_print(Instruction instruction);

#endif  // TAC_H__
