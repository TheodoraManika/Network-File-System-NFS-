#ifndef CONSOLE_H
#define CONSOLE_H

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
#include "../includes/utils.h"
#include "../includes/user_command.h"

#define MAX_BUFFER_SIZE 4096
#define MAX_HOST_LENGTH 256

// Global variables
extern FILE *log_file;
extern int server_socket;
extern int shutdown_flag;
extern pthread_t response_thread;

int connect_to_manager(const char *host_ip, int host_port);
void *response_handler(void *arg);
void send_command_to_manager(const UserCommand *cmd);
void signal_handler(int sig);

#endif // CONSOLE_H