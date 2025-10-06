#include "../includes/client.h"

// Main function
int main(int argc, char *argv[]) {
    int port = parse_port_arg(argc, argv);
    if (port == -1) {
        return 1;
    }
    
    // Set up signal handler
    signal(SIGINT, signal_handler);
    
    // Create server socket
    struct sockaddr_in server_addr;
    
    client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0) {
        perror("Error creating socket");
        return 1;
    }
    
    // Allow reuse of address/port
    int opt = 1;
    if (setsockopt(client_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("Error setting socket options");
        close(client_socket);
        return 1;
    }
    
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    if (bind(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error binding socket");
        close(client_socket);
        return 1;
    }
    
    if (listen(client_socket, 5) < 0) {
        perror("Error listening on socket");
        close(client_socket);
        return 1;
    }
    
    printf("NFS client listening on port %d...\n", port);
    
    // Accept connections
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    while (!shutdown_flag) {
        printf("Waiting for connections on port %d...\n", port);
    
        int *new_conn_fd = malloc(sizeof(int));
        *new_conn_fd = accept(client_socket, (struct sockaddr*)&client_addr, &client_len);
        
        if (*new_conn_fd < 0) {
            if (shutdown_flag) {
                free(new_conn_fd);
                break;
            }
            perror("Error accepting connection");
            free(new_conn_fd);
            continue;
        }

        client_handler(new_conn_fd);
        free(new_conn_fd);
    }
    
    printf("Accepted new connection\n");
    
    close(client_socket);
    return 0;
}