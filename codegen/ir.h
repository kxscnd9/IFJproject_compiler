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

typedef enum AddressKind {
    Addr_None = 0,
    Addr_Name,
    Addr_Constant,
    Addr_Temp,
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
    } as;
} Address;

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
} BinaryOperation;

// Representation of a TAC Quadruplet
typedef struct Instruction {
    Opcode opcode;
    BinaryOperation binary_operation;
    Address result, arg1, arg2;
} Instruction;

typedef struct IR {
    SymbolData* function_symbol;
    IR_Context ctx;

    Instruction* instructions;
    size_t ist_len;
    size_t ist_cap;
} IR;

#endif//IR_H__
