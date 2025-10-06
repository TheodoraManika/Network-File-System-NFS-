#ifndef UTILS_H
#define UTILS_H

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <getopt.h>

// Format for timestamp strings (e.g., "2023-03-15 14:30:00")
#define TIMESTAMP_FORMAT "%Y-%m-%d %H:%M:%S"

// Maximum length for response strings
#define MAX_RESPONSE_LEN 256

#define MAX_PATH_LENGTH 1024
#define MAX_BUFFER_SIZE 4096
#define MAX_CMD_LENGTH 256
#define MAX_LINE_LENGTH 1024

// Structure to hold arguments for the manager process
typedef struct {
    char *logfile;       // Path to the log file
    char *config_file;   // Path to the configuration file
    int worker_limit;    // Maximum number of worker threads
    int port_number;     // Port number to listen on
    int buffer_size;     // Buffer size for synchronization tasks
} ManagerArgs;

// Structure to hold arguments for the console process
typedef struct {
    char *logfile;       // Path to the log file
    char *host_ip;       // IP address of nfs_manager
    int host_port;       // Port number of nfs_manager
} ConsoleArgs;

// Parses command-line arguments for the manager process
int parse_manager_args(int argc, char *argv[], ManagerArgs *args);

// Parses command-line arguments for the console process
int parse_console_args(int argc, char *argv[], ConsoleArgs *args);

// Retrieves the current timestamp as a formatted string
void get_timestamp(char *buffer, size_t len);

#endif // UTILS_H
