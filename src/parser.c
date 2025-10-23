#include "../include/myshell.h"

// Tokenize string by spaces, but respect quotes
char** tokenize(char *str, int *count) {
    if (str == NULL || count == NULL) return NULL;

    char **tokens = safe_malloc(MAX_ARGUMENTS * sizeof(char*));
    *count = 0;

    char *token_start = str;
    int in_single_quote = 0;
    int in_double_quote = 0;
    int i = 0;

    while (str[i] != '\0' && *count < MAX_ARGUMENTS - 1) {
        if (str[i] == '\'' && !in_double_quote) {
            in_single_quote = !in_single_quote;
            if (in_single_quote) {
                token_start = &str[i + 1];
            } else {
                str[i] = '\0';
                if (token_start != &str[i]) {
                    tokens[*count] = safe_strdup(token_start);
                    (*count)++;
                }
                token_start = &str[i + 1];
            }
        } else if (str[i] == '"' && !in_single_quote) {
            in_double_quote = !in_double_quote;
            if (in_double_quote) {
                token_start = &str[i + 1];
            } else {
                str[i] = '\0';
                if (token_start != &str[i]) {
                    tokens[*count] = safe_strdup(token_start);
                    (*count)++;
                }
                token_start = &str[i + 1];
            }
        } else if (!in_single_quote && !in_double_quote && isspace(str[i])) {
            str[i] = '\0';
            if (token_start != &str[i]) {
                tokens[*count] = safe_strdup(token_start);
                (*count)++;
            }
            token_start = &str[i + 1];
        }
        i++;
    }

    // Handle last token
    if (token_start != &str[i] && *count < MAX_ARGUMENTS - 1) {
        tokens[*count] = safe_strdup(token_start);
        (*count)++;
    }

    tokens[*count] = NULL;
    return tokens;
}

// Handle redirection operators (<, >, >>)
int handle_redirection(char **tokens, int *count, Command *cmd) {
    if (tokens == NULL || cmd == NULL) return 0;

    int i = 0;
    while (tokens[i] != NULL) {
        if (strcmp(tokens[i], "<") == 0) {
            // Input redirection
            if (cmd->input_file != NULL) {
                print_error("multiple input redirection");
                return -1;
            }
            if (tokens[i + 1] == NULL) {
                print_error("missing filename for input redirection");
                return -1;
            }
            cmd->input_file = safe_strdup(tokens[i + 1]);

            // Remove redirection from tokens
            free(tokens[i]);
            free(tokens[i + 1]);
            for (int j = i; tokens[j + 2] != NULL; j++) {
                tokens[j] = tokens[j + 2];
            }
            tokens[*count - 2] = NULL;
            *count -= 2;
        } else if (strcmp(tokens[i], ">") == 0) {
            // Output redirection
            if (cmd->output_file != NULL) {
                print_error("multiple output redirection");
                return -1;
            }
            if (tokens[i + 1] == NULL) {
                print_error("missing filename for output redirection");
                return -1;
            }
            cmd->output_file = safe_strdup(tokens[i + 1]);
            cmd->append_output = 0;

            // Remove redirection from tokens
            free(tokens[i]);
            free(tokens[i + 1]);
            for (int j = i; tokens[j + 2] != NULL; j++) {
                tokens[j] = tokens[j + 2];
            }
            tokens[*count - 2] = NULL;
            *count -= 2;
        } else if (strcmp(tokens[i], ">>") == 0) {
            // Append output redirection
            if (cmd->output_file != NULL) {
                print_error("multiple output redirection");
                return -1;
            }
            if (tokens[i + 1] == NULL) {
                print_error("missing filename for output redirection");
                return -1;
            }
            cmd->output_file = safe_strdup(tokens[i + 1]);
            cmd->append_output = 1;

            // Remove redirection from tokens
            free(tokens[i]);
            free(tokens[i + 1]);
            for (int j = i; tokens[j + 2] != NULL; j++) {
                tokens[j] = tokens[j + 2];
            }
            tokens[*count - 2] = NULL;
            *count -= 2;
        } else if (strcmp(tokens[i], "&") == 0 && tokens[i + 1] == NULL) {
            // Background execution
            cmd->background = 1;

            // Remove & from tokens
            free(tokens[i]);
            tokens[i] = NULL;
            *count -= 1;
        } else {
            i++;
        }
    }

    return 0;
}

// Parse a command string into a Command structure
Command* parse_command(char *input) {
    if (input == NULL) return NULL;

    Command *cmd = safe_malloc(sizeof(Command));
    memset(cmd, 0, sizeof(Command));

    // Tokenize input
    int token_count;
    char **tokens = tokenize(input, &token_count);

    if (token_count == 0) {
        free(tokens);
        free(cmd);
        return NULL;
    }

    // Handle redirection and background
    if (handle_redirection(tokens, &token_count, cmd) != 0) {
        free_command(cmd);
        free(tokens);
        return NULL;
    }

    // Set command and arguments
    cmd->command = safe_strdup(tokens[0]);
    cmd->argument_count = token_count;

    if (token_count > 0) {
        cmd->arguments = safe_malloc((token_count + 1) * sizeof(char*));
        for (int i = 0; i < token_count; i++) {
            cmd->arguments[i] = safe_strdup(tokens[i]);
        }
        cmd->arguments[token_count] = NULL;
    }

    // Free tokens
    for (int i = 0; i < token_count; i++) {
        free(tokens[i]);
    }
    free(tokens);

    return cmd;
}

// Free a Command structure
void free_command(Command *cmd) {
    if (cmd == NULL) return;

    if (cmd->command) free(cmd->command);
    if (cmd->arguments) {
        for (int i = 0; cmd->arguments[i] != NULL; i++) {
            free(cmd->arguments[i]);
        }
        free(cmd->arguments);
    }
    if (cmd->input_file) free(cmd->input_file);
    if (cmd->output_file) free(cmd->output_file);

    free(cmd);
}

// Handle pipes (for now, just return single command)
int handle_pipes(char **tokens, int count, Command ***commands, int *num_commands) {
    // For now, just handle single command (no pipes)
    // TODO: Implement pipe handling

    *num_commands = 1;
    *commands = safe_malloc(sizeof(Command*));
    (*commands)[0] = NULL;

    // Create a temporary string for parsing
    char temp[MAX_COMMAND_LENGTH] = {0};
    int temp_pos = 0;

    for (int i = 0; i < count && tokens[i] != NULL; i++) {
        if (strcmp(tokens[i], "|") == 0) {
            // For now, treat pipe as command separator
            break;
        }

        if (temp_pos > 0) {
            temp[temp_pos++] = ' ';
        }

        strcpy(&temp[temp_pos], tokens[i]);
        temp_pos += strlen(tokens[i]);
    }

    if (strlen(temp) > 0) {
        (*commands)[0] = parse_command(temp);
    }

    return 0;
}
