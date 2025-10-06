#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

// Initial capacity of the hash table
#define INITIAL_CAPACITY 16
// Load factor threshold for resizing
#define LOAD_FACTOR 0.75

// Vector implementation for dynamic arrays
typedef struct {
    void **items;       // Array of items
    size_t size;        // Current number of items
    size_t capacity;    // Maximum capacity
} Vector;

// Create a new vector with the given initial capacity
Vector *vector_create(size_t initial_capacity);
// Add an item to the end of the vector
void vector_push_back(Vector *v, void *item);
// Free the memory allocated for the vector
void vector_free(Vector *v);

// Hash table node structure
typedef struct {
    char *key;          // Key (dynamically allocated string)
    void *data;         // Associated data (dynamically allocated)
} HashNode;

// Hash table structure
typedef struct {
    Vector **buckets;   // Array of vectors (buckets for chaining)
    size_t size;        // Number of buckets
    size_t count;       // Number of elements in the table
} HashTable;

// Hash function to compute a hash value for a string
unsigned long hash(const char *str);
// Create a new hash table with the given initial size
HashTable *hash_table_create(size_t initial_size);
// Resize the hash table to a new size
void hash_table_resize(HashTable *table, size_t new_size);
// Insert a key-value pair into the hash table
bool hash_table_insert(HashTable *table, const char *key, void *data);
// Look up a value by its key in the hash table
void *hash_table_lookup(HashTable *table, const char *key);
// Remove a key-value pair from the hash table
bool hash_table_remove(HashTable *table, const char *key);
// Free the memory allocated for the hash table
void hash_table_free(HashTable *table);

#endif // HASH_TABLE_H