// author: Matyas Kotlan
// Year: 2026
// xlogin: xkotlam00
#include <stdlib.h>
#include <string.h>

static size_t hash(const char *str, size_t size) {
    unsigned long h = 5381;
    unsigned char c;
    while ((c = (unsigned char)*str++)) {
        h = ((h << 5) + h) + c;
    }
    return h % size;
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
    return table;
}

//Searches fora symbol by the key, returns pointer if found
SymbolData *st_search(const SymTable *table, const char *key) {
    if (!table || !key){
        return NULL;
    }
    size_t index = hash(key, table->size);
    size_t steps = table->size;
    while (steps--) {
        const SymTableItem *item = table->items + index;
        // Stop - found unused slot
        if (item->state == EMPTY) {
            break;
        }
        // Found
        if (item->state == TAKEN && strcmp(item->data.key, key) == 0) {
            return (SymbolData *)&item->data;
        }
        index++;
        if (index >= table->size) {
            index = 0;
        }
    }
    return NULL;
}