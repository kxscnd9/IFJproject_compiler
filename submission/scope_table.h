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

/**
 * ScopeTable constructor
 *
 * @return New ScopeTable
 * @return ScopTable(0) on allocation failure
 */
ScopeTable scope_table_create();

/**
 * Creates new `SymTable` and pushes it to the stack
 * creating lexical scoping by incrementing `block_id`
 *
 * @return New SymTable for current scope
 * @return NULL on allocation failure
 */
SymTable* scope_table_enter_scope(ScopeTable* st);

/**
 * Pops current local scope and does NOT return it.
 * As for it to not be accidentally freed breaking link
 * to enclosing scopes .AST keeps symtables for
 * semantic analysis and target code generation
 */
void scope_table_exit_scope(ScopeTable* st);

/**
 * Walks the chain of lexical scopes and returns the most
 * outre scope, containing function symbols
 *
 * @return Outer most SymTable
 */
SymTable* scope_table_get_global_scope(ScopeTable* st);

/**
 * Tries to declare `symbol` in the current lexical scope
 * if symbol with the same name exists in the scope
 * signals failure (redefinition of symbol)
 *
 * @return 0 if `symbol` was successfully declared
 * @return 1 if symbol with the same key as `symbol` already exists
 */
int scope_table_declare(ScopeTable* st, SymbolData* symbol);

/**
 * Tries to declare `symbol` in `given_scope` if symbol
 * with the same name exists in `given_scope` signals failure
 *
 * @return 0 if `symbol` was successfully declared
 * @return 1 if symbol with the same key as `symbol` already exists
 */
int scope_table_declare_in_scope(ScopeTable* st, SymTable* given_scope,
                                 SymbolData* symbol);

/**
 * Checks wether symbol with key `key`
 * is declared in current scope or any enclosing scope
 *
 * @return Symbol* if symbol with such key is declared
 * @return NULL if no symbol with such key is found
 */
SymbolData* scope_table_is_declared(ScopeTable* st, const char* key);

/**
 * Checks wether symbol with key `key` is declared ONLY in current scope
 *
 * @return Symbol* if symbol with such key is declared
 * @return NULL if no symbol with such key is found
 */
SymbolData* scope_table_is_declared_in_current_scope(ScopeTable* st,
                                                     const char* key);

/**
 * Checks wether symbol with key `key` is declared in `given_scope`
 *
 * @return Symbol* if symbol with such key is declared
 * @return NULL if no symbol with such key is found
 */
SymbolData* scope_table_is_declared_in_scope(SymTable* given_scope,
                                             const char* key);
