#include "../../include/myshell.h"
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <fnmatch.h>

// Forward declarations
void find_recursive(const char *path, const char *pattern);

// Built-in: cat - concatenate and display files
int builtin_cat(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("cat: missing file arguments");
        return -1;
    }

    int show_line_numbers = 0;
    int show_ends = 0;
    int show_tabs = 0;
    int squeeze_blank = 0;

    // Parse options (simple implementation)
    int start_arg = 1;
    if (cmd->arguments[1] && cmd->arguments[1][0] == '-') {
        // For now, skip options parsing
        start_arg = 2;
    }

    // Process each file argument
    for (int i = start_arg; i < cmd->argument_count; i++) {
        const char *filename = cmd->arguments[i];

        // Handle "-" as stdin
        if (strcmp(filename, "-") == 0) {
            char buffer[1024];
            while (fgets(buffer, sizeof(buffer), stdin)) {
                printf("%s", buffer);
            }
            continue;
        }

        FILE *fp = fopen(filename, "r");
        if (fp == NULL) {
            print_error("cat: cannot open file");
            continue;
        }

        char buffer[1024];
        size_t bytes;
        while ((bytes = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
            fwrite(buffer, 1, bytes, stdout);
        }

        fclose(fp);
    }

    return 0;
}

// Built-in: ls - list directory contents
int builtin_ls(Command *cmd) {
    (void)cmd; // For now, ignore command arguments

    DIR *dir;
    struct dirent *ent;
    char cwd[MAX_PATH_LENGTH];

    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        print_error("ls: cannot get current directory");
        return -1;
    }

    dir = opendir(cwd);
    if (dir == NULL) {
        print_error("ls: cannot open directory");
        return -1;
    }

    // Read and display directory entries
    int count = 0;
    char entries[256][256]; // Store entries for sorting

    while ((ent = readdir(dir)) != NULL) {
        // Skip hidden files for cleaner output
        if (ent->d_name[0] == '.') {
            continue;
        }

        strcpy(entries[count], ent->d_name);
        count++;
    }

    closedir(dir);

    // Sort entries alphabetically (simple bubble sort)
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (strcmp(entries[j], entries[j + 1]) > 0) {
                char temp[256];
                strcpy(temp, entries[j]);
                strcpy(entries[j], entries[j + 1]);
                strcpy(entries[j + 1], temp);
            }
        }
    }

    // Display sorted entries
    for (int i = 0; i < count; i++) {
        printf("%s  ", entries[i]);
    }

    if (count > 0) {
        printf("\n");
    }

    return 0;
}

// Built-in: head - show first lines of files
int builtin_head(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("head: missing file arguments");
        return -1;
    }

    int num_lines = 10; // Default number of lines

    // Parse options (simple implementation)
    if (cmd->arguments[1] && cmd->arguments[1][0] == '-') {
        // For now, skip options parsing
    }

    const char *filename = cmd->arguments[cmd->argument_count - 1];

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        print_error("head: cannot open file");
        return -1;
    }

    char buffer[1024];
    int line_count = 0;

    while (line_count < num_lines && fgets(buffer, sizeof(buffer), fp)) {
        printf("%s", buffer);
        line_count++;
    }

    fclose(fp);
    return 0;
}

// Built-in: tail - show last lines of files
int builtin_tail(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("tail: missing file arguments");
        return -1;
    }

    int num_lines = 10; // Default number of lines

    // Parse options (simple implementation)
    if (cmd->arguments[1] && cmd->arguments[1][0] == '-') {
        // For now, skip options parsing
    }

    const char *filename = cmd->arguments[cmd->argument_count - 1];

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        print_error("tail: cannot open file");
        return -1;
    }

    // For simplicity, just show last few lines by reading all and counting
    // In a full implementation, we'd use a circular buffer
    char **lines = safe_malloc(num_lines * sizeof(char*));
    for (int i = 0; i < num_lines; i++) {
        lines[i] = safe_malloc(1024 * sizeof(char));
    }

    char buffer[1024];
    int current_line = 0;
    int total_lines = 0;

    while (fgets(buffer, sizeof(buffer), fp)) {
        strcpy(lines[current_line], buffer);
        current_line = (current_line + 1) % num_lines;
        total_lines++;
    }

    fclose(fp);

    // Display the last num_lines lines
    int start_line = (total_lines >= num_lines) ? current_line : 0;
    for (int i = 0; i < num_lines && i < total_lines; i++) {
        printf("%s", lines[(start_line + i) % num_lines]);
    }

    // Free memory
    for (int i = 0; i < num_lines; i++) {
        free(lines[i]);
    }
    free(lines);

    return 0;
}

// Built-in: grep - search for patterns in files
int builtin_grep(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("grep: missing pattern or file arguments");
        return -1;
    }

    const char *pattern = cmd->arguments[1];

    // Process each file argument
    for (int i = 2; i < cmd->argument_count; i++) {
        const char *filename = cmd->arguments[i];

        FILE *fp = fopen(filename, "r");
        if (fp == NULL) {
            print_error("grep: cannot open file");
            continue;
        }

        char buffer[1024];
        int line_number = 1;
        int match_found = 0;

        while (fgets(buffer, sizeof(buffer), fp)) {
            // Remove newline for comparison
            buffer[strcspn(buffer, "\n")] = '\0';

            if (strstr(buffer, pattern) != NULL) {
                if (cmd->argument_count > 3) {
                    printf("%s:", filename);
                }
                printf("%d:%s\n", line_number, buffer);
                match_found = 1;
            }

            line_number++;
        }

        fclose(fp);

        if (!match_found) {
            // For now, don't show "no matches" message
        }
    }

    return 0;
}

// Built-in: find - search for files by name
int builtin_find(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("find: missing path or name arguments");
        return -1;
    }

    const char *search_path = cmd->arguments[1];
    const char *pattern = cmd->arguments[2];

    // Simple recursive search (basic implementation)
    find_recursive(search_path, pattern);

    return 0;
}

// Helper function for recursive file search
void find_recursive(const char *path, const char *pattern) {
    DIR *dir;
    struct dirent *ent;

    dir = opendir(path);
    if (dir == NULL) {
        return;
    }

    while ((ent = readdir(dir)) != NULL) {
        // Skip . and ..
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }

        char full_path[MAX_PATH_LENGTH];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, ent->d_name);

        // Check if filename matches pattern
        if (fnmatch(pattern, ent->d_name, 0) == 0) {
            printf("%s\n", full_path);
        }

        // If it's a directory, search recursively
        struct stat st;
        if (stat(full_path, &st) == 0 && S_ISDIR(st.st_mode)) {
            find_recursive(full_path, pattern);
        }
    }

    closedir(dir);
}

// Built-in: mkdir - create directories
int builtin_mkdir(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("mkdir: missing directory arguments");
        return -1;
    }

    int parents = 0;

    // Parse options (simple implementation)
    int start_arg = 1;
    if (cmd->arguments[1] && strcmp(cmd->arguments[1], "-p") == 0) {
        parents = 1;
        start_arg = 2;
    }

    // Create each directory
    for (int i = start_arg; i < cmd->argument_count; i++) {
        const char *dirname = cmd->arguments[i];

        if (mkdir(dirname, 0755) != 0) {
            if (errno == EEXIST && parents) {
                // Directory already exists and -p is used, ignore error
                continue;
            }
            print_error("mkdir: cannot create directory");
            return -1;
        }
    }

    return 0;
}

// Built-in: rm - remove files and directories
int builtin_rm(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("rm: missing file arguments");
        return -1;
    }

    int recursive = 0;
    int force = 0;

    // Parse options (simple implementation)
    int start_arg = 1;
    if (cmd->arguments[1] && cmd->arguments[1][0] == '-') {
        if (strstr(cmd->arguments[1], "r")) recursive = 1;
        if (strstr(cmd->arguments[1], "f")) force = 1;
        start_arg = 2;
    }

    // Remove each file/directory
    for (int i = start_arg; i < cmd->argument_count; i++) {
        const char *filename = cmd->arguments[i];

        if (recursive) {
            // For recursive removal, we'd need a proper implementation
            // For now, just try regular remove
            if (remove(filename) != 0 && !force) {
                print_error("rm: cannot remove file");
                return -1;
            }
        } else {
            if (remove(filename) != 0 && !force) {
                print_error("rm: cannot remove file");
                return -1;
            }
        }
    }

    return 0;
}

// Built-in: cp - copy files
int builtin_cp(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("cp: missing source or destination arguments");
        return -1;
    }

    const char *source = cmd->arguments[cmd->argument_count - 2];
    const char *destination = cmd->arguments[cmd->argument_count - 1];

    FILE *src_fp = fopen(source, "rb");
    if (src_fp == NULL) {
        print_error("cp: cannot open source file");
        return -1;
    }

    FILE *dst_fp = fopen(destination, "wb");
    if (dst_fp == NULL) {
        print_error("cp: cannot open destination file");
        fclose(src_fp);
        return -1;
    }

    char buffer[8192];
    size_t bytes;

    while ((bytes = fread(buffer, 1, sizeof(buffer), src_fp)) > 0) {
        if (fwrite(buffer, 1, bytes, dst_fp) != bytes) {
            print_error("cp: write error");
            fclose(src_fp);
            fclose(dst_fp);
            return -1;
        }
    }

    fclose(src_fp);
    fclose(dst_fp);
    return 0;
}

// Built-in: mv - move/rename files
int builtin_mv(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("mv: missing source or destination arguments");
        return -1;
    }

    const char *source = cmd->arguments[cmd->argument_count - 2];
    const char *destination = cmd->arguments[cmd->argument_count - 1];

    if (rename(source, destination) != 0) {
        print_error("mv: cannot move file");
        return -1;
    }

    return 0;
}

// Built-in: touch - create empty files or update timestamps
int builtin_touch(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("touch: missing file arguments");
        return -1;
    }

    // Create or update each file
    for (int i = 1; i < cmd->argument_count; i++) {
        const char *filename = cmd->arguments[i];

        FILE *fp = fopen(filename, "a");
        if (fp == NULL) {
            print_error("touch: cannot create file");
            return -1;
        }
        fclose(fp);
    }

    return 0;
}
