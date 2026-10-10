// author: Matyas Kotlan
//xlogin: xkotlam00
// Year: 2026
#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>

// Type of symbol(variable or function)
typedef enum { S_VAR, S_FUNC } SymbolType;
// Type of data (int, float, string, void)
typedef enum { T_INT, T_FLOAT, T_STRING, T_VOID } DataType;

// Symbol data stored in table
typedef struct {
    char *key;
    SymbolType sym_type;
    DataType data_type;
} SymbolData;

// Slot state
typedef enum {EMPTY = 0, TAKEN, DELETED } SlotStatus;

// Item in the symbol table
typedef struct {
    SymbolData data;
    SlotStatus state;
} SymTableItem;

// Symbol table structure
typedef struct {
    SymTableItem *items;
    size_t size;
    size_t count;
} SymTable;

SymTable *st_create(size_t initial_size);
bool st_insert(SymTable *table, const char *key, SymbolType sym_type, DataType data_type);
SymbolData *st_search(const SymTable *table, const char *key);
bool st_delete(SymTable *table,  const char *key);
void st_destroy();

#endif