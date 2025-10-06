#include "../includes/manager.h"

// Main function
int main(int argc, char *argv[]) {
    ManagerArgs args;
    
    // Parse command line arguments
    if (parse_manager_args(argc, argv, &args) != 0) {
        return 1;
    }
    
    // Open log file
    log_file = fopen(args.logfile, "w");
    if (!log_file) {
        perror("Failed to open log file");
        return 1;
    }
    
    // Initialize task queue
    buffer_size = args.buffer_size;
    task_queue = queue_create();
    
    // Initialize sync info store
    init_sync_info_store(&sync_store);
    
    // Create server socket
    struct sockaddr_in server_addr;
    
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("Error creating socket");
        fclose(log_file);
        return 1;
    }
    
    // Allow reuse of address/port
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("Error setting socket options");
        close(server_socket);
        fclose(log_file);
        return 1;
    }
    
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(args.port_number);
    
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error binding socket");
        close(server_socket);
        fclose(log_file);
        return 1;
    }
    
    if (listen(server_socket, 5) < 0) {
        perror("Error listening on socket");
        close(server_socket);
        fclose(log_file);
        return 1;
    }
    
    // Create worker threads
    pthread_t *workers = malloc(args.worker_limit * sizeof(pthread_t));
    for (int i = 0; i < args.worker_limit; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1; // Thread ID (1-based)
        pthread_create(&workers[i], NULL, worker_thread, id);
    }
    
    // Process config file
    if (process_config_file(args.config_file) != 0) {
        perror("Error processing config file");
    }
    
    // Accept connections from console
    struct sockaddr_in console_adress;
    socklen_t console_len = sizeof(console_adress);
    
    while (!shutdown_flag) {
        // Store the console socket for sending responses
        console_socket = accept(server_socket, (struct sockaddr*)&console_adress, &console_len);
        if (console_socket == -1) {
            if (!shutdown_flag) {
                perror("Failed to accept connection");
            }
            continue;
        }

        int *sock_ptr = malloc(sizeof(int));
        *sock_ptr = console_socket;
        console_handler(sock_ptr);
        
    }
    
    // Wait for worker threads to finish
    for (int i = 0; i < args.worker_limit; i++) {
        pthread_join(workers[i], NULL);
    }
    
    // Clean up
    free(workers);
    if (task_queue) {
        queue_destroy(task_queue);
        task_queue = NULL;
    }

    if (sync_store) {
        free_sync_info_store(sync_store);
        sync_store = NULL;
    }

    if (log_file) {
        fclose(log_file);
        log_file = NULL;
    }

    // Close server socket
    if (server_socket != -1) {
        close(server_socket);
    }
    
    return 0;
}