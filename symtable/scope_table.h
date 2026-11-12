/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Date: 12.11.2026
 */

#include "symtable.h"

typedef struct {
    SymTable* stack;
    size_t block_id;
} ScopeTable;

ScopeTable scope_table_create();

SymTable* scope_table_enter_scope(ScopeTable* st);

void scope_table_exit_scope(ScopeTable* st);

int scope_table_insert(ScopeTable* st,
        const char* symbol_name, SymbolType symbol_type, DataType data_type);

SymbolData* scope_table_search(ScopeTable* st, const char* key);
