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

SymTable* scope_table_get_global_scope(ScopeTable* st);

int scope_table_declare(ScopeTable* st, SymbolData* symbol);

int scope_table_declare_in_scope(ScopeTable* st, SymTable* given_scope,
                                 SymbolData* symbol);

SymbolData* scope_table_is_declared(ScopeTable* st, const char* key);

SymbolData* scope_table_is_declared_in_current_scope(ScopeTable* st,
                                                     const char* key);

SymbolData* scope_table_is_declared_in_scope(SymTable* given_scope,
                                             const char* key);

void scope_table_test();
