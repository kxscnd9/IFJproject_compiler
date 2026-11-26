// author: Matyas Kotlan, Filip Nyahay
// xlogin: xkotlam00, xnyahaf00
// Year: 2026

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Type of symbol(variable or function)
typedef enum { S_VAL, S_VAR, S_FUNC, S_PARAM } SymbolType;
// Type of data (int, float, string, void)
typedef enum {
    T_ANY = 0,
    T_INT,
    T_DOUBLE,
    T_STRING,
    T_UNIT,
    T_INFERRED,
    T_BOOL,
    T_ERROR
} DataType;

typedef struct SymbolData SymbolData;

typedef struct FunctionSymbolData {
    SymbolData** function_params;
    size_t params_count;
} FunctionSymbolData;

// Symbol data stored in table
struct SymbolData {
    char* key;
    SymbolType sym_type;
    DataType data_type;
    uint8_t block_id;

    FunctionSymbolData function_data;
};

SymbolData* symbol_new(char* key, SymbolType stype, DataType dtype);

SymbolData* function_symbol_new(char* key, DataType dtype,
                                FunctionSymbolData data);

// Slot state
// typedef enum {EMPTY = 0, TAKEN, DELETED } SlotStatus;

// Item in the symbol table
/* typedef struct {
    SymbolData data;
    SlotStatus state;
} SymTableItem; */

// Symbol table structure
typedef struct SymTable {
    SymbolData** items;  // Array of pointers to items
    size_t size;
    size_t count;
    struct SymTable* parent;  // pointer to parent
    int block_id;             // number of the block this table  belongs to
} SymTable;

// There are more comments in the code of functions
// Create a new symbol table with given size
SymTable* st_create(size_t initial_size);
// Insert new symbol into the table
bool st_insert(SymTable* table, SymbolData* symbol);
// Search for a symbol by key in this table
SymbolData* st_search(const SymTable* table, const char* key);
// Delete a symbol by key
bool st_delete(SymTable* table, const char* key);
// Free the symbol table and its contents
void st_destroy(SymTable* table);

void st_dump(SymTable* table);

#endif
