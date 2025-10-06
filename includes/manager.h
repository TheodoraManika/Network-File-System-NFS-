#ifndef MANAGER_H
#define MANAGER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "../includes/utils.h"
#include "../includes/file_utils.h"
#include "../includes/sync_info.h"
#include "../includes/user_command.h"
#include "../includes/queue.h"

#define MAX_BUFFER_SIZE 4096
#define MAX_PATH_LENGTH 1024
#define MAX_HOSTNAME_LENGTH 256
#define MAX_FILENAME_LENGTH 256
#define MAX_HOST_PORT_LENGTH 64


// Global variables
extern Queue* task_queue;
extern pthread_mutex_t queue_mutex;
extern pthread_cond_t queue_not_empty;
extern pthread_cond_t queue_not_full;
extern int active_workers;
extern int shutdown_flag;
extern FILE* log_file;
extern SyncInfoStore* sync_store;
extern int console_socket;
extern int server_socket;
extern int buffer_size;

// Todo implement these
void *worker_thread(void *arg);
int connect_to_host(const char *hostname, int port);
int process_config_file(const char *config_file);
int parse_directory_string(const char *dir_string, char *dir_path, char *host, int *port);
int handle_add_command(const char *source, const char *target);
int handle_cancel_command(const char *source);
int handle_shutdown_command();
void send_response(const char *response);
void log_message(const char *message);
void *console_handler(void *arg);

#endif