// author: Matyas Kotlan
// Year: 2026
// xlogin: xkotlam00
#include <stdlib.h>
#include "symtable.h"
#include <string.h>
#include <stdio.h>

SymbolData* symbol_new(char* key, SymbolType stype, DataType dtype)
{
    SymbolData* s = malloc(sizeof(SymbolData));
    if (s == NULL) {
        return NULL;
    }
    s->key = key;
    s->sym_type = stype;
    s->data_type = dtype;

    return s;
}

SymbolData* function_symbol_new(char* key, SymbolType stype, DataType dtype, FunctionSymbolData data)
{
    SymbolData* s = malloc(sizeof(SymbolData));
    if (s == NULL) {
        return NULL;
    }
    s->key = key;
    s->sym_type = stype;
    s->data_type = dtype;
    s->function_data = data;

    return s;
}

// DJB2 hash function
static size_t hash(const char *str, size_t size) {
    unsigned long h = 5381;
    unsigned char c;
    while ((c = (unsigned char)*str++)) {
        h = ((h << 5) + h) + c;
    }
    return h % size;
}

// Insert symbol into hash table, returns true if successful, false if table is full
static bool place(SymTableItem **items, size_t size, SymTableItem *item) {
    size_t idx = hash(item->data.key, size);
    for (size_t n = 0; n < size; n++) {
        if (items[idx] == NULL) {
            items[idx] = item;
            return true;
        }
        if (items[idx]->state == DELETED) {
            free(items[idx]);
            items[idx] = item;
            return true;
        }
        idx = (idx + 1) % size;
    }
    return false;
}

//Resize the hash table to a new size, rehashing all existing items
static bool st_expand(SymTable *table, size_t new_size) {
    SymTableItem **new_items = calloc(new_size, sizeof(SymTableItem *));
    if (!new_items) {
        return false;
    }
    // Rehashin g all items
    for (size_t i = 0; i < table->size; i++) {
        SymTableItem *it = table->items[i];
        if (it->state == TAKEN) {
            place(new_items, new_size, it);
        }
    }
    free(table->items);
    table->items = new_items;
    table->size = new_size;
    return true;
}

// Creates new symbol table, if no size then 101
SymTable *st_create(size_t initial_size) {
    size_t real_size = 101; // prime num - initial capacity
    if(initial_size > 0) {
        real_size = initial_size;
    }
    SymTable *table = malloc(sizeof(SymTable));
    if (!table) {
        return NULL;
    }
    table->items = calloc(real_size, sizeof(SymTableItem *));
    if (!table->items) {
        free(table);
        return NULL;
    }
    table->size = real_size;
    table->count = 0;
    table->parent = NULL; // Initialize pointer parent
    table->block_id = 0;   // Initialize block ID
    return table;
}

//Searches fora symbol by the key, returns pointer if found
SymbolData *st_search(const SymTable *table, const char *key) {
    if (!table || !key){
        return NULL;
    }
    size_t index = hash(key, table->size);
    for (size_t steps = 0; steps < table->size; steps++) {
        SymTableItem *item = table->items[index];
        // Stop
        if (item == NULL) {
            return NULL;
        }
        if (item->state == TAKEN && strcmp(item->data.key, key) == 0) {
            return &item->data;
        }
        index = (index + 1) % table->size;
    }
    return NULL;
}

// Inserts new symboll into the table, key exists = returns false
bool st_insert(SymTable *table, const SymbolData *symbol) {
    if (!table || !symbol || !symbol->key) {
        return false;
    }
    // Key already exists --> fail
    if (st_search(table, symbol->key)) {
        return false;
    }
    // Update the table size if load factor > 75%
    if ((double)(table->count + 1) / (double)table->size > 0.75){
        st_expand(table, table->size * 2 + 1);
    }
    if (table->count >= table->size) {
        return false;
    }
    SymTableItem *item = malloc(sizeof(SymTableItem));
    if (!item) {
        return false;
    }
    // Copy
    size_t len = strlen(symbol->key) + 1;
    char *copy = malloc(len);
    if (!copy){
        free(item);
        return false;
    }
    memcpy(copy, symbol->key, len);
    item->data.key = copy;
    item->data.sym_type = symbol->sym_type;
    item->data.data_type = symbol->data_type;
    item->data.block_id = symbol->block_id;
    item->data.param_count = symbol->param_count;
    item->state = TAKEN;

    if (!place(table->items, table->size, item)) {
        free(copy);
        free(item);
        return false;
    }
    table->count++;
    return true;
}

// Deletes a symbol from the table by its key, return trie if found and deleted
bool st_delete(SymTable *table, const char *key) {
    if (!table || !key) {
        return false;
    }
    // hash postion for the key
    size_t pos = hash(key, table->size);
    for (size_t i = 0; i < table->size; i++) {
        SymTableItem *slot = table->items[pos];
        if (slot == NULL) {
            return false;
        }
        if (slot->state == TAKEN && strcmp(slot->data.key, key) == 0) {
            free(slot->data.key);
            slot->data.key = NULL;
            slot->state = DELETED;
            table->count--;
            return true;
        }
        pos = (pos + 1) % table->size;
    }
    return false;
}

// Frees the whole symbol table and ll allocated entries
void st_destroy(SymTable *table) {
    if (!table) {
        return;
    }
    for (size_t i = 0; i < table->size; i++){
        SymTableItem *it = table->items[i];
        if (!it) {
            continue;
        }
        if (it->state == TAKEN) {
            free(it->data.key);
        }
        free(it);
    }
    free(table->items);
    free(table);
}

static const char* symbol_type_to_str[] = {
    [S_VAR]   = "VAR",
    [S_FUNC]  = "FUNCTION",
    [S_PARAM] = "PARAMETER",
};

static const char* symbol_data_type_to_str[] = {
    [T_INT]      = "Int",
    [T_DOUBLE]   = "Double",
    [T_STRING]   = "String",
    [T_UNIT]     = "Unit",
    [T_INFERRED] = "[to infer]",
};

static void symbol_dump(SymbolData symbol) {
    printf("[%s]: %s : %s (block %u",
            symbol_type_to_str[symbol.sym_type],
            symbol.key,
            symbol_data_type_to_str[symbol.data_type],
            (unsigned)symbol.block_id
    );
    if (symbol.sym_type == S_FUNC) {
        printf(", params %zu", symbol.param_count);
    }
    printf(")\n");
}

void st_dump(SymTable *table) {
    for (size_t i = 0; i < table->size; i++) {
        if (table->items[i] && table->items[i]->state == TAKEN) {
            symbol_dump(table->items[i]->data);
        }
    }
}
