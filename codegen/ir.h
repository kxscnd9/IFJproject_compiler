/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Created: 14-11-2026
 */

#ifndef IR_H__
#define IR_H__

#include <stdint.h>

#include "../symtable/symtable.h"

// Three Address Code (TAC) Intermediate Representation
// Heavily inspired by chapter 6 in the dragon Compiler book

typedef struct IR IR;
typedef struct IR_Context IR_Context;

typedef enum AddressKind {
    Addr_None = 0,
    Addr_Name,
    Addr_Constant,
    Addr_Temp,
    Addr_Label, // Helper
} AddressKind;

typedef enum ConstantKind {
    Constant_Int,
    Constant_Double,
    Constant_String,
    Constant_Unit, // Idk if this is necessary
} ConstantKind;

typedef struct AddressConstant {
    ConstantKind kind;
    union {
        int32_t Int;
        double Double;
        char* String;
    } as;
} AddressConstant;

typedef struct Address {
    AddressKind kind;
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
Address address_temp(IR_Context* ctx);
Address address_label(IR_Context* ctx);

typedef struct IR_Context {
    uint64_t temp_id;
    uint64_t label_id;
} IR_Context;

typedef enum Opcode {
    Opcode_None = 0,
    Opcode_Binary,
    Opcode_Copy,
    Opcode_Label,
    Opcode_Uncond_Jmp,
    Opcode_Cond_Jmp,
    Opcode_Funcall,
    Opcode_Param,
} Opcode;

typedef enum BinaryOperation {
    Op_None = 0,
    Op_Add,
    Op_Sub,
    Op_Mul,
    Op_Div,
    Op_Gt, // Op_Gte shouldnt be necessary since it lowers to Gt Eq
    Op_Lt, // Lte same as Gte
    Op_Eq, // Not_Eq same ast Gte, Lte shoudl be Eq Not
    Op_Not,
} BinaryOperation;

// Representation of a TAC Quadruplet
typedef struct Instruction {
    Opcode opcode;
    BinaryOperation binary_operation;
    Address result, arg1, arg2;
} Instruction;

Instruction instruction_binary(Address result, BinaryOperation op, Address arg1, Address arg2);
Instruction instruction_copy(Address dest, Address source);
Instruction instruction_label(Address lbl);
Instruction instruction_uncond_jmp(Address lbl);
Instruction instruction_cond_jmp(Address cond, Address if_true_label, Address if_false_lbl);
Instruction instruction_funcall(Address result, Address fun_name, Address param_count);
Instruction instruction_param(Address param);

typedef struct IR {
    SymbolData* function_symbol;
    IR_Context ctx;

    Instruction* instructions;
    size_t len;
    size_t cap;
} IR;

#endif//IR_H__
