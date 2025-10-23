#ifndef MYSHELL_H
#define MYSHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <termios.h>
#include <signal.h>
#include <errno.h>
#include <ctype.h>
#include <pwd.h>
#include <glob.h>
#include <stdbool.h>
#include <limits.h>

// Constants
#define MAX_COMMAND_LENGTH 1024
#define MAX_ARGUMENTS 64
#define MAX_HISTORY_SIZE 1000
#define MAX_PATH_LENGTH 4096
#define PROMPT "$ "

// Data structures
typedef struct {
    char *command;
    char **arguments;
    int argument_count;
    char *input_file;
    char *output_file;
    int append_output;
    int background;
} Command;

typedef struct {
    char commands[MAX_HISTORY_SIZE][MAX_COMMAND_LENGTH];
    int count;
    int current_index;
} History;

// Function declarations

// main.c
void setup_signal_handlers(void);
void setup_terminal(void);
void restore_terminal(void);
void main_loop(void);
char* get_prompt(void);

// parser.c
Command* parse_command(char *input);
void free_command(Command *cmd);
char** tokenize(char *str, int *count);
int handle_redirection(char **tokens, int *count, Command *cmd);
int handle_pipes(char **tokens, int count, Command ***commands, int *num_commands);

// executor.c
int execute_command(Command *cmd);
int execute_builtin(Command *cmd);
int execute_external(Command *cmd);
int handle_redirection_internal(Command *cmd);
pid_t execute_in_background(Command *cmd);
void setup_pipes(int num_commands, Command **commands);

// builtins.c
int builtin_cd(Command *cmd);
int builtin_pwd(Command *cmd);
int builtin_exit(Command *cmd);
int builtin_history(Command *cmd);
int builtin_export(Command *cmd);
int builtin_echo(Command *cmd);

// Package manager builtins
int builtin_pkg_init(Command *cmd);
int builtin_pkg_install(Command *cmd);
int builtin_pkg_remove(Command *cmd);
int builtin_pkg_update(Command *cmd);
int builtin_pkg_search(Command *cmd);
int builtin_pkg_list(Command *cmd);
int builtin_pkg_info(Command *cmd);
int builtin_pkg_repo_add(Command *cmd);
int builtin_pkg_repo_list(Command *cmd);
int builtin_pkg_backend_list(Command *cmd);
int builtin_pkg_backend_set(Command *cmd);
int builtin_pkg_backend_save(Command *cmd);
int builtin_pkg_system_install(Command *cmd);
int builtin_pkg_system_search(Command *cmd);
int builtin_pkg_system_list(Command *cmd);
int builtin_pkg_system_info(Command *cmd);
int builtin_pkg_system_install(Command *cmd);
int builtin_pkg_system_update(Command *cmd);
int builtin_pkg_info_system(Command *cmd);

// fileops.c
int builtin_cat(Command *cmd);
int builtin_ls(Command *cmd);
int builtin_head(Command *cmd);
int builtin_tail(Command *cmd);
int builtin_grep(Command *cmd);
int builtin_find(Command *cmd);
int builtin_mkdir(Command *cmd);
int builtin_rm(Command *cmd);
int builtin_cp(Command *cmd);
int builtin_mv(Command *cmd);
int builtin_touch(Command *cmd);

// textproc.c
int builtin_sort(Command *cmd);
int builtin_wc(Command *cmd);
int builtin_uniq(Command *cmd);
int builtin_cut(Command *cmd);
int builtin_tr(Command *cmd);

// history.c
void init_history(void);
void add_to_history(const char *command);
void save_history(void);
void load_history(void);
char* get_history(int index);
void print_history(void);

// completion.c
void init_completion(void);
char** get_completions(const char *partial, int *count);
void free_completions(char **completions, int count);

// utils.c
void trim_whitespace(char *str);
int is_builtin(const char *command);
char* expand_path(const char *path);
char* expand_variables(const char *str);
void print_error(const char *message);
void* safe_malloc(size_t size);
char* safe_strdup(const char *str);

// Global variables
extern History command_history;
extern struct termios original_termios;
extern int shell_running;
extern char current_directory[MAX_PATH_LENGTH];

#endif // MYSHELL_H
