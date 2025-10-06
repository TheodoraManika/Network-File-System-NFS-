#ifndef SYNC_INFO_H
#define SYNC_INFO_H

#include <stdbool.h>
#include <time.h>
#include "hash_table.h"


#define MAX_PATH_LENGTH 1024
#define MAX_HOSTNAME_LENGTH 256
#define MAX_FILENAME_LENGTH 256
#define MAX_HOST_PORT_LENGTH 64

// Structure to store synchronization information for a source-target pair
typedef struct {
    char source_dir[MAX_PATH_LENGTH];
    char source_host[MAX_HOSTNAME_LENGTH];
    int source_port;
    char source_file[MAX_FILENAME_LENGTH];
    char target_dir[MAX_PATH_LENGTH];
    char target_host[MAX_HOSTNAME_LENGTH];
    int target_port;
    bool is_active;  // Indicates if the synchronization task is currently active
} SyncTask;

// Structure to manage a collection of SyncInfo objects using a hash table
typedef struct {
    HashTable *sync_table;          // Hash table to store SyncInfo objects
} SyncInfoStore;

// Initializes the SyncInfoStore structure
void init_sync_info_store(SyncInfoStore **store);

// Frees resources associated with the SyncInfoStore structure
void free_sync_info_store(SyncInfoStore *store);

// Adds a new SyncInfo object to the store for the given source and target paths
void add_sync_info(SyncInfoStore *store, SyncTask *info);

// Removes a SyncInfo object from the store based on the source path
void remove_sync_info(SyncInfoStore *store, const char *source_dir);

// Finds a SyncInfo object in the store based on the source path
SyncTask *find_sync_info(SyncInfoStore *store, const char *source_dir);

// Finds a SyncInfo object in the store based on the watch descriptor
SyncTask *find_sync_info_by_host_port(SyncInfoStore *store, const char *source_host, int source_port);

#endif // SYNC_INFO_H
