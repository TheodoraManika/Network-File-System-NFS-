#include "../includes/manager.h"
#include <sys/time.h>

Queue* task_queue = NULL;
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t queue_not_empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t queue_not_full = PTHREAD_COND_INITIALIZER;
int active_workers = 0;
int shutdown_flag = 0;
FILE* log_file = NULL;
SyncInfoStore* sync_store = NULL;
int console_socket = -1;
int server_socket = -1;
int buffer_size = 1024;

#define min(a, b) ((a) < (b) ? (a) : (b))

// Worker thread function with per-thread I/O buffers
void *worker_thread(void *arg) {
    int thread_id = *((int*)arg);
    
    // Per-thread I/O buffers (not global)
    char command_buffer[MAX_BUFFER_SIZE];
    char file_buffer[4096];  // Dedicated file I/O buffer
    char response_buffer[MAX_BUFFER_SIZE];
    char timestamp[64];

    while (1) {
        pthread_mutex_lock(&queue_mutex);
        
        // Wait until there are tasks or shutdown is initiated
        while (queue_is_empty(task_queue) && !shutdown_flag) {
            pthread_cond_wait(&queue_not_empty, &queue_mutex);
        }
        
        // If queue is empty and shutdown flag is set, exit
        if (queue_is_empty(task_queue) && shutdown_flag) {
            pthread_mutex_unlock(&queue_mutex);
            pthread_exit(NULL);
        }
        
        // Get task from queue
        SyncTask task;
        queue_dequeue(task_queue, &task, sizeof(SyncTask));
        
        // Signal that queue is not full anymore
        pthread_cond_signal(&queue_not_full);
        active_workers++;
        pthread_mutex_unlock(&queue_mutex);
        
        // Open connections to source and target
        int source_socket = connect_to_host(task.source_host, task.source_port);
        int target_socket = connect_to_host(task.target_host, task.target_port);
        
        if (source_socket == -1 || target_socket == -1) {
            get_timestamp(timestamp, sizeof(timestamp));
            snprintf(response_buffer, sizeof(response_buffer), 
                     "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [CONNECTION] [ERROR] [Failed to connect]",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port,
                     thread_id);
            log_message(response_buffer);
            
            if (source_socket != -1) close(source_socket);
            if (target_socket != -1) close(target_socket);
            
            pthread_mutex_lock(&queue_mutex);
            active_workers--;
            pthread_mutex_unlock(&queue_mutex);
            continue;
        }
        
        // Step 1: Send PULL command to source
        snprintf(command_buffer, sizeof(command_buffer), "PULL %s/%s", 
                task.source_dir, task.source_file);
        
        if (send(source_socket, command_buffer, strlen(command_buffer), 0) == -1) {
            get_timestamp(timestamp, sizeof(timestamp));
            snprintf(response_buffer, sizeof(response_buffer), 
                     "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PULL] [ERROR] [Send command failed: %s]",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port,
                     thread_id, strerror(errno));
            log_message(response_buffer);
            
            close(source_socket);
            close(target_socket);
            
            pthread_mutex_lock(&queue_mutex);
            active_workers--;
            pthread_mutex_unlock(&queue_mutex);
            continue;
        }
        
        // Step 2: Read file size from source response
        int bytes_received = recv(source_socket, response_buffer, sizeof(response_buffer) - 1, 0);
        if (bytes_received <= 0) {
            get_timestamp(timestamp, sizeof(timestamp));
            snprintf(response_buffer, sizeof(response_buffer), 
                     "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PULL] [ERROR] [No response from source]",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port,
                     thread_id);
            log_message(response_buffer);
            
            close(source_socket);
            close(target_socket);
            
            pthread_mutex_lock(&queue_mutex);
            active_workers--;
            pthread_mutex_unlock(&queue_mutex);
            continue;
        }
        
        response_buffer[bytes_received] = '\0';
        
        // Parse file size from response
        char *space_pos = strchr(response_buffer, ' ');
        if (space_pos == NULL) {
            get_timestamp(timestamp, sizeof(timestamp));
            snprintf(response_buffer, sizeof(response_buffer), 
                     "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PULL] [ERROR] [Invalid response format]",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port,
                     thread_id);
            log_message(response_buffer);
            
            close(source_socket);
            close(target_socket);
            
            pthread_mutex_lock(&queue_mutex);
            active_workers--;
            pthread_mutex_unlock(&queue_mutex);
            continue;
        }
        
        *space_pos = '\0';
        long file_size = atol(response_buffer);
        
        if (file_size == -1) {
            // File not found or error
            get_timestamp(timestamp, sizeof(timestamp));
            snprintf(response_buffer, sizeof(response_buffer), 
                     "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PULL] [ERROR] [File not found or access denied]",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port,
                     thread_id);
            log_message(response_buffer);
            
            close(source_socket);
            close(target_socket);
            
            pthread_mutex_lock(&queue_mutex);
            active_workers--;
            pthread_mutex_unlock(&queue_mutex);
            continue;
        }
        
        // Step 3: Initialize target file with PUSH -1 command
        snprintf(command_buffer, sizeof(command_buffer), "PUSH %s/%s -1 ", 
                task.target_dir, task.source_file);
        
        if (send(target_socket, command_buffer, strlen(command_buffer), 0) == -1) {
            get_timestamp(timestamp, sizeof(timestamp));
            snprintf(response_buffer, sizeof(response_buffer), 
                     "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PUSH] [ERROR] [Failed to initialize target file: %s]",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port,
                     thread_id, strerror(errno));
            log_message(response_buffer);
            
            close(source_socket);
            close(target_socket);
            
            pthread_mutex_lock(&queue_mutex);
            active_workers--;
            pthread_mutex_unlock(&queue_mutex);
            continue;
        }
        
        // Step 4: Transfer file in chunks
        long total_bytes_received = 0;
        const char *first_data = space_pos + 1;
        int first_chunk_size = bytes_received - (first_data - response_buffer);
        
        // Send first chunk if there's data in the initial response
        if (first_chunk_size > 0 && total_bytes_received < file_size) {
            int chunk_to_send = min(first_chunk_size, file_size - total_bytes_received);
            
            snprintf(command_buffer, sizeof(command_buffer), "PUSH %s/%s %d ", 
                    task.target_dir, task.source_file, chunk_to_send);
            
            if (send(target_socket, command_buffer, strlen(command_buffer), 0) == -1 ||
                send(target_socket, first_data, chunk_to_send, 0) == -1) {
                get_timestamp(timestamp, sizeof(timestamp));
                snprintf(response_buffer, sizeof(response_buffer), 
                         "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PUSH] [ERROR] [Failed to send first chunk: %s]",
                         timestamp, 
                         task.source_dir, task.source_file, task.source_host, task.source_port,
                         task.target_dir, task.source_file, task.target_host, task.target_port,
                         thread_id, strerror(errno));
                log_message(response_buffer);
                
                close(source_socket);
                close(target_socket);
                
                pthread_mutex_lock(&queue_mutex);
                active_workers--;
                pthread_mutex_unlock(&queue_mutex);
                continue;
            }
            
            total_bytes_received += chunk_to_send;
        }
        
        // Continue reading and sending remaining chunks
        while (total_bytes_received < file_size) {
            // Read next chunk from source
            int bytes_to_read = min(sizeof(file_buffer), file_size - total_bytes_received);
            int bytes_read = recv(source_socket, file_buffer, bytes_to_read, 0);
            
            if (bytes_read <= 0) {
                get_timestamp(timestamp, sizeof(timestamp));
                snprintf(response_buffer, sizeof(response_buffer), 
                         "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PULL] [ERROR] [Failed to read file chunk: %s]",
                         timestamp, 
                         task.source_dir, task.source_file, task.source_host, task.source_port,
                         task.target_dir, task.source_file, task.target_host, task.target_port,
                         thread_id, strerror(errno));
                log_message(response_buffer);
                break;
            }
            
            // Send chunk to target
            snprintf(command_buffer, sizeof(command_buffer), "PUSH %s/%s %d ", 
                    task.target_dir, task.source_file, bytes_read);
            
            if (send(target_socket, command_buffer, strlen(command_buffer), 0) == -1 ||
                send(target_socket, file_buffer, bytes_read, 0) == -1) {
                get_timestamp(timestamp, sizeof(timestamp));
                snprintf(response_buffer, sizeof(response_buffer), 
                         "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PUSH] [ERROR] [Failed to send chunk: %s]",
                         timestamp, 
                         task.source_dir, task.source_file, task.source_host, task.source_port,
                         task.target_dir, task.source_file, task.target_host, task.target_port,
                         thread_id, strerror(errno));
                log_message(response_buffer);
                break;
            }
            
            total_bytes_received += bytes_read;
        }
        
        // Step 5: Send EOF marker (chunk_size = 0)
        snprintf(command_buffer, sizeof(command_buffer), "PUSH %s/%s 0 ", 
                task.target_dir, task.source_file);
        
        if (send(target_socket, command_buffer, strlen(command_buffer), 0) == -1) {
            get_timestamp(timestamp, sizeof(timestamp));
            snprintf(response_buffer, sizeof(response_buffer), 
                     "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [PUSH] [ERROR] [Failed to send EOF: %s]",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port,
                     thread_id, strerror(errno));
            log_message(response_buffer);
        } else if (total_bytes_received == file_size) {
            // Success message
            get_timestamp(timestamp, sizeof(timestamp));
            snprintf(response_buffer, sizeof(response_buffer), 
                     "[%s] [%s/%s@%s:%d] [%s/%s@%s:%d] [%d] [SYNC] [SUCCESS] [%ld bytes transferred]",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port,
                     thread_id, total_bytes_received);
            log_message(response_buffer);
        }
        
        // Close connections
        close(source_socket);
        close(target_socket);
        
        // Update worker count
        pthread_mutex_lock(&queue_mutex);
        active_workers--;
        pthread_mutex_unlock(&queue_mutex);
    }
    
    free(arg); // Free the thread ID memory
    return NULL;
}

// Connect to a remote host
int connect_to_host(const char *hostname, int port) {
    struct sockaddr_in server_addr;
    struct hostent *server;
    int sockfd;
    
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("Error creating socket");
        return -1;
    }
    
    server = gethostbyname(hostname);
    if (server == NULL) {
        perror("Error resolving hostname");
        close(sockfd);
        return -1;
    }
    
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    memcpy(&server_addr.sin_addr.s_addr, server->h_addr_list[0], server->h_length);
    server_addr.sin_port = htons(port);

// Set socket to non-blocking mode
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    
    // Start non-blocking connect
    int res = connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (res < 0 && errno == EINPROGRESS) {
        // Set up select to wait with timeout
        fd_set write_fds;
        struct timeval timeout = {5, 0}; // 5-second timeout
        
        FD_ZERO(&write_fds);
        FD_SET(sockfd, &write_fds);
        
        res = select(sockfd + 1, NULL, &write_fds, NULL, &timeout);
        if (res <= 0) {
            // Connection timeout or error
            close(sockfd);
            return -2;
        }
        
        // Check if connection succeeded
        // int error;
        // socklen_t len = sizeof(error);
        // getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &error, &len);
        // if (error != 0) {
        //     close(sockfd);
        //     return -3;
        // }
    } else if (res < 0) {
        // Immediate connection error
        close(sockfd);
        return -1;
    }
    
    // Set socket back to blocking mode for normal operation
    fcntl(sockfd, F_SETFL, flags);
    return sockfd;
}


// Process config file and add synchronization tasks
int process_config_file(const char *config_file) {
    FILE *fp = fopen(config_file, "r");
    if (!fp) {
        perror("Failed to open config file");
        return -1;
    }
    
    char line[MAX_LINE_LENGTH];
    
    while (fgets(line, sizeof(line), fp)) {
        // Skip empty lines and comments
        if (line[0] == '\n' || line[0] == '#') {
            continue;
        }
        
        // Remove trailing newline
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
        }
        
        // Parse source and target directories
        char source[MAX_LINE_LENGTH], target[MAX_LINE_LENGTH];
        if (sscanf(line, "%s %s", source, target) != 2) {
            fprintf(stderr, "Invalid line in config file: %s\n", line);
            continue;
        }
        
        handle_add_command(source, target);
    }
    
    fclose(fp);
    return 0;
}

// Handle add command
int handle_add_command(const char *source, const char *target) {
    char source_dir[MAX_PATH_LENGTH];
    char source_host[MAX_HOSTNAME_LENGTH];
    int source_port;
    
    char target_dir[MAX_PATH_LENGTH];
    char target_host[MAX_HOSTNAME_LENGTH];
    int target_port;
    
    // Parse source and target directories
    if (parse_directory_string(source, source_dir, source_host, &source_port) != 0 ||
        parse_directory_string(target, target_dir, target_host, &target_port) != 0) {
        return -1;
    }
    
    // Check if this source is already being synchronized
    char source_key[MAX_PATH_LENGTH + MAX_HOSTNAME_LENGTH + 10];
    snprintf(source_key, sizeof(source_key), "%s@%s:%d", source_dir, source_host, source_port);
    
    SyncTask *existing = find_sync_info(sync_store, source_key);
    if (existing) {
        char buffer[MAX_BUFFER_SIZE];
        char timestamp[64];
        get_timestamp(timestamp, sizeof(timestamp));
        snprintf(buffer, sizeof(buffer), "[%s] Already in queue: %s", timestamp, source);
        send_response(buffer);
        return 0;
    }
    
    // Create sync task for storing
    SyncTask sync_task;
    strncpy(sync_task.source_dir, source_dir, sizeof(sync_task.source_dir));
    strncpy(sync_task.source_host, source_host, sizeof(sync_task.source_host));
    sync_task.source_port = source_port;
    strncpy(sync_task.target_dir, target_dir, sizeof(sync_task.target_dir));
    strncpy(sync_task.target_host, target_host, sizeof(sync_task.target_host));
    sync_task.target_port = target_port;
    sync_task.is_active = true;
    
    // Add to sync info store
    add_sync_info(sync_store, &sync_task);   

    // Connect to source host and list files
    int source_socket = connect_to_host(source_host, source_port);
    if (source_socket == -1 || source_socket == -2 || source_socket == -3) {
        char buffer[MAX_BUFFER_SIZE];
        char timestamp[64];
        get_timestamp(timestamp, sizeof(timestamp));
        snprintf(buffer, sizeof(buffer), "[%s] Failed to connect to source: %s", timestamp, source);
        send_response(buffer);
        return -1;
    }
    
    // Send LIST command
    char list_cmd[MAX_BUFFER_SIZE];
    snprintf(list_cmd, sizeof(list_cmd), "LIST %s", source_dir);

    
    if (send(source_socket, list_cmd, strlen(list_cmd), 0) == -1) {
        char buffer[MAX_BUFFER_SIZE];
        char timestamp[64];
        get_timestamp(timestamp, sizeof(timestamp));
        snprintf(buffer, sizeof(buffer), "[%s] Failed to send LIST command: %s", timestamp, strerror(errno));
        send_response(buffer);
        close(source_socket);
        return -1;
    }
    // Read file list
    char buffer[MAX_BUFFER_SIZE];
    int bytes_received;
    char timestamp[64];
    
    while ((bytes_received = recv(source_socket, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        char *line = strtok(buffer, "\n");
        while (line != NULL) {
            if (strcmp(line, ".") == 0) {
                // End of list
                close(source_socket);
                return 0;  // Exit here when we find the end marker
            }
            
            // Create a synchronization task for each file
            SyncTask task;
            strncpy(task.source_dir, source_dir, sizeof(task.source_dir));
            strncpy(task.source_host, source_host, sizeof(task.source_host));
            task.source_port = source_port;
            strncpy(task.source_file, line, sizeof(task.source_file));
            
            strncpy(task.target_dir, target_dir, sizeof(task.target_dir));
            strncpy(task.target_host, target_host, sizeof(task.target_host));
            task.target_port = target_port;
            
            // Add to queue with synchronization
            pthread_mutex_lock(&queue_mutex);
            while (task_queue->size >= buffer_size && !shutdown_flag) {
                pthread_cond_wait(&queue_not_full, &queue_mutex);
            }
            
            if (shutdown_flag) {
                pthread_mutex_unlock(&queue_mutex);
                break;
            }
            
            queue_enqueue(task_queue, &task, sizeof(SyncTask));
            
            // Get timestamp for log message
            get_timestamp(timestamp, sizeof(timestamp));
            
            // Create log message for added file
            char log_message[MAX_BUFFER_SIZE];
            snprintf(log_message, sizeof(log_message), 
                     "[%s] Added file: %s/%s@%s:%d -> %s/%s@%s:%d",
                     timestamp, 
                     task.source_dir, task.source_file, task.source_host, task.source_port,
                     task.target_dir, task.source_file, task.target_host, task.target_port);
            
            // Send response to console
            send_response(log_message);
            
            // Log to file
            fprintf(log_file, "%s\n", log_message);
            fflush(log_file);
            
            pthread_cond_signal(&queue_not_empty);
            pthread_mutex_unlock(&queue_mutex);
            
            line = strtok(NULL, "\n");
        }
    }
    
    close(source_socket);
    return 0;
}

// Handle cancel command
int handle_cancel_command(const char *source) {
    char source_dir[MAX_PATH_LENGTH];
    
    // Create source key
    char source_key[MAX_PATH_LENGTH + MAX_HOSTNAME_LENGTH + 10];
    snprintf(source_key, sizeof(source_key), "%s@127.0.0.1:8000", source_dir);
    // Check if source is being synchronized
    SyncTask *existing = find_sync_info(sync_store, source_key);
    if (!existing) {
        char buffer[MAX_BUFFER_SIZE];
        char timestamp[64];
        get_timestamp(timestamp, sizeof(timestamp));
        snprintf(buffer, sizeof(buffer), "[%s] Directory not being synchronized: %s", timestamp, source);
        send_response(buffer);
        return 0;
    }
    
    // Mark source as inactive
    existing->is_active = false;
    
    // Prepare response
    char buffer[MAX_BUFFER_SIZE];
    char timestamp[64];
    get_timestamp(timestamp, sizeof(timestamp));
    snprintf(buffer, sizeof(buffer), "[%s] Synchronization stopped for %s", timestamp, source);
    
    // Send response to console
    send_response(buffer);
    
    // Log to file
    fprintf(log_file, "%s\n", buffer);
    fflush(log_file);
    
    return 0;
}

// Handle shutdown command
int handle_shutdown_command() {
    char buffer[MAX_BUFFER_SIZE];
    char timestamp[64];
    
    // Signal shutdown
    pthread_mutex_lock(&queue_mutex);
    shutdown_flag = 1;
    pthread_cond_broadcast(&queue_not_empty); // Wake up all worker threads
    pthread_cond_broadcast(&queue_not_full);
    pthread_mutex_unlock(&queue_mutex);
    
    // First message
    get_timestamp(timestamp, sizeof(timestamp));
    snprintf(buffer, sizeof(buffer), "[%s] Shutting down manager...", timestamp);
    send_response(buffer);
    fprintf(log_file, "%s\n", buffer);
    fflush(log_file);
    
    // Wait for active workers to finish
    get_timestamp(timestamp, sizeof(timestamp));
    snprintf(buffer, sizeof(buffer), "[%s] Waiting for all active workers to finish.", timestamp);
    send_response(buffer);
    fprintf(log_file, "%s\n", buffer);
    fflush(log_file);
    
    // Check if there are any active workers
    pthread_mutex_lock(&queue_mutex);
    int workers_active = active_workers > 0;
    pthread_mutex_unlock(&queue_mutex);
    
    // Wait for workers to finish
    while (workers_active) {
        sleep(1);
        pthread_mutex_lock(&queue_mutex);
        workers_active = active_workers > 0;
        pthread_mutex_unlock(&queue_mutex);
    }
    
    // Process remaining tasks
    get_timestamp(timestamp, sizeof(timestamp));
    snprintf(buffer, sizeof(buffer), "[%s] Processing remaining queued tasks.", timestamp);
    send_response(buffer);
    fprintf(log_file, "%s\n", buffer);
    fflush(log_file);

    // Wait for all tasks to finish
    while (1) {
        pthread_mutex_lock(&queue_mutex);
        if (queue_is_empty(task_queue) && active_workers == 0) {
            pthread_mutex_unlock(&queue_mutex);
            break;
        }
        pthread_mutex_unlock(&queue_mutex);
        sleep(1);
    }
    
    // Shutdown complete
    get_timestamp(timestamp, sizeof(timestamp));
    snprintf(buffer, sizeof(buffer), "[%s] Manager shutdown complete.", timestamp);
    send_response(buffer);
    fprintf(log_file, "%s\n", buffer);
    fflush(log_file);
    
    
    return 0;
}

// Send response to connected console
void send_response(const char *response) {
    if (console_socket != -1) {
        send(console_socket, response, strlen(response), 0);
        send(console_socket, "\n", 1, 0);
    }
    printf("%s\n", response);
}

// Log message to log file
void log_message(const char *message) {
    fprintf(log_file, "%s\n", message);
    fflush(log_file);
}

// Console connection handler thread
void *console_handler(void *arg) {
    int client_socket = *((int*)arg);
    
    char buffer[MAX_BUFFER_SIZE];
    int bytes_received;
    
    while ((bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        
        // Remove newline character
        if (buffer[bytes_received - 1] == '\n') {
            buffer[bytes_received - 1] = '\0';
        }
        
        // Parse command
        UserCommand cmd;
        parse_command(buffer, &cmd);
        
        // Handle command
        switch (cmd.type) {
            case CMD_ADD:
                handle_add_command(cmd.source, cmd.target);
                break;
            case CMD_CANCEL:
                handle_cancel_command(cmd.source);
                break;
            case CMD_SHUTDOWN:
                handle_shutdown_command();
                close(client_socket);
                return NULL;
            default:
                // Invalid command
                break;
        }
    }
    
    close(client_socket);
    return NULL;
}