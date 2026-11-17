/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Date: 12.11.2026
 */

#include <stdio.h>
#include <assert.h>

#include "scope_table.h"
#include "symtable.h"

#define INITIAL_CAP 101

ScopeTable scope_table_create()
{
    ScopeTable res = {0};
    SymTable* base = st_create(INITIAL_CAP);
    if (base == NULL) {
        fprintf(stderr, "Failed to allocate memory for symtable\n");
        return res;
    }

    base->parent = NULL;
    res.stack = base;
    res.block_id = 0;

    return res;
}

SymTable* scope_table_enter_scope(ScopeTable* st)
{
    assert(st != NULL && "ScopeTable must not be NULL");

    SymTable* new_table = st_create(INITIAL_CAP);
    if (new_table == NULL) {
        fprintf(stderr, "Failed to allocate memory for symtable\n");
        return NULL;
    }

    st->block_id++;
    new_table->block_id = st->block_id;

    new_table->parent = st->stack;
    st->stack = new_table;

    return new_table;
}

void scope_table_exit_scope(ScopeTable* st)
{
    assert(st != NULL && "ScopeTable must not be NULL");
    assert(st->stack != NULL && "Cant exit from empty scope table");

    SymTable* parent = st->stack->parent;
    st->stack = parent;
}

int scope_table_declare(ScopeTable* st, SymbolData* symbol)
{
    assert(st != NULL && "ScopeTable must not be NULL");

    bool ok = st_insert(st->stack, symbol);
    if (ok != true) {
        return -1; // Key already exists
    }
    return 0;
}

SymbolData* scope_table_is_declared(ScopeTable* st, const char* key)
{
    assert(st != NULL && "ScopeTable must not be NULL");
    assert(key != NULL && "Cant lookup for NULL key");

    for (SymTable* scope = st->stack; scope != NULL; scope = scope->parent) {
        SymbolData* symbol = st_search(st->stack, key);
        if (symbol != NULL) {
            return symbol;
        }
    }

    return NULL;
}

void scope_table_dump(ScopeTable* st)
{
    SymTable* stack = st->stack;
    while (stack != NULL) {
        printf("St:%d\n", stack->block_id);
        st_dump(stack);
        stack = stack->parent;
    }
}

void scope_table_test() {
    // ScopeTable st = scope_table_create();
    // scope_table_insert(&st, "x0", S_VAR, T_INT);
    // scope_table_insert(&st, "foo_0", S_FUNC, T_DOUBLE);
    // SymTable* b1 = scope_table_enter_scope(&st);
    // scope_table_insert(&st, "x1", S_VAR, T_INT);
    // scope_table_insert(&st, "foo_1", S_FUNC, T_DOUBLE);
    // SymTable* b2 = scope_table_enter_scope(&st);
    // scope_table_insert(&st, "x2", S_VAR, T_INT);
    // scope_table_insert(&st, "foo_2", S_FUNC, T_DOUBLE);
    //
    // scope_table_dump(&st);
    // printf("________\n");
    //
    // scope_table_exit_scope(&st);
    // scope_table_insert(&st, "bar", S_FUNC, T_DOUBLE);
    //
    // scope_table_dump(&st);
}
