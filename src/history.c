#include "../include/myshell.h"

// Note: command_history is defined in main.c

// Initialize history system
void init_history(void) {
    command_history.count = 0;
    command_history.current_index = -1;
}

// Add command to history
void add_to_history(const char *command) {
    if (command == NULL || strlen(command) == 0) {
        return;
    }

    // Don't add duplicate consecutive commands
    if (command_history.count > 0) {
        if (strcmp(command_history.commands[command_history.count - 1], command) == 0) {
            return;
        }
    }

    // Add command to history
    strncpy(command_history.commands[command_history.count], command, MAX_COMMAND_LENGTH - 1);
    command_history.commands[command_history.count][MAX_COMMAND_LENGTH - 1] = '\0';
    command_history.count++;

    // Limit history size
    if (command_history.count >= MAX_HISTORY_SIZE) {
        // Shift history to make room (simple approach)
        for (int i = 0; i < MAX_HISTORY_SIZE - 1; i++) {
            strcpy(command_history.commands[i], command_history.commands[i + 1]);
        }
        command_history.count = MAX_HISTORY_SIZE - 1;
    }
}

// Save history to file
void save_history(void) {
    const char *home = getenv("HOME");
    if (home == NULL) return;

    char history_file[MAX_PATH_LENGTH];
    snprintf(history_file, sizeof(history_file), "%s/.myshell_history", home);

    FILE *fp = fopen(history_file, "w");
    if (fp == NULL) {
        return;
    }

    for (int i = 0; i < command_history.count; i++) {
        fprintf(fp, "%s\n", command_history.commands[i]);
    }

    fclose(fp);
}

// Load history from file
void load_history(void) {
    const char *home = getenv("HOME");
    if (home == NULL) return;

    char history_file[MAX_PATH_LENGTH];
    snprintf(history_file, sizeof(history_file), "%s/.myshell_history", home);

    FILE *fp = fopen(history_file, "r");
    if (fp == NULL) {
        return;
    }

    char line[MAX_COMMAND_LENGTH];
    while (fgets(line, sizeof(line), fp) != NULL) {
        // Remove newline character
        line[strcspn(line, "\n")] = '\0';

        if (strlen(line) > 0) {
            add_to_history(line);
        }
    }

    fclose(fp);
}

// Get command from history by index
char* get_history(int index) {
    if (index < 0 || index >= command_history.count) {
        return NULL;
    }

    return command_history.commands[index];
}

// Print command history
void print_history(void) {
    for (int i = 0; i < command_history.count; i++) {
        printf("%d  %s\n", i + 1, command_history.commands[i]);
    }
}
