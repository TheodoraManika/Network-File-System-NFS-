#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../includes/sync_info.h"
#include "../includes/utils.h"

// Initialize the SyncInfoStore by creating a hash table
void init_sync_info_store(SyncInfoStore **store_ptr) {
    *store_ptr = malloc(sizeof(SyncInfoStore));
    if (*store_ptr == NULL) {
        fprintf(stderr, "Failed to allocate memory for sync store\n");
        exit(1);
    }
    (*store_ptr)->sync_table = hash_table_create(100);
}

// Free the SyncInfoStore by freeing the hash table and its contents
void free_sync_info_store(SyncInfoStore *store) {
    hash_table_free(store->sync_table); // Free the hash table and its contents
    free(store); // Free the store itself
}

// Add a new SyncTask entry to the SyncInfoStore
void add_sync_info(SyncInfoStore *store, SyncTask *info) {
    hash_table_insert(store->sync_table, info->source_dir, info); // Insert into hash table
}

// Remove a SyncTask entry from the SyncInfoStore
void remove_sync_info(SyncInfoStore *store, const char *source_dir) {
    SyncTask *info = (SyncTask *)hash_table_lookup(store->sync_table, source_dir); // Find the entry
    if (info) {
        free(info); // Free the SyncTask object
        hash_table_remove(store->sync_table, source_dir); // Remove from hash table
    }
}

// Find a SyncTask entry in the SyncInfoStore by source directory
SyncTask *find_sync_info(SyncInfoStore *store, const char *source_dir) {
    if (!store->sync_table) {
        fprintf(stderr, "Error: sync_table is NULL\n");
        exit(EXIT_FAILURE);
    }
    return (SyncTask *)hash_table_lookup(store->sync_table, source_dir); // Lookup in hash table
}

// Find a SyncTask entry in the SyncInfoStore by source host and port
SyncTask *find_sync_info_by_host_port(SyncInfoStore *store, const char *source_host, int source_port) {
    // Iterate through all buckets in the hash table
    for (size_t i = 0; i < store->sync_table->size; ++i) {
        Vector *bucket = store->sync_table->buckets[i]; // Get the bucket
        if (bucket) {
            // Iterate through all items in the bucket
            for (size_t j = 0; j < bucket->size; ++j) {
                HashNode *node = (HashNode *)bucket->items[j]; // Get the hash node
                SyncTask *info = (SyncTask *)node->data; // Get the SyncTask object
                if (strcmp(info->source_host, source_host) == 0 && info->source_port == source_port) {
                    return info;
                }
            }
        }
    }
    return NULL; // Return NULL if not found
}
