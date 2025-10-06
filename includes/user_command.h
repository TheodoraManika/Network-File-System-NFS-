#ifndef USER_COMMAND_H
#define USER_COMMAND_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "utils.h"


// Enum representing different types of user commands
typedef enum {
    CMD_ADD,       // Add command
    CMD_CANCEL,    // Cancel command
    CMD_SHUTDOWN,  // Shutdown command
    CMD_INVALID    // Invalid command
} CommandType;

// Struct representing a user command with its type and arguments
typedef struct {
    CommandType type;               // Type of the command
    char source[MAX_CMD_LENGTH];    // Source argument of the command
    char target[MAX_CMD_LENGTH];    // Target argument of the command
} UserCommand;

// Parses a command string and returns the corresponding CommandType
CommandType parse_command_type(const char* cmd);

// Parses a single-argument command with a specific prefix
bool parse_single_arg_command(const char* input, const char* prefix, UserCommand* cmd);

// Reads and parses a user command from input
UserCommand get_user_command();

// Converts a UserCommand struct to a string representation
char* user_command_to_string(const UserCommand* cmd);

// Logs a user command to the specified log file
void log_command(FILE *log_file, UserCommand command);

// Parses a raw input string into a UserCommand struct
void parse_command(const char* input, UserCommand* cmd);

#endif // USER_COMMAND_H