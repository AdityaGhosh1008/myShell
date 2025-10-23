#include "../include/myshell.h"
#include "../include/packagemanager.h"

// Global variables
History command_history;
struct termios original_termios;
int shell_running = 1;
char current_directory[MAX_PATH_LENGTH];

// Signal handler for SIGINT (Ctrl+C)
void handle_sigint(int sig) {
    printf("\n");
    if (shell_running) {
        printf("%s", get_prompt());
        fflush(stdout);
    }
}

// Signal handler for SIGTSTP (Ctrl+Z)
void handle_sigtstp(int sig) {
    // For now, just ignore SIGTSTP
    // In a full implementation, this would handle job control
}

// Setup signal handlers
void setup_signal_handlers(void) {
    // Handle SIGINT (Ctrl+C)
    signal(SIGINT, handle_sigint);

    // Handle SIGTSTP (Ctrl+Z) - for now, just ignore it
    signal(SIGTSTP, SIG_IGN);

    // Ignore SIGQUIT
    signal(SIGQUIT, SIG_IGN);
}

// Setup terminal for line-buffered mode (simpler and more compatible)
void setup_terminal(void) {
    // Don't modify terminal settings - use standard line-buffered input
    // This ensures compatibility with all terminal environments
}

// Restore original terminal settings
void restore_terminal(void) {
    // No terminal modifications to restore
}

// Get the shell prompt
char* get_prompt(void) {
    static char prompt[MAX_PATH_LENGTH + 10];

    // Get current working directory
    if (getcwd(current_directory, sizeof(current_directory)) == NULL) {
        strcpy(current_directory, "unknown");
    }

    // Create prompt: "user@host:current_dir$ "
    snprintf(prompt, sizeof(prompt), "%s$ ", current_directory);

    return prompt;
}

// Main shell loop
void main_loop(void) {
    char input[MAX_COMMAND_LENGTH];
    int history_index = -1;

    printf("Welcome to MyShell! Type 'exit' to quit.\n");

    while (shell_running) {
        // Show prompt only if interactive
        if (isatty(STDIN_FILENO)) {
            printf("%s", get_prompt());
            fflush(stdout);
        }

        // Read input - use fgets for both modes to ensure commands execute
        if (fgets(input, sizeof(input), stdin) == NULL) {
            return; // EOF or error
        }

        // Remove newline
        input[strcspn(input, "\n")] = '\0';

        // If line is empty, continue
        if (strlen(input) == 0) {
            continue;
        }

        // Trim whitespace and check if empty
        trim_whitespace(input);
        if (strlen(input) == 0) {
            continue;
        }

        // Add to history
        add_to_history(input);

        // Parse and execute command
        Command *cmd = parse_command(input);
        if (cmd) {
            execute_command(cmd);
            free_command(cmd);
        }
    }
}

// Main function
int main(int argc, char *argv[]) {
    // Initialize history
    init_history();

    // Setup signal handlers
    setup_signal_handlers();

    // Setup terminal (only if interactive)
    if (isatty(STDIN_FILENO)) {
        setup_terminal();
    }

    // Load command history
    load_history();

    // Auto-detect and set package manager backend based on distribution
    {
        // First, try to load saved backend configuration
        PackageManagerBackend saved_backend = pkg_load_backend_config();

        if (saved_backend != BACKEND_CUSTOM) {
            // Use saved backend if available and valid
            BackendInfo backend_info;
            if (pkg_get_backend_info(saved_backend, &backend_info) == 0 && backend_info.available) {
                pkg_set_backend(saved_backend);
                printf("Loaded saved backend configuration: %s\n", backend_info.name);
            } else {
                // Saved backend not available, fall back to auto-detection
                saved_backend = BACKEND_CUSTOM;
            }
        }

        // If no valid saved backend, auto-detect based on distribution
        if (saved_backend == BACKEND_CUSTOM) {
            PackageManagerBackend detected_backend = pkg_detect_distribution_backend();
            char* dist_name = pkg_get_distribution_name();

            if (detected_backend != BACKEND_CUSTOM) {
                pkg_set_backend(detected_backend);

                // Get backend name for display
                BackendInfo backend_info;
                if (pkg_get_backend_info(detected_backend, &backend_info) == 0) {
                    // Save the detected backend for future runs
                    if (pkg_save_backend_config(detected_backend) == 0) {
                        printf("Auto-detected distribution: %s\n", dist_name);
                        printf("Using and saved package manager backend: %s\n", backend_info.name);
                    } else {
                        printf("Warning: Could not save backend configuration\n");
                        printf("Auto-detected distribution: %s\n", dist_name);
                        printf("Using package manager backend: %s\n", backend_info.name);
                    }
                } else {
                    printf("Warning: Could not get backend info\n");
                    printf("Auto-detected distribution: %s\n", dist_name);
                    printf("Using package manager backend: Unknown\n");
                }
            } else {
                printf("Could not detect distribution, using custom backend\n");
                printf("Use 'pkg backend' command to set a specific backend\n");
            }
        }
    }

    // Run main loop
    main_loop();

    // Save history
    save_history();

    // Restore terminal (only if interactive)
    if (isatty(STDIN_FILENO)) {
        restore_terminal();
    }

    printf("\nGoodbye!\n");
    return 0;
}
