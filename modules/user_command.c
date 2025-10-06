#include "../includes/user_command.h"
#include "../includes/utils.h"

// Parse the command type from the input string
CommandType parse_command_type(const char* cmd) {
    if (strncmp(cmd, "add ", 4) == 0) return CMD_ADD;
    if (strncmp(cmd, "cancel ", 7) == 0) return CMD_CANCEL;
    if (strcmp(cmd, "shutdown") == 0) return CMD_SHUTDOWN;
    return CMD_INVALID;
}

// Parse the "add" command and extract source and target
bool parse_add_command(const char* input, UserCommand* cmd) {
    return sscanf(input, "add %s %s", cmd->source, cmd->target) == 2;
}

// Parse commands with a single argument (e.g., status, cancel, sync)
bool parse_single_arg_command(const char* input, const char* prefix, UserCommand* cmd) {
    return sscanf(input, "%*s %s", cmd->source) == 1;
}

// Get user command from standard input
UserCommand get_user_command() {
    UserCommand cmd = {CMD_INVALID, "", ""};
    char input[MAX_CMD_LENGTH];

    printf("> ");
    if (!fgets(input, sizeof(input), stdin)) {
        perror("Error reading input");
        return cmd;
    }

    // Remove newline character from input
    input[strcspn(input, "\n")] = '\0';

    // Determine the command type
    cmd.type = parse_command_type(input);

    // Handle the command based on its type
    switch (cmd.type) {
        case CMD_ADD:
            if (!parse_add_command(input, &cmd)) {
                cmd.type = CMD_INVALID;
                printf("Error: add command requires <source> <target>\n");
            }
            break;
        case CMD_CANCEL:
            if (!parse_single_arg_command(input, 
                (cmd.type == CMD_CANCEL) ? "cancel " : "sync ", &cmd)) {
                cmd.type = CMD_INVALID;
                printf("Error: command requires <directory>\n");
            }
            break;
        case CMD_SHUTDOWN:
            break;  // No arguments needed
        case CMD_INVALID:
            printf("Error: Invalid command. Available commands:\n"
                   "  add <source> <target>\n"
                   "  cancel <source>\n"
                   "  shutdown\n");
            break;
    }

    return cmd;
}

// Convert a UserCommand to a string representation
char* user_command_to_string(const UserCommand* cmd) {
    if (!cmd) return NULL;

    char* result = NULL;
    switch (cmd->type) {
        case CMD_ADD:
            result = malloc(strlen("add ") + strlen(cmd->source) + strlen(cmd->target) + 2);
            if (result) sprintf(result, "add %s %s", cmd->source, cmd->target);
            break;
        case CMD_CANCEL:
            result = malloc(strlen("cancel ") + strlen(cmd->source) + 1);           
            if (result) sprintf(result, "cancel %s", cmd->source);
            break;
        case CMD_SHUTDOWN:
            result = malloc(strlen("shutdown") + 1);            
            if (result) sprintf(result, "shutdown");
            break;
        default:
            result = malloc(strlen("invalid") + 1);          
            if (result) sprintf(result, "invalid");
            break;
    }

    return result;
}

// Log the command to a log file with a timestamp
void log_command(FILE *log_file, UserCommand command) {
    char timestamp[64];
    get_timestamp(timestamp, sizeof(timestamp));

    char* command_str = user_command_to_string(&command);
    if (command_str) {
        fprintf(log_file, "[%s] Command %s\n", timestamp, command_str);
        free(command_str);
    } else {
        fprintf(log_file, "[%s] Command invalid\n", timestamp);
    }

    fflush(log_file);
}

// Parse the input string and populate the UserCommand structure
void parse_command(const char* input, UserCommand* cmd) {
    // Initialize with invalid command
    cmd->type = CMD_INVALID;
    memset(cmd->source, 0, MAX_CMD_LENGTH);
    memset(cmd->target, 0, MAX_CMD_LENGTH);

    char command[MAX_CMD_LENGTH];
    if (sscanf(input, "%s", command) != 1) {
        return;
    }

    // Determine the command type and extract arguments
    if (strncmp(command, "add", 3) == 0) {
        cmd->type = CMD_ADD;
        sscanf(input, "%*s %s %s", cmd->source, cmd->target);
    } else if (strncmp(command, "cancel", 6) == 0) {
        cmd->type = CMD_CANCEL;
        sscanf(input, "%*s %s", cmd->source);
    } else if (strncmp(command, "shutdown", 8) == 0) {
        cmd->type = CMD_SHUTDOWN;
    }
}