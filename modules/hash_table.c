#include "../includes/hash_table.h"

// Creates a new vector with the specified initial capacity
Vector *vector_create(size_t initial_capacity) {
    Vector *v = malloc(sizeof(Vector));
    v->items = malloc(initial_capacity * sizeof(void*));
    v->size = 0;
    v->capacity = initial_capacity;
    return v;
}

// Adds an item to the end of the vector, resizing if necessary
void vector_push_back(Vector *v, void *item) {
    if (v->size == v->capacity) {
        v->capacity *= 2;
        v->items = realloc(v->items, v->capacity * sizeof(void*));
    }
    v->items[v->size++] = item;
}

// Frees the memory allocated for the vector
void vector_free(Vector *v) {
    free(v->items);
    free(v);
}

// Hash function (djb2) to generate a hash value for a given string
unsigned long hash(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash;
}

// Creates a new hash table with the specified initial size
HashTable *hash_table_create(size_t initial_size) {
    HashTable *table = malloc(sizeof(HashTable));
    table->buckets = malloc(initial_size * sizeof(Vector*));
    for (size_t i = 0; i < initial_size; i++) {
        table->buckets[i] = vector_create(2); // Small initial bucket size
    }
    table->size = initial_size;
    table->count = 0;
    return table;
}

// Resizes the hash table to a new size and rehashes all elements
void hash_table_resize(HashTable *table, size_t new_size) {
    Vector **new_buckets = malloc(new_size * sizeof(Vector*));
    for (size_t i = 0; i < new_size; i++) {
        new_buckets[i] = vector_create(2);
    }

    // Rehash all elements into the new buckets
    for (size_t i = 0; i < table->size; i++) {
        Vector *bucket = table->buckets[i];
        for (size_t j = 0; j < bucket->size; j++) {
            HashNode *node = bucket->items[j];
            unsigned long new_index = hash(node->key) % new_size;
            vector_push_back(new_buckets[new_index], node);
        }
        vector_free(bucket);
    }

    free(table->buckets);
    table->buckets = new_buckets;
    table->size = new_size;
}

// Inserts a key-value pair into the hash table
bool hash_table_insert(HashTable *table, const char *key, void *data) {
    // Resize the table if the load factor exceeds the threshold
    if ((double)table->count / table->size > LOAD_FACTOR) {
        hash_table_resize(table, table->size * 2);
    }

    unsigned long index = hash(key) % table->size;
    Vector *bucket = table->buckets[index];

    // Check if the key already exists in the bucket
    for (size_t i = 0; i < bucket->size; i++) {
        HashNode *node = bucket->items[i];
        if (strcmp(node->key, key) == 0) {
            // Update the existing key's value - don't free old data
            node->data = data;
            return true;  // Successfully updated
        }
    }

    // Create a new node for the key-value pair
    HashNode *new_node = malloc(sizeof(HashNode));
    if (!new_node) return false;  // Memory allocation failed
    
    new_node->key = strdup(key);
    if (!new_node->key) {
        free(new_node);
        return false;  // Memory allocation failed
    }
    
    new_node->data = data;
    vector_push_back(bucket, new_node);
    table->count++;
    return true;  // Successfully inserted
}

// Looks up a value in the hash table by its key
void *hash_table_lookup(HashTable *table, const char *key) {
    unsigned long index = hash(key) % table->size;
    Vector *bucket = table->buckets[index];

    // Search for the key in the bucket
    for (size_t i = 0; i < bucket->size; i++) {
        HashNode *node = bucket->items[i];
        if (strcmp(node->key, key) == 0) {
            return node->data;
        }
    }
    return NULL; // Key not found
}

// Removes a key-value pair from the hash table
bool hash_table_remove(HashTable *table, const char *key) {
    unsigned long index = hash(key) % table->size;
    Vector *bucket = table->buckets[index];

    // Search for the key in the bucket
    for (size_t i = 0; i < bucket->size; i++) {
        HashNode *node = bucket->items[i];
        if (strcmp(node->key, key) == 0) {
            // Free the memory allocated for the node
            free(node->key);
            free(node->data);
            free(node);

            // Remove the node from the vector
            if (i != bucket->size - 1) {
                bucket->items[i] = bucket->items[bucket->size - 1];
            }
            bucket->size--;
            table->count--;
            return true;
        }
    }
    return false; // Key not found
}

// Frees the memory allocated for the hash table
void hash_table_free(HashTable *table) {
    if (!table) return;
    
    for (size_t i = 0; i < table->size; i++) {
        Vector *bucket = table->buckets[i];
        if (bucket) {
            for (size_t j = 0; j < bucket->size; j++) {
                HashNode *node = bucket->items[j];
                if (node) {
                    free(node->key);  // Only free strdup'd keys
                    // Don't free node->data - it might be stack allocated
                    free(node);
                }
            }
            vector_free(bucket);
        }
    }
    free(table->buckets);
    free(table);
}
