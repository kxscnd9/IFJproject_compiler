// author: Matyas Kotlan
// Year: 2026
// xlogin: xkotlam00
#include <stdlib.h>
#include "symtable.h"
#include <string.h>
#include <stdio.h>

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
static bool place(SymTableItem *items, size_t size, char *key, SymbolType sym_type, DataType data_type, uint8_t block_id, size_t param_count) {
    size_t idx = hash(key, size);
    for (size_t n = 0; n < size; n++) {
        if (items[idx].state != TAKEN) {
            items[idx].data.key = key;
            items[idx].data.sym_type = sym_type;
            items[idx].data.data_type = data_type;
            items[idx].data.block_id = block_id;
            items[idx].data.param_count = param_count;
            items[idx].state = TAKEN;
            return true;
        }
        idx = (idx + 1) % size;
    }
    return false;
}

//Resize the hash table to a new size, rehashing all existing items
static bool st_expand(SymTable *table, size_t new_size) {
    SymTableItem *new_items = calloc(new_size, sizeof(SymTableItem));
    if (!new_items) {
        return false;
    }
    // Rehashin g all items
    for (size_t i = 0; i < table->size; i++) {
        SymTableItem *it = &table->items[i];
        if (it->state == TAKEN) {
            place(new_items, new_size, it->data.key, it->data.sym_type, it->data.data_type, it->data.block_id, it->data.param_count);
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
    table->items = calloc(real_size, sizeof(SymTableItem));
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
    const SymTable *current = table;
    while (current) {
        size_t index = hash(key, current->size);
        size_t steps = current->size;
        while (steps--) {
            const SymTableItem *item = current->items + index;
            // Stop - found unused slot
            if (item->state == EMPTY) {
                break;
            }
            // Found
            if (item->state == TAKEN && strcmp(item->data.key, key) == 0) {
                return (SymbolData *)&item->data;
            }
            index++;
            if (index >= current->size) {
                index = 0;
            }
        }
        current = current->parent;
    }
    return NULL;
}

// Inserts new symboll into the table, key exists = returns false
bool st_insert(SymTable *table, const char *key, SymbolType sym_type, DataType data_type){
    if (!table || !key) {
        return false;
    }
    // Check if the key already exists
    size_t check_idx = hash(key, table->size);
    size_t check_steps = table->size;
    while (check_steps--) {
        const SymTableItem *item = table->items + check_idx;
        if (item->state == EMPTY) {
            break;
        }
        if (item->state == TAKEN && strcmp(item->data.key, key) == 0) {
            return false;
        }
        check_idx = (check_idx + 1) % table->size;
    }
    // Update the table size if load factor > 75%
    if ((double)(table->count + 1) / (double)table->size > 0.75){
        st_expand(table, table->size * 2 + 1);
    }
    if (table->count >= table->size) {
        return false;
    }
    // Copy
    size_t len = strlen(key) + 1;
    char *copy = malloc(len);
    if (!copy){
        return false;
    }
    memcpy(copy, key, len);
    bool ok = place(table->items, table->size, copy, sym_type, data_type, 0, 0);
    if (ok) {
        table->count++;
    } else {
        free(copy);
    }
    return ok;
}

// Deletes a symbol from the table by its key, return trie if found and deleted
bool st_delete(SymTable *table, const char *key) {
    if (!table || !key) {
        return false;
    }
    // hash postion for the key
    size_t pos = hash(key, table->size);
    bool removed = false;
    for (size_t i = 0; i < table->size && !removed; i++) {
        SymTableItem *slot = &table->items[pos];
        switch (slot->state) {
            case EMPTY :
                return false;
            case TAKEN:
                if (strcmp(slot->data.key, key) == 0) {
                    free(slot->data.key);
                    slot->data.key = NULL;
                    slot->state = DELETED;
                    table->count--;
                    removed = true;
                }
                break;
            case DELETED:
            default:
                break;
        }
        pos = (pos + 1) % table->size;
    }
    return removed;
}

// Frees the whole symbol table and ll allocated entries
void st_destroy(SymTable *table) {
    if (!table) {
        return;
    }
    for (size_t i = 0; i < table->size; i++){
        if (table->items[i].state == TAKEN) {
            free(table->items[i].data.key);
        }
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
        if (table->items[i].state == TAKEN) {
            symbol_dump(table->items[i].data);
        }
    }
}
