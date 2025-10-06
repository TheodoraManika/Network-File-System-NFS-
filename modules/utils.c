#include "../includes/utils.h"


// Function to parse and validate fss_manager arguments
int parse_manager_args(int argc, char *argv[], ManagerArgs *args) {
   int opt;
    args->logfile = NULL;
    args->config_file = NULL;
    args->worker_limit = 5; // Default worker limit
    args->port_number = 0;
    args->buffer_size = 0;

    while ((opt = getopt(argc, argv, "l:c:n:p:b:")) != -1) {
        switch (opt) {
            case 'l': // Logfile option
                args->logfile = optarg;
                break;
            case 'c': // Config file option
                args->config_file = optarg;
                break;
            case 'n': // Worker limit option
                args->worker_limit = atoi(optarg);
                if (args->worker_limit <= 0) {
                    perror("Worker limit must be a positive integer");
                    return -1;
                }
                break;
            case 'p': // Port number option
                args->port_number = atoi(optarg);
                if (args->port_number <= 0 || args->port_number > 65535) {
                    perror("Port number must be between 1 and 65535");
                    return -1;
                }
                break;
            case 'b': // Buffer size option
                args->buffer_size = atoi(optarg);
                if (args->buffer_size <= 0) {
                    perror("Buffer size must be a positive integer");
                    return -1;
                }
                break;
            case '?': // Handle invalid options or missing arguments
                if (optopt == 'l' || optopt == 'c' || optopt == 'n' || optopt == 'p' || optopt == 'b') {
                    perror("Option requires an argument");
                } else {
                    perror("Unknown option");
                }
                return -1;
            default: // Handle unexpected usage
                fprintf(stderr, "Usage: ./nfs_manager -l <logfile> -c <config_file> -n <worker_limit> -p <port_number> -b <bufferSize>\n");
                return -1;
        }
    }

    // Check if required arguments are provided
    if (args->logfile == NULL || args->config_file == NULL || 
        args->port_number == 0 || args->buffer_size == 0) {
        perror("All options (-l, -c, -p, -b) are required");
        return -1;
    }

    // Ensure no extra arguments are passed
    if (optind < argc) {
        perror("Unexpected argument");
        return -1;
    }

    return 0; // Success
}

// Function to parse and validate fss_console arguments
int parse_console_args(int argc, char *argv[], ConsoleArgs *args) {
    int opt;
    args->logfile = NULL;
    args->host_ip = NULL;
    args->host_port = 0;

    while ((opt = getopt(argc, argv, "l:h:p:")) != -1) {
        switch (opt) {
            case 'l': // Logfile option
                args->logfile = optarg;
                break;
            case 'h': // Host IP option
                args->host_ip = optarg;
                break;
            case 'p': // Host port option
                args->host_port = atoi(optarg);
                if (args->host_port <= 0 || args->host_port > 65535) {
                    perror("Port number must be between 1 and 65535");
                    return -1;
                }
                break;
            case '?': // Handle invalid options or missing arguments
                if (optopt == 'l' || optopt == 'h' || optopt == 'p') {
                    perror("Option requires an argument");
                } else {
                    perror("Unknown option");
                }
                return -1;
            default: // Handle unexpected usage
                fprintf(stderr, "Usage: ./nfs_console -l <logfile> -h <host_IP> -p <host_port>\n");
                return -1;
        }
    }

    // Check if required arguments are provided
    if (args->logfile == NULL || args->host_ip == NULL || args->host_port == 0) {
        perror("All options (-l, -h, -p) are required");
        return -1;
    }

    // Ensure no extra arguments are passed
    if (optind < argc) {
        perror("Unexpected argument");
        return -1;
    }

    return 0; // Success
}

// Function to get current timestamp
void get_timestamp(char *buffer, size_t len) {
    time_t now = time(NULL); // Get current time
    struct tm *tm_info = localtime(&now); // Convert to local time
    strftime(buffer, len, TIMESTAMP_FORMAT, tm_info); // Format timestamp
}
