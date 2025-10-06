#include "../includes/file_utils.h"

// Function to check if a path exists and is a directory
bool is_valid_directory(const char *path) {
    struct stat statbuf;
    if (stat(path, &statbuf) != 0) {
        return false;
    }
    return S_ISDIR(statbuf.st_mode);
}

// Parse a directory string in format "/path@host:port"
int parse_directory_string(const char *dir_string, char *dir_path, char *host, int *port) {
    char *at_sign = strchr(dir_string, '@');
    if (!at_sign) {
        fprintf(stderr, "Invalid directory string format: %s\n", dir_string);
        return -1;
    }
    
    // Extract directory path
    size_t path_len = at_sign - dir_string;
    strncpy(dir_path, dir_string, path_len);
    dir_path[path_len] = '\0';
    
    // Validate directory path
    if (!is_valid_directory(dir_path)) {
        fprintf(stderr, "Directory does not exist: %s\n", dir_path);
        return -1;
    }
    
    // Extract host and port
    char *colon = strchr(at_sign + 1, ':');
    if (!colon) {
        fprintf(stderr, "Invalid host:port format: %s\n", at_sign + 1);
        return -1;
    }
    
    size_t host_len = colon - (at_sign + 1);
    strncpy(host, at_sign + 1, host_len);
    host[host_len] = '\0';
    
    *port = atoi(colon + 1);
    if (*port <= 0 || *port > 65535) {
        fprintf(stderr, "Invalid port number: %s\n", colon + 1);
        return -1;
    }
    
    return 0;
}



