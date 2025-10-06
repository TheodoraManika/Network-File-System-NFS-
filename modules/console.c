#include "../includes/console.h"

int shutdown_flag = 0;
FILE *log_file = NULL;
int server_socket = -1;
pthread_t response_thread;

// Connect to nfs_manager
int connect_to_manager(const char *host_ip, int host_port) {
    struct sockaddr_in server_addr;
    struct hostent *server;
    int sockfd;
    
    // Create socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("Error creating socket");
        return -1;
    }
    
    // Resolve hostname
    server = gethostbyname(host_ip);
    if (server == NULL) {
        perror("Error resolving hostname");
        close(sockfd);
        return -1;
    }
    
    // Prepare server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    memcpy(&server_addr.sin_addr.s_addr, server->h_addr_list[0], server->h_length);
    server_addr.sin_port = htons(host_port);
    
    // Connect to server
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error connecting to server");
        close(sockfd);
        return -1;
    }
    
    return sockfd;
}

// Response handler thread
void *response_handler(void *arg) {
    int socket_fd = *((int*)arg);
    
    char buffer[MAX_BUFFER_SIZE];
    ssize_t bytes_received;
    
    while ((bytes_received = read(socket_fd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytes_received] = '\0';
        
        // Print response to console
        printf("%s", buffer);
        
        // Log response to file
        fprintf(log_file, "%s", buffer);
        fflush(log_file);
        
        // Check if this is a shutdown response
        // Find the end of timestamp (after ']')
        char *bracket_end = strchr(buffer, ']');
        if (bracket_end != NULL && strstr(bracket_end + 1, "Manager shutdown complete") != NULL) {
            shutdown_flag = 1;
            break;
        }

        if (strstr(buffer, "\n") != NULL) {
            break;
        }
    }
    
    if (bytes_received <= 0 && !shutdown_flag) {
        printf("Connection to manager lost.\n");
    }
    
    return NULL;
}

// Send command to manager
void send_command_to_manager(const UserCommand *cmd) {
    char *command_str = user_command_to_string(cmd);
    if (command_str) {
        send(server_socket, command_str, strlen(command_str), 0);
        send(server_socket, "\n", 1, 0);
        free(command_str);
    }
}

// Handle signals
void signal_handler(int sig) {
    if (sig == SIGINT) {
        if (server_socket != -1) {
            close(server_socket);
        }
        exit(0);
    }
}