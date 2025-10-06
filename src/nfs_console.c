#include "../includes/console.h"


// Main function
int main(int argc, char *argv[]) {
    ConsoleArgs args;
    
    // Parse command line arguments
    if (parse_console_args(argc, argv, &args) != 0) {
        fprintf(stderr, "Usage: ./nfs_console -l <logfile> -h <host_IP> -p <host_port>\n");
        return 1;
    }
    
    // Set up signal handler
    signal(SIGINT, signal_handler);
    
    // Open log file
    log_file = fopen(args.logfile, "w");
    if (!log_file) {
        perror("Failed to open log file");
        return 1;
    }
    
    // Connect to nfs_manager
    server_socket = connect_to_manager(args.host_ip, args.host_port);
    if (server_socket == -1) {
        fclose(log_file);
        return 1;
    }
    
    
    while (true) {
        // Get the user's command.
        UserCommand cmd = get_user_command();

        //Skip invalid commands and prompt for the next input.
        if (cmd.type == CMD_INVALID) {
            printf("> ");
            continue;
        }

        // Build the command string to send to the manager.
        char *command = NULL;
        int needed = 0;

        switch (cmd.type) {
            case CMD_ADD:
                needed = snprintf(NULL, 0, "add %s %s", cmd.source, cmd.target);
                command = malloc(needed + 1);
                if (command) snprintf(command, needed + 1, "add %s %s", cmd.source, cmd.target);
                break;
            case CMD_CANCEL:
                needed = snprintf(NULL, 0, "cancel %s", cmd.source);
                command = malloc(needed + 1);
                if (command) snprintf(command, needed + 1, "cancel %s", cmd.source);
                break;
            case CMD_SHUTDOWN:
                command = strdup("shutdown");
                break;
            default:
                continue;
        }

        if (!command) {
            perror("Memory allocation failed");
            continue;
        }
        // Log the command to the log file.
        log_command(log_file, cmd);
        // In the main command loop, after sending a command:
        switch (cmd.type) {
            case CMD_ADD:
                send_command_to_manager(&cmd);
                // Wait a bit for all add responses
                usleep(500000); // 500ms wait
                break;
                
            case CMD_CANCEL:
                send_command_to_manager(&cmd);
                // Wait a bit for cancel response
                usleep(200000); // 200ms wait
                break;
            case CMD_INVALID:
                // No action needed for invalid commands
                break;
            case CMD_SHUTDOWN:
                send_command_to_manager(&cmd);
                usleep(1000000); // 1000ms wait

        }

        response_handler(&server_socket);
        fflush(stdout);

        if (shutdown_flag) {
            printf("Shutting down console...\n");
            break;
        }
    }
    
    // Clean up
    close(server_socket);
    fclose(log_file);
    
    return 0;
}