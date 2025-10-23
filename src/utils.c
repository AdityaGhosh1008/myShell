#include "../include/myshell.h"

// Trim leading and trailing whitespace from string
void trim_whitespace(char *str) {
    if (str == NULL) return;

    char *end;

    // Trim leading space
    while (isspace((unsigned char)*str)) str++;

    if (*str == 0) {
        return;
    }

    // Trim trailing space
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;

    // Write new null terminator
    end[1] = '\0';
}

// Check if command is a built-in
int is_builtin(const char *command) {
    if (command == NULL) return 0;

    const char *builtins[] = {
        // Core shell commands
        "cd", "pwd", "exit", "history", "export", "echo",

        // File operation commands
        "cat", "ls", "head", "tail", "grep", "find",
        "mkdir", "rm", "cp", "mv", "touch",

        // Text processing commands
        "sort", "wc", "uniq", "cut", "tr",

        // Package manager commands
        "pkg",

        NULL
    };

    for (int i = 0; builtins[i] != NULL; i++) {
        if (strcmp(command, builtins[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

// Expand ~ to home directory
char* expand_path(const char *path) {
    if (path == NULL) return NULL;

    // If path doesn't start with ~, return copy as-is
    if (path[0] != '~') {
        return safe_strdup(path);
    }

    // Get home directory
    const char *home = getenv("HOME");
    if (home == NULL) {
        home = getpwuid(getuid())->pw_dir;
    }

    if (home == NULL) {
        return safe_strdup(path);
    }

    // If ~ is the only character, return home
    if (path[1] == '\0' || path[1] == '/') {
        if (path[1] == '\0') {
            return safe_strdup(home);
        } else {
            char *expanded = safe_malloc(strlen(home) + strlen(path));
            strcpy(expanded, home);
            strcat(expanded, path + 1);
            return expanded;
        }
    }

    // Handle ~username (for now, just return original)
    return safe_strdup(path);
}

// Expand environment variables in string
char* expand_variables(const char *str) {
    if (str == NULL) return NULL;

    char *result = safe_malloc(strlen(str) * 2); // Allocate enough space
    char *result_ptr = result;
    const char *str_ptr = str;

    while (*str_ptr != '\0') {
        if (*str_ptr == '$') {
            str_ptr++;

            // Handle $VAR
            if (*str_ptr == '{') {
                // Handle ${VAR}
                str_ptr++;
                const char *var_start = str_ptr;
                while (*str_ptr != '\0' && *str_ptr != '}') {
                    str_ptr++;
                }

                if (*str_ptr == '}') {
                    char var_name[256];
                    strncpy(var_name, var_start, str_ptr - var_start);
                    var_name[str_ptr - var_start] = '\0';

                    const char *var_value = getenv(var_name);
                    if (var_value != NULL) {
                        strcpy(result_ptr, var_value);
                        result_ptr += strlen(var_value);
                    }

                    str_ptr++;
                } else {
                    // Handle $VAR (without braces)
                    const char *var_start = str_ptr;
                    while (*str_ptr != '\0' && (isalnum(*str_ptr) || *str_ptr == '_')) {
                        str_ptr++;
                    }

                    char var_name[256];
                    strncpy(var_name, var_start, str_ptr - var_start);
                    var_name[str_ptr - var_start] = '\0';

                    const char *var_value = getenv(var_name);
                    if (var_value != NULL) {
                        strcpy(result_ptr, var_value);
                        result_ptr += strlen(var_value);
                    }
                }
            } else {
                *result_ptr++ = '$';
            }
        } else {
            *result_ptr++ = *str_ptr++;
        }
    }

    *result_ptr = '\0';

    // If no expansion occurred, return copy of original
    if (strcmp(result, str) == 0) {
        free(result);
        return safe_strdup(str);
    }

    return result;
}

// Print error message to stderr
void print_error(const char *message) {
    if (message == NULL) return;

    fprintf(stderr, "myshell: %s\n", message);
}

// Safe memory allocation with error checking
void* safe_malloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr == NULL) {
        print_error("memory allocation failed");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

// Safe string duplication with error checking
char* safe_strdup(const char *str) {
    if (str == NULL) return NULL;

    char *dup = strdup(str);
    if (dup == NULL) {
        print_error("memory allocation failed");
        exit(EXIT_FAILURE);
    }
    return dup;
}
