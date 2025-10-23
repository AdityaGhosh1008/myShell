#include "../include/myshell.h"
#include "../include/packagemanager.h"
#include <sqlite3.h>

// Built-in: cd - change directory
int builtin_cd(Command *cmd) {
    if (cmd == NULL) return -1;

    static char previous_directory[MAX_PATH_LENGTH] = "";

    // Get current directory before changing
    char current_dir[MAX_PATH_LENGTH];
    if (getcwd(current_dir, sizeof(current_dir)) == NULL) {
        strcpy(current_dir, "");
    }

    const char *target_dir = "~"; // Default to home directory

    if (cmd->argument_count > 1) {
        target_dir = cmd->arguments[1];
    }

    // Handle special case: cd - (go to previous directory)
    if (strcmp(target_dir, "-") == 0) {
        if (strlen(previous_directory) == 0) {
            print_error("cd: no previous directory");
            return -1;
        }
        target_dir = previous_directory;
    }

    // Expand ~ to home directory
    char *expanded_path = expand_path(target_dir);
    if (expanded_path == NULL) {
        print_error("cd: path expansion failed");
        return -1;
    }

    // Expand environment variables
    char *final_path = expand_variables(expanded_path);
    free(expanded_path);

    if (final_path == NULL) {
        print_error("cd: variable expansion failed");
        return -1;
    }

    // Handle relative paths like .. manually for better control
    char resolved_path[MAX_PATH_LENGTH];
    if (strcmp(final_path, "..") == 0) {
        // Go to parent directory
        strcpy(resolved_path, current_dir);
        char *last_slash = strrchr(resolved_path, '/');
        if (last_slash != NULL) {
            if (last_slash == resolved_path) {
                // Root directory
                strcpy(resolved_path, "/");
            } else {
                *last_slash = '\0';
            }
        }
    } else if (strcmp(final_path, ".") == 0) {
        // Stay in current directory
        strcpy(resolved_path, current_dir);
    } else {
        // Use the expanded path as-is
        strcpy(resolved_path, final_path);
    }

    // Attempt to change directory
    if (chdir(resolved_path) != 0) {
        print_error("cd: no such file or directory");
        free(final_path);
        return -1;
    }

    // Store current directory as previous (only if we successfully changed)
    if (strlen(current_dir) > 0) {
        strcpy(previous_directory, current_dir);
    }

    free(final_path);

    // Update PWD environment variable
    char cwd[MAX_PATH_LENGTH];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        setenv("PWD", cwd, 1);
    }

    return 0;
}

// Built-in: pwd - print working directory
int builtin_pwd(Command *cmd) {
    (void)cmd; // Unused parameter

    char cwd[MAX_PATH_LENGTH];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        print_error("pwd: failed to get current directory");
        return -1;
    }

    printf("%s\n", cwd);
    return 0;
}

// Built-in: exit - exit the shell
int builtin_exit(Command *cmd) {
    (void)cmd; // Unused parameter

    shell_running = 0;
    return 0;
}

// Built-in: history - show command history
int builtin_history(Command *cmd) {
    (void)cmd; // Unused parameter

    print_history();
    return 0;
}

// Built-in: export - set environment variables
int builtin_export(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        // Show all environment variables
        extern char **environ;
        for (char **env = environ; *env != NULL; env++) {
            printf("%s\n", *env);
        }
        return 0;
    }

    // Set environment variable
    char *arg = cmd->arguments[1];
    char *equal_sign = strchr(arg, '=');

    if (equal_sign == NULL) {
        print_error("export: invalid format");
        return -1;
    }

    *equal_sign = '\0';
    char *name = arg;
    char *value = equal_sign + 1;

    if (setenv(name, value, 1) != 0) {
        print_error("export: failed to set environment variable");
        return -1;
    }

    return 0;
}

// Built-in: echo - print arguments
int builtin_echo(Command *cmd) {
    if (cmd == NULL) return 0;

    int start_arg = 1; // Skip command name

    for (int i = start_arg; i < cmd->argument_count; i++) {
        if (i > start_arg) {
            printf(" ");
        }

        // Expand environment variables in arguments
        char *expanded = expand_variables(cmd->arguments[i]);
        if (expanded) {
            printf("%s", expanded);
            free(expanded);
        } else {
            printf("%s", cmd->arguments[i]);
        }
    }

    printf("\n");
    return 0;
}

// Package manager commands
int builtin_pkg_init(Command *cmd) {
    (void)cmd; // Unused parameter
    return pkg_init_database();
}

int builtin_pkg_install(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("pkg install: missing package name");
        return -1;
    }
    return pkg_install(cmd->arguments[2]);
}

int builtin_pkg_remove(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("pkg remove: missing package name");
        return -1;
    }
    return pkg_remove(cmd->arguments[2]);
}

int builtin_pkg_update(Command *cmd) {
    (void)cmd; // Unused parameter
    return pkg_update();
}

int builtin_pkg_search(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("pkg search: missing search query");
        return -1;
    }
    return pkg_search(cmd->arguments[2]);
}

int builtin_pkg_list(Command *cmd) {
    (void)cmd; // Unused parameter
    return pkg_list_installed();
}

int builtin_pkg_info(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("pkg info: missing package name");
        return -1;
    }
    return pkg_info(cmd->arguments[2]);
}

int builtin_pkg_repo_add(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 4) {
        print_error("pkg repo-add: missing name or URL");
        return -1;
    }
    return pkg_repo_add(cmd->arguments[2], cmd->arguments[3]);
}

int builtin_pkg_repo_list(Command *cmd) {
    (void)cmd; // Unused parameter
    return pkg_repo_list();
}

int builtin_pkg_backend_list(Command *cmd) {
    (void)cmd; // Unused parameter

    BackendInfo *backends;
    int count;

    if (pkg_detect_backends(&backends, &count) != 0) {
        print_error("Cannot detect available backends");
        return -1;
    }

    printf("Available package manager backends:\n");
    for (int i = 0; i < count; i++) {
        printf("  %s [%s]\n",
               backends[i].name,
               backends[i].available ? "available" : "unavailable");
    }

    printf("\nCurrent backend: ");
    PackageManagerBackend current = pkg_get_current_backend();
    BackendInfo current_info;
    if (pkg_get_backend_info(current, &current_info) == 0) {
        printf("%s\n", current_info.name);
    } else {
        printf("unknown\n");
    }

    pkg_free_backends(backends, count);
    return 0;
}

int builtin_pkg_backend_set(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("pkg backend-set: missing backend name");
        return -1;
    }

    const char *backend_name = cmd->arguments[2]; // Backend name is in arguments[2]
    printf("DEBUG: Trying to set backend to: '%s'\n", backend_name);
    PackageManagerBackend backend = BACKEND_CUSTOM;

    // Map backend name to enum
    if (strcmp(backend_name, "pacman") == 0) {
        backend = BACKEND_PACMAN;
    } else if (strcmp(backend_name, "apt") == 0) {
        backend = BACKEND_APT;
    } else if (strcmp(backend_name, "yum") == 0) {
        backend = BACKEND_YUM;
    } else if (strcmp(backend_name, "dnf") == 0) {
        backend = BACKEND_DNF;
    } else if (strcmp(backend_name, "zypper") == 0) {
        backend = BACKEND_ZYPPER;
    } else if (strcmp(backend_name, "apk") == 0) {
        backend = BACKEND_APK;
    } else if (strcmp(backend_name, "custom") == 0) {
        backend = BACKEND_CUSTOM;
    } else {
        printf("DEBUG: No match found for backend name: '%s'\n", backend_name);
        print_error("Unknown backend. Available: pacman, apt, yum, dnf, zypper, apk, custom");
        return -1;
    }

    // Check if backend is available
    BackendInfo info;
    if (pkg_get_backend_info(backend, &info) == 0 && !info.available && backend != BACKEND_CUSTOM) {
        print_error("Backend not available on this system");
        return -1;
    }

    if (pkg_set_backend(backend) == 0) {
        printf("Backend set to: %s\n", backend_name);

        // Save to database
        sqlite3 *db;
        if (pkg_db_init(&db) == 0) {
            char backend_str[16];
            snprintf(backend_str, sizeof(backend_str), "%d", backend);
            pkg_db_set_config(db, "default_backend", backend_str);
            sqlite3_close(db);
        }

        // Save to config file for persistence across runs
        if (pkg_save_backend_config(backend) == 0) {
            printf("Backend configuration saved for future runs\n");
        } else {
            printf("Warning: Could not save backend configuration to file\n");
        }
    } else {
        print_error("Failed to set backend");
        return -1;
    }

    return 0;
}

int builtin_pkg_system_search(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("pkg system-search: missing search query");
        return -1;
    }
    return pkg_system_search(cmd->arguments[2]);
}

int builtin_pkg_system_list(Command *cmd) {
    (void)cmd; // Unused parameter
    return pkg_system_list_installed();
}

int builtin_pkg_system_info(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("pkg system-info: missing package name");
        return -1;
    }
    return pkg_system_info(cmd->arguments[2]);
}

int builtin_pkg_system_install(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("pkg system-install: missing package name");
        return -1;
    }
    return pkg_system_install(cmd->arguments[2]);
}

int builtin_pkg_system_update(Command *cmd) {
    (void)cmd; // Unused parameter
    return pkg_system_update();
}

int builtin_pkg_info_system(Command *cmd) {
    (void)cmd; // Unused parameter

    char *dist_name = pkg_get_distribution_name();
    PackageManagerBackend current = pkg_get_current_backend();
    BackendInfo current_info;

    if (pkg_get_backend_info(current, &current_info) == 0) {
        printf("Distribution: %s\n", dist_name);
        printf("Package Manager: %s\n", current_info.name);
        printf("Backend Status: %s\n", current_info.available ? "available" : "unavailable");
        printf("Backend Type: %s\n",
               current == BACKEND_PACMAN ? "Arch Linux (pacman)" :
               current == BACKEND_APT ? "Debian/Ubuntu (apt)" :
               current == BACKEND_YUM ? "RHEL/CentOS (yum)" :
               current == BACKEND_DNF ? "Fedora (dnf)" :
               current == BACKEND_ZYPPER ? "SUSE (zypper)" :
               current == BACKEND_APK ? "Alpine (apk)" :
               "Custom (shell's own system)");
    } else {
        printf("Distribution: %s\n", dist_name);
        printf("Package Manager: unknown\n");
    }

    return 0;
}

int builtin_pkg_backend_save(Command *cmd) {
    (void)cmd; // Unused parameter

    PackageManagerBackend current = pkg_get_current_backend();

    if (pkg_save_backend_config(current) == 0) {
        BackendInfo current_info;
        if (pkg_get_backend_info(current, &current_info) == 0) {
            printf("Backend configuration saved: %s\n", current_info.name);
        } else {
            printf("Backend configuration saved\n");
        }
    } else {
        print_error("Failed to save backend configuration");
        return -1;
    }

    return 0;
}

// Note: execute_builtin is implemented in executor.c
