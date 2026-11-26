/**
 * Author: Filip Nyahay
 * xlogin: xnyahaf00
 * Date: 12.11.2026
 */

#include "scope_table.h"

#include <assert.h>
#include <stdio.h>

#include "symtable.h"

#define INITIAL_CAP 101

ScopeTable scope_table_create() {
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

SymTable* scope_table_enter_scope(ScopeTable* st) {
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

void scope_table_exit_scope(ScopeTable* st) {
    assert(st != NULL && "ScopeTable must not be NULL");
    assert(st->stack != NULL && "Cant exit from empty scope table");

    SymTable* parent = st->stack->parent;
    st->stack = parent;
}

SymTable* scope_table_get_global_scope(ScopeTable* st) {
    SymTable* res = st->stack;
    while (res->parent != NULL) {
        res = res->parent;
    }
    return res;
}

static int scope_table_insert(SymTable* symtab, SymbolData* symbol,
                              size_t block_id) {
    assert(symtab != NULL && "Cant insert into NULL table");
    assert(symbol != NULL && "Cant insert NULL symbol");

    symbol->block_id = block_id;
    bool ok = st_insert(symtab, symbol);
    if (ok != true) {
        return 1;
    }
    return 0;
}

int scope_table_declare(ScopeTable* st, SymbolData* symbol) {
    assert(st != NULL && "ScopeTable must not be NULL");

    return scope_table_insert(st->stack, symbol, st->block_id);
}

int scope_table_declare_in_scope(ScopeTable* st, SymTable* given_scope,
                                 SymbolData* symbol) {
    assert(given_scope != NULL && "Scope must not be NULL");

    return scope_table_insert(given_scope, symbol, st->block_id);
}

SymbolData* scope_table_is_declared(ScopeTable* st, const char* key) {
    assert(st != NULL && "ScopeTable must not be NULL");
    assert(key != NULL && "Cant lookup for NULL key");

    for (SymTable* scope = st->stack; scope != NULL; scope = scope->parent) {
        SymbolData* symbol = st_search(scope, key);
        if (symbol != NULL) {
            return symbol;
        }
    }

    return NULL;
}

SymbolData* scope_table_is_declared_in_current_scope(ScopeTable* st,
                                                     const char* key) {
    assert(st != NULL && "ScopeTable must not be NULL");
    assert(key != NULL && "Cant lookup for NULL key");

    return st_search(st->stack, key);
}

SymbolData* scope_table_is_declared_in_scope(SymTable* given_scope,
                                             const char* key) {
    assert(given_scope != NULL && "Scope must not be NULL");
    assert(key != NULL && "Cant lookup for NULL key");

    return st_search(given_scope, key);
}

void scope_table_dump(ScopeTable* st) {
    SymTable* stack = st->stack;
    while (stack != NULL) {
        printf("St:%d\n", stack->block_id);
        st_dump(stack);
        stack = stack->parent;
    }
}

void scope_table_test() {
    // ScopeTable st = scope_table_create();
    // SymbolData s1 = {.key = "x0", .sym_type = S_VAR, .data_type = T_INT};
    // scope_table_declare(&st, &s1);
    // SymTable* b1 = scope_table_enter_scope(&st);
    // SymbolData* s1_vld = scope_table_is_declared(&st, "x0");
    // if (s1_vld == NULL) {
    //     fprintf(stderr, "failed to do nested lookup\n");
    //     return;
    // }
    //
    // scope_table_dump(&st);
}
