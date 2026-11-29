#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <pwd.h>
#include <string.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <ctype.h>
//George Zacharakis, AM 4876//
#define MAX_VARS 100

// Structure to hold shell variables
typedef struct {
    char *name;
    char *value;
} ShellVar;

ShellVar variables[MAX_VARS];  // Array to store variables
int var_count = 0;             // Counter for the number of variables

// Function to remove surrounding quotes from a string
char* trim_quotes(const char* value) {
    int len = strlen(value);
    if (len >= 2 && value[0] == '"' && value[len - 1] == '"') {
        char* trimmed = (char*)malloc((len - 1) * sizeof(char));
        strncpy(trimmed, value + 1, len - 2);  // Copy without quotes
        trimmed[len - 2] = '\0';               // Null-terminate the string
        return trimmed;
    }
    return strdup(value);  // No quotes found, return a copy of the original value
}

// Function to trim leading and trailing spaces from a string
char* trim_whitespace(char* str) {
    while (isspace((unsigned char)*str)) str++;  // Trim leading spaces
    if (*str == 0) return str;                   // If string is empty, return it
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;  // Trim trailing spaces
    end[1] = '\0';  // Null-terminate the trimmed string
    return str;
}

// Function to get the value of a variable by name
char* get_variable_value(const char* name) {
    for (int i = 0; i < var_count; i++) {
        if (strcmp(variables[i].name, name) == 0) {
            return variables[i].value;
        }
    }
    return NULL;  // Return NULL if the variable is not found
}

// Function to set a variable
void set_variable(const char* name, const char* value) {
    char *trimmed_value = trim_quotes(value);  // Trim surrounding quotes

    for (int i = 0; i < var_count; i++) {
        if (strcmp(variables[i].name, name) == 0) {
            free(variables[i].value);
            variables[i].value = strdup(trimmed_value);  // Update the value if the variable already exists
            free(trimmed_value);
            return;
        }
    }
    // Add a new variable if not found
    if (var_count < MAX_VARS) {
        variables[var_count].name = strdup(name);
        variables[var_count].value = strdup(trimmed_value);
        var_count++;
    } else {
        fprintf(stderr, "Variable storage limit reached!\n");
    }
    free(trimmed_value);
}

// Function to substitute variables in a command with their actual values
void substitute_variables(char* cmd) {
    char* dollar = strchr(cmd, '$');
    while (dollar != NULL) {
        char var_name[64];
        int i = 1;  // Start after the dollar sign
        while (dollar[i] != '\0' && dollar[i] != ' ' && dollar[i] != '$' && dollar[i] != '+' && dollar[i] != '-') {
            var_name[i - 1] = dollar[i];
            i++;
        }
        var_name[i - 1] = '\0';  // Null-terminate the variable name

        // Find the variable value
        char* value = get_variable_value(var_name);
        if (value != NULL) {
            // Replace $var with its value in the command
            char new_cmd[1024];
            strncpy(new_cmd, cmd, dollar - cmd);  // Copy part before the variable
            new_cmd[dollar - cmd] = '\0';         // Null-terminate the copied part
            strcat(new_cmd, value);               // Append the value of the variable
            strcat(new_cmd, dollar + i);          // Append the rest of the command (including operators)
            strcpy(cmd, new_cmd);                 // Copy the result back into cmd
        } else {
            // Remove the $var from the command
            char new_cmd[1024];
            strncpy(new_cmd, cmd, dollar - cmd);  // Copy part before the variable
            new_cmd[dollar - cmd] = '\0';         // Null-terminate the copied part
            strcat(new_cmd, dollar + i);          // Append the rest of the command
            strcpy(cmd, new_cmd);                 // Copy the result back into cmd
        }
        dollar = strchr(cmd, '$');  // Check for more variables
    }
}

// Custom strtok function to handle quoted strings (preserves strings inside quotes)
char* custom_strtok(char* str, const char* delim) {
    static char* last;
    char* token;
    int in_quotes = 0;

    if (str != NULL) {
        last = str;
    }

    if (last == NULL || *last == '\0') {
        return NULL;
    }

    token = last;

    while (*last != '\0') {
        if (*last == '"') {
            in_quotes = !in_quotes;  // Toggle in_quotes when encountering a quote
        } else if (!in_quotes && strchr(delim, *last) != NULL) {
            *last = '\0';
            last++;
            return token;
        }
        last++;
    }

    last = NULL;  // End of string
    return token;
}

// Function to handle input redirection (<)
int handle_input_redirection(char **args) {
    int i = 0;
    int fd;

    while (args[i] != NULL) {
        if (strcmp(args[i], "<") == 0) {  // Input redirection
            fd = open(args[i + 1], O_RDONLY);
            if (fd < 0) {
                perror("Failed to open file for input redirection");
                return -1;
            }
            dup2(fd, STDIN_FILENO);  // Redirect stdin to the file
            close(fd);
            args[i] = NULL;  // Remove the redirection part from args
            return 0;
        }
        i++;
    }
    return 0;  // No input redirection found, return success
}

// Function to handle output redirection (> or >>)
int handle_output_redirection(char **args) {
    int i = 0;
    int fd;

    while (args[i] != NULL) {
        if (strcmp(args[i], ">") == 0) {  // Output redirection (overwrite)
            fd = open(args[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) {
                perror("Failed to open file for output redirection");
                return -1;
            }
            dup2(fd, STDOUT_FILENO);  // Redirect stdout to the file
            close(fd);  // Close the file descriptor
            args[i] = NULL;  // Remove the redirection part from args
            args[i + 1] = NULL;  // Remove the file name from args
            return 0;
        } else if (strcmp(args[i], ">>") == 0) {  // Output redirection (append)
            fd = open(args[i + 1], O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) {
                perror("Failed to open file for append output redirection");
                return -1;
            }
            dup2(fd, STDOUT_FILENO);  // Redirect stdout to the file
            close(fd);  // Close the file descriptor
            args[i] = NULL;  // Remove the redirection part from args
            args[i + 1] = NULL;  // Remove the file name from args
            return 0;
        }
        i++;
    }
    return 0;
}

// Function to handle variable assignments
void handle_variable_assignment(char* command) {
    char *equal_pos = strchr(command, '=');

    if (equal_pos != NULL) {
        *equal_pos = '\0';  // Split by '='
        char *var_name = trim_whitespace(command);  // Trim spaces around variable name
        char *var_value = trim_whitespace(equal_pos + 1);  // Trim spaces around variable value

        set_variable(var_name, var_value);  // Set the variable
    }
}

// Function to execute commands and handle redirection
void process_redirect_and_execute(char *cmd) {
    char *args[64];
    int i = 0;

    // Split the command and arguments
    args[i] = strtok(cmd, " ");
    while (args[i] != NULL) {
        i++;
        args[i] = strtok(NULL, " ");
    }

    // Handle input and output redirection
    handle_input_redirection(args);
    handle_output_redirection(args);

    // Execute the command
    if (execvp(args[0], args) == -1) {
        perror("Command execution failed");
    }
}

// Preprocesses a command string to insert spaces around operators like |, >, <
void preprocess_command(char* cmd) {
    char temp[1024];
    int j = 0;
    int in_quotes = 0;

    for (int i = 0; cmd[i] != '\0'; i++) {
        if (cmd[i] == '"') {
            in_quotes = !in_quotes;  // Toggle quotes
        }
        if (!in_quotes && (cmd[i] == '>' || cmd[i] == '<' || cmd[i] == '|' || cmd[i] == ';')) {
            if (i > 0 && cmd[i - 1] != ' ') {
                temp[j++] = ' ';
            }
            temp[j++] = cmd[i];
            if (cmd[i + 1] != ' ') {
                temp[j++] = ' ';
            }
        } else {
            temp[j++] = cmd[i];
        }
    }
    temp[j] = '\0';
    strcpy(cmd, temp);
}

// Function to handle pipelines and redirection
void process_pipes_and_redirects(char *cmd) {
    char *pipe_segments[64];
    char *args[64];
    int num_pipes = 0;
    int fd[2];
    pid_t pid;
    int in_fd = 0;
    int i = 0;

    // Split the command into segments based on pipes
    pipe_segments[i] = strtok(cmd, "|");
    while (pipe_segments[i] != NULL) {
        i++;
        pipe_segments[i] = strtok(NULL, "|");
    }
    num_pipes = i - 1;

    for (int j = 0; j <= num_pipes; j++) {
        if (j < num_pipes) {
            if (pipe(fd) == -1) {
                perror("Pipe creation failed");
                exit(EXIT_FAILURE);
            }
        }

        if ((pid = fork()) == -1) {
            perror("Fork failed");
            exit(EXIT_FAILURE);
        }

        if (pid == 0) {  // Child process
            if (in_fd != 0) {
                dup2(in_fd, STDIN_FILENO);
                close(in_fd);
            }

            if (j < num_pipes) {
                close(fd[0]);
                dup2(fd[1], STDOUT_FILENO);
                close(fd[1]);
            }

            i = 0;
            args[i] = strtok(pipe_segments[j], " ");
            while (args[i] != NULL) {
                i++;
                args[i] = strtok(NULL, " ");
            }

            if (j == 0) {
                if (handle_input_redirection(args) != 0) {
                    exit(EXIT_FAILURE);
                }
            }

            if (j == num_pipes) {
                handle_output_redirection(args);
            }

            if (execvp(args[0], args) == -1) {
                perror("Command execution failed");
                exit(EXIT_FAILURE);
            }
        } else {  // Parent process
            if (j < num_pipes) {
                close(fd[1]);
            }
            in_fd = fd[0];

            wait(NULL);
        }
    }

    if (in_fd != 0) {
        close(in_fd);
    }
}

int main() {
    char cwd[PATH_MAX];
    char *user;
    const char *am = "csd4876";
    char command[1024];
    char *cmd;
    pid_t pid;

    while (1) {
        // Get the current working directory
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            perror("getcwd() error");
            return 1;
        }

        // Get the current logged-in user
        user = getlogin();
        if (user == NULL) {
            perror("getlogin() error");
            return 1;
        }

        // Print the shell prompt
        printf("%s-hy345sh@%s:%s$ ", am, user, cwd);

        // Read user input
        if (fgets(command, sizeof(command), stdin) == NULL) {
            perror("fgets() error");
            continue;
        }

        // Remove the newline character from input
        command[strcspn(command, "\n")] = 0;

        // Skip empty commands
        if (strlen(command) == 0 || strcmp(command, "") == 0) {
            continue;
        }

        // Preprocess the command for redirection symbols
        preprocess_command(command);

        // Split the command by semicolons
        cmd = strtok(command, ";");

        while (cmd != NULL) {
            cmd = trim_whitespace(cmd);

            if (strlen(cmd) == 0) {
                cmd = strtok(NULL, ";");
                continue;
            }

            // Handle the exit command
            if (strcmp(cmd, "exit") == 0) {
                break;
            }

            // Handle variable assignments
            if (strchr(cmd, '=') != NULL) {
                handle_variable_assignment(cmd);
            } else {
                // Substitute any variables in the command
                substitute_variables(cmd);

                // Check if the command contains pipes
                if (strchr(cmd, '|') != NULL) {
                    process_pipes_and_redirects(cmd);  // Handle pipes
                } else {
                    // Fork a new process to handle the command
                    pid = fork();
                    if (pid < 0) {
                        perror("Fork failed");
                        continue;
                    } else if (pid == 0) {  // Child process
                        process_redirect_and_execute(cmd);  // Handle redirection and execute
                        exit(EXIT_FAILURE);
                    } else {  // Parent process
                        wait(NULL);  // Wait for the child process to finish
                    }
                }
            }

            // Move to the next command
            cmd = strtok(NULL, ";");
        }
    }
    return 0;
}
