#include "../include/myshell.h"

// Execute a command (determine if builtin or external)
int execute_command(Command *cmd) {
    if (cmd == NULL || cmd->command == NULL) {
        return 0;
    }

    // Check if it's a built-in command
    if (is_builtin(cmd->command)) {
        return execute_builtin(cmd);
    } else {
        return execute_external(cmd);
    }
}

// Execute built-in commands
int execute_builtin(Command *cmd) {
    if (cmd == NULL || cmd->command == NULL) {
        return 0;
    }

    // Core shell commands
    if (strcmp(cmd->command, "cd") == 0) {
        return builtin_cd(cmd);
    } else if (strcmp(cmd->command, "pwd") == 0) {
        return builtin_pwd(cmd);
    } else if (strcmp(cmd->command, "exit") == 0) {
        return builtin_exit(cmd);
    } else if (strcmp(cmd->command, "history") == 0) {
        return builtin_history(cmd);
    } else if (strcmp(cmd->command, "export") == 0) {
        return builtin_export(cmd);
    } else if (strcmp(cmd->command, "echo") == 0) {
        return builtin_echo(cmd);
    }

    // File operation commands
    else if (strcmp(cmd->command, "cat") == 0) {
        return builtin_cat(cmd);
    } else if (strcmp(cmd->command, "ls") == 0) {
        return builtin_ls(cmd);
    } else if (strcmp(cmd->command, "head") == 0) {
        return builtin_head(cmd);
    } else if (strcmp(cmd->command, "tail") == 0) {
        return builtin_tail(cmd);
    } else if (strcmp(cmd->command, "grep") == 0) {
        return builtin_grep(cmd);
    } else if (strcmp(cmd->command, "find") == 0) {
        return builtin_find(cmd);
    } else if (strcmp(cmd->command, "mkdir") == 0) {
        return builtin_mkdir(cmd);
    } else if (strcmp(cmd->command, "rm") == 0) {
        return builtin_rm(cmd);
    } else if (strcmp(cmd->command, "cp") == 0) {
        return builtin_cp(cmd);
    } else if (strcmp(cmd->command, "mv") == 0) {
        return builtin_mv(cmd);
    } else if (strcmp(cmd->command, "touch") == 0) {
        return builtin_touch(cmd);
    }

    // Text processing commands
    else if (strcmp(cmd->command, "sort") == 0) {
        return builtin_sort(cmd);
    } else if (strcmp(cmd->command, "wc") == 0) {
        return builtin_wc(cmd);
    } else if (strcmp(cmd->command, "uniq") == 0) {
        return builtin_uniq(cmd);
    } else if (strcmp(cmd->command, "cut") == 0) {
        return builtin_cut(cmd);
    } else if (strcmp(cmd->command, "tr") == 0) {
        return builtin_tr(cmd);
    }

    // Package manager commands
    else if (strcmp(cmd->command, "pkg") == 0) {
        if (cmd->argument_count > 1) {
            char *subcommand = cmd->arguments[1];
            if (strcmp(subcommand, "init") == 0) {
                return builtin_pkg_init(cmd);
            } else if (strcmp(subcommand, "install") == 0) {
                return builtin_pkg_install(cmd);
            } else if (strcmp(subcommand, "remove") == 0) {
                return builtin_pkg_remove(cmd);
            } else if (strcmp(subcommand, "update") == 0) {
                return builtin_pkg_update(cmd);
            } else if (strcmp(subcommand, "search") == 0) {
                return builtin_pkg_search(cmd);
            } else if (strcmp(subcommand, "list") == 0) {
                return builtin_pkg_list(cmd);
            } else if (strcmp(subcommand, "info") == 0) {
                return builtin_pkg_info(cmd);
            } else if (strcmp(subcommand, "repo-add") == 0) {
                return builtin_pkg_repo_add(cmd);
            } else if (strcmp(subcommand, "repo-list") == 0) {
                return builtin_pkg_repo_list(cmd);
            } else if (strcmp(subcommand, "backend-list") == 0) {
                return builtin_pkg_backend_list(cmd);
            } else if (strcmp(subcommand, "backend-set") == 0) {
                return builtin_pkg_backend_set(cmd);
            } else if (strcmp(subcommand, "backend-save") == 0) {
                return builtin_pkg_backend_save(cmd);
            } else if (strcmp(subcommand, "system-install") == 0) {
                return builtin_pkg_system_install(cmd);
            } else if (strcmp(subcommand, "system-search") == 0) {
                return builtin_pkg_system_search(cmd);
            } else if (strcmp(subcommand, "system-list") == 0) {
                return builtin_pkg_system_list(cmd);
            } else if (strcmp(subcommand, "system-info") == 0) {
                return builtin_pkg_system_info(cmd);
            } else if (strcmp(subcommand, "system-update") == 0) {
                return builtin_pkg_system_update(cmd);
            }
        }
        printf("Usage: pkg <command> [arguments]\n");
        printf("Commands:\n");
        printf("  init                    Initialize package manager\n");
        printf("  install <package>       Install a package\n");
        printf("  remove <package>        Remove a package\n");
        printf("  update                  Update repositories\n");
        printf("  search <query>          Search for packages\n");
        printf("  list                    List installed packages\n");
        printf("  info <package>          Show package information\n");
        printf("  repo-add <name> <url>   Add a repository\n");
        printf("  repo-list               List repositories\n");
        printf("  backend-list            List available backends\n");
        printf("  backend-set <backend>   Set package manager backend\n");
        printf("  backend-save            Save current backend configuration\n");
        printf("  system-install <pkg>    Install using system package manager\n");
        printf("  system-search <query>   Search system packages\n");
        printf("  system-list             List system installed packages\n");
        printf("  system-info <package>   Show system package info\n");
        printf("  system-update           Update system packages\n");
        return 0;
    }

    return 0;
}

// Execute external commands
int execute_external(Command *cmd) {
    if (cmd == NULL || cmd->command == NULL) {
        return 0;
    }

    pid_t pid = fork();

    if (pid < 0) {
        print_error("fork failed");
        return -1;
    } else if (pid == 0) {
        // Child process

        // Handle redirection
        if (handle_redirection_internal(cmd) != 0) {
            exit(EXIT_FAILURE);
        }

        // Execute command
        if (cmd->arguments && cmd->arguments[0]) {
            execvp(cmd->command, cmd->arguments);
        } else {
            execlp(cmd->command, cmd->command, (char *)NULL);
        }

        // If we reach here, exec failed
        print_error("command execution failed");
        exit(EXIT_FAILURE);
    } else {
        // Parent process
        if (cmd->background) {
            // Don't wait for background processes
            return 0;
        } else {
            int status;
            waitpid(pid, &status, 0);

            if (WIFEXITED(status)) {
                return WEXITSTATUS(status);
            } else {
                return -1;
            }
        }
    }
}

// Handle input/output redirection for child process
int handle_redirection_internal(Command *cmd) {
    if (cmd == NULL) return 0;

    // Handle input redirection
    if (cmd->input_file) {
        int fd = open(cmd->input_file, O_RDONLY);
        if (fd < 0) {
            print_error("cannot open input file");
            return -1;
        }
        if (dup2(fd, STDIN_FILENO) < 0) {
            print_error("dup2 failed for input");
            close(fd);
            return -1;
        }
        close(fd);
    }

    // Handle output redirection
    if (cmd->output_file) {
        int flags = O_WRONLY | O_CREAT;
        if (cmd->append_output) {
            flags |= O_APPEND;
        } else {
            flags |= O_TRUNC;
        }

        int fd = open(cmd->output_file, flags, 0644);
        if (fd < 0) {
            print_error("cannot open output file");
            return -1;
        }
        if (dup2(fd, STDOUT_FILENO) < 0) {
            print_error("dup2 failed for output");
            close(fd);
            return -1;
        }
        close(fd);
    }

    return 0;
}

// Execute command in background
pid_t execute_in_background(Command *cmd) {
    if (cmd == NULL) return -1;

    pid_t pid = fork();

    if (pid < 0) {
        print_error("fork failed");
        return -1;
    } else if (pid == 0) {
        // Child process
        if (handle_redirection_internal(cmd) != 0) {
            exit(EXIT_FAILURE);
        }

        if (cmd->arguments && cmd->arguments[0]) {
            execvp(cmd->command, cmd->arguments);
        } else {
            execlp(cmd->command, cmd->command, (char *)NULL);
        }

        print_error("command execution failed");
        exit(EXIT_FAILURE);
    }

    // Parent returns immediately for background processes
    return pid;
}

// Setup pipes between commands (placeholder for future implementation)
void setup_pipes(int num_commands, Command **commands) {
    // TODO: Implement pipe functionality
    // This would create pipes and connect stdout of one command
    // to stdin of the next command
}
