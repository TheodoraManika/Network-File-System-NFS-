#ifndef CLIENT_H
#define CLIENT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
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
#include <pthread.h>
#include <dirent.h>
#include <sys/select.h>
#include <unistd.h>
#include <getopt.h>
#include "../includes/utils.h"

void handle_list_command(int client_socket, const char *dir_path);
void handle_pull_command(int client_socket, const char *file_path);
void handle_push_command(int client_socket, const char *file_path, int chunk_size, const char *data, int data_len);
int parse_port_arg(int argc, char *argv[]);
void signal_handler(int sig);
void *client_handler(void *arg);

// Global variables
extern int client_socket;
extern int shutdown_flag;

#endif // CLIENT_Hint parse_port_arg(int argc, char *argv[]);
