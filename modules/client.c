#include "../includes/client.h"

int client_socket = -1;
int shutdown_flag = 0;

// Handle LIST command
void handle_list_command(int client_socket, const char *dir_path) {
    DIR *dir;
    struct dirent *entry;
    
    // Open directory
    dir = opendir(dir_path);
    if (!dir) {
        char error_msg[] = "Error: Failed to open directory\n.";
        send(client_socket, error_msg, strlen(error_msg), 0);
        return;
    }
    
    // Read directory entries
    while ((entry = readdir(dir)) != NULL) {
        // Skip . and .. entries
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Skip subdirectories, only list files
        char full_path[MAX_PATH_LENGTH];
        snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry->d_name);
        
        struct stat statbuf;
        if (stat(full_path, &statbuf) != 0 || S_ISDIR(statbuf.st_mode)) {
            continue;
        }
        
        // Send file name
        send(client_socket, entry->d_name, strlen(entry->d_name), 0);
        send(client_socket, "\n", 1, 0);
    }
    
    // Send end of list marker
    send(client_socket, ".\n", 2, 0);
    
    closedir(dir);
}

// Handle PULL command
void handle_pull_command(int client_socket, const char *file_path) {
    int file_fd;
    struct stat statbuf;
    char buffer[MAX_BUFFER_SIZE];
    ssize_t bytes_read;
    
    // Check if file exists and get its size
    if (stat(file_path, &statbuf) != 0) {
        sprintf(buffer, "-1 File not found: %s", file_path);
        send(client_socket, buffer, strlen(buffer), 0);
        return;
    }
    
    // Open file for reading
    file_fd = open(file_path, O_RDONLY);
    if (file_fd == -1) {
        sprintf(buffer, "-1 Failed to open file: %s (%s)", file_path, strerror(errno));
        send(client_socket, buffer, strlen(buffer), 0);
        return;
    }
    
    // Send file size
    sprintf(buffer, "%ld ", (long)statbuf.st_size);
    send(client_socket, buffer, strlen(buffer), 0);
    
    // Send file contents in chunks
    while ((bytes_read = read(file_fd, buffer, sizeof(buffer))) > 0) {
        send(client_socket, buffer, bytes_read, 0);
    }
    
    if (bytes_read == -1) {
        // Error occurred during reading
        fprintf(stderr, "Error reading file: %s\n", strerror(errno));
    }
    
    close(file_fd);
}

// Handle PUSH command
void handle_push_command(int client_socket, const char *file_path, int chunk_size, const char *data, int data_len) {
    static FILE *current_file = NULL;
    static char current_path[MAX_PATH_LENGTH] = {0};
    
    if (chunk_size == -1) {
        // Initialize file (truncate and open for writing)
        if (current_file) {
            fclose(current_file);
            current_file = NULL;
        }
        
        strcpy(current_path, file_path);
        current_file = fopen(file_path, "wb");  // Binary write mode, truncate
        
        if (!current_file) {
            char error_msg[256];
            snprintf(error_msg, sizeof(error_msg), "ERROR: Cannot create file %s", file_path);
            send(client_socket, error_msg, strlen(error_msg), 0);
            return;
        }
        
        printf("Initialized file: %s\n", file_path);
        
    } else if (chunk_size == 0) {
        // EOF - close file
        if (current_file) {
            fclose(current_file);
            current_file = NULL;
            printf("File transfer completed: %s\n", current_path);
        }
        
        // Send success response
        char success_msg[] = "OK";
        send(client_socket, success_msg, strlen(success_msg), 0);
        
    } else if (chunk_size > 0) {
        // Write data chunk to file
        if (!current_file) {
            char error_msg[] = "ERROR: No file open for writing";
            send(client_socket, error_msg, strlen(error_msg), 0);
            return;
        }
        
        // Write ONLY the actual file data, not the PUSH command
        if (fwrite(data, 1, data_len, current_file) != data_len) {
            char error_msg[1280];
            snprintf(error_msg, sizeof(error_msg), "ERROR: Write failed for %s", current_path);
            send(client_socket, error_msg, strlen(error_msg), 0);
            return;
        }
        
        fflush(current_file);  // Ensure data is written immediately
        printf("Wrote %d bytes to %s\n", data_len, current_path);
        
        // Send acknowledgment
        char ack_msg[] = "OK";
        send(client_socket, ack_msg, strlen(ack_msg), 0);
        
    } else {
        // Invalid chunk size
        char error_msg[] = "ERROR: Invalid chunk size";
        send(client_socket, error_msg, strlen(error_msg), 0);
    }
}

// Client handler thread
void *client_handler(void *arg) {
    int client_socket = *((int*)arg);
    
    char buffer[MAX_BUFFER_SIZE];
    int bytes_received;
    
    while ((bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        
        // Parse command
        char path[MAX_PATH_LENGTH];
        
        // Remove newline character if present
        if (buffer[bytes_received - 1] == '\n') {
            buffer[bytes_received - 1] = '\0';
        }
        
        if (strncmp(buffer, "LIST ", 5) == 0) {
            // LIST command
            sscanf(buffer, "LIST %s", path);
            handle_list_command(client_socket, path);
            
        } else if (strncmp(buffer, "PULL ", 5) == 0) {
            // PULL command
            sscanf(buffer, "PULL %s", path);
            handle_pull_command(client_socket, path);
            
        } else if (strncmp(buffer, "PUSH ", 5) == 0) {
// PUSH command - careful parsing
            char *cmd_start = buffer + 5;  // Skip "PUSH "
            char *first_space = strchr(cmd_start, ' ');
            
            if (!first_space) {
                printf("Invalid PUSH command format\n");
                continue;
            }
            
            // Extract file path
            size_t path_len = first_space - cmd_start;
            strncpy(path, cmd_start, path_len);
            path[path_len] = '\0';
            
            // Extract chunk size
            char *size_start = first_space + 1;
            char *second_space = strchr(size_start, ' ');
            
            if (!second_space) {
                // Only chunk size, no data (e.g., "PUSH file.txt 0")
                int chunk_size = atoi(size_start);
                printf("Processing PUSH command: %s, chunk_size: %d\n", path, chunk_size);
                handle_push_command(client_socket, path, chunk_size, NULL, 0);
            } else {
                // Chunk size and data
                *second_space = '\0';  // Temporarily null-terminate
                int chunk_size = atoi(size_start);
                *second_space = ' ';   // Restore space
                
                char *data_start = second_space + 1;
                int data_len = bytes_received - (data_start - buffer);
                
                printf("Processing PUSH command: %s, chunk_size: %d, data_len: %d\n", 
                       path, chunk_size, data_len);
                       
                // Make sure we don't write more than chunk_size
                if (data_len > chunk_size) {
                    data_len = chunk_size;
                }
                
                handle_push_command(client_socket, path, chunk_size, data_start, data_len);
            }
        }
    }
    
    return NULL;
}

// Handle signals
void signal_handler(int sig) {
    if (sig == SIGINT) {
        shutdown_flag = 1;
        if (client_socket != -1) {
            close(client_socket);
        }
    }
}

// Parse port argument
int parse_port_arg(int argc, char *argv[]) {
    int opt;
    int port = -1;
    
    while ((opt = getopt(argc, argv, "p:")) != -1) {
        switch (opt) {
            case 'p':
                port = atoi(optarg);
                if (port <= 0 || port > 65535) {
                    fprintf(stderr, "Port number must be between 1 and 65535\n");
                    return -1;
                }
                break;
            case '?':
                if (optopt == 'p') {
                    fprintf(stderr, "Option -%c requires an argument.\n", optopt);
                } else {
                    fprintf(stderr, "Unknown option -%c.\n", optopt);
                }
                return -1;
            default:
                fprintf(stderr, "Usage: %s -p <port_number>\n", argv[0]);
                return -1;
        }
    }
    
    if (port == -1) {
        fprintf(stderr, "Usage: %s -p <port_number>\n", argv[0]);
        return -1;
    }
    
    return port;
}