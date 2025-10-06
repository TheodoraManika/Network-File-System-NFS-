#ifndef FILE_UTILS_H
#define FILE_UTILS_H

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <stdbool.h>
#include <stdio.h>
#include "../includes/utils.h"

// Maximum length for file paths
#define MAX_PATH_LEN 1024

// Maximum length for a line in the configuration file
#define MAX_LINE_LEN 2048

// Function to check if a given path is a valid directory
bool is_valid_directory(const char *path);

// Function to parse a configuration line into a DirectoryPair structure
int parse_directory_string(const char *dir_string, char *dir_path, char *host, int *port);

#endif // FILE_UTILS_H