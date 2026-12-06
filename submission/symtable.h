// author: Matyas Kotlan, Filip Nyahay
// xlogin: xkotlam00, xnyahaf00
// Year: 2026

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Type of symbol
typedef enum { S_VAL, S_VAR, S_FUNC, S_PARAM } SymbolType;
// Type of data (T_INFERERD = still to be inferred)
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

// Extra data of a function symbol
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

// Allocate a new symbol, tke key is not copied
SymbolData* symbol_new(char* key, SymbolType stype, DataType dtype);

// Same as symbol_new, but for S_FUNC
SymbolData* function_symbol_new(char* key, DataType dtype,
                                FunctionSymbolData data);

// Symbol table of one block
typedef struct SymTable {
    SymbolData** items;       // Array of pointers to items
    size_t size;              // number of slots
    size_t count;             // number of stored symbols
    struct SymTable* parent;  // pointer to parent
    int block_id;             // number of the block
} SymTable;

// There are more comments in the code of functions
// Create a new symbol table with given size (default size if 0)
SymTable* st_create(size_t initial_size);
// Insert an allocated symbol, no copy. The tble owns it and key. Returns false
// on NULL argument or duplicate key in table.
bool st_insert(SymTable* table, SymbolData* symbol);
// Search for a symbol by key in this table
SymbolData* st_search(const SymTable* table, const char* key);
// Delete a symbol by key
bool st_delete(SymTable* table, const char* key);
// Free the symbol table and its contents
void st_destroy(SymTable* table);
// Print all symbols
void st_dump(SymTable* table);

#endif
