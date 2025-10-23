#include "../../include/myshell.h"
#include <dirent.h>

// Built-in: sort - sort lines in files
int builtin_sort(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("sort: missing file arguments");
        return -1;
    }

    // For simplicity, read all lines and sort them
    char **lines = NULL;
    int line_count = 0;
    int max_lines = 1000;

    lines = safe_malloc(max_lines * sizeof(char*));

    // Read from file or stdin
    FILE *input = stdin;
    if (cmd->argument_count > 2) {
        const char *filename = cmd->arguments[cmd->argument_count - 1];
        input = fopen(filename, "r");
        if (input == NULL) {
            print_error("sort: cannot open file");
            free(lines);
            return -1;
        }
    }

    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), input) && line_count < max_lines) {
        // Remove newline
        buffer[strcspn(buffer, "\n")] = '\0';

        lines[line_count] = safe_strdup(buffer);
        line_count++;
    }

    if (input != stdin) {
        fclose(input);
    }

    // Simple bubble sort (for small files)
    for (int i = 0; i < line_count - 1; i++) {
        for (int j = 0; j < line_count - i - 1; j++) {
            if (strcmp(lines[j], lines[j + 1]) > 0) {
                char *temp = lines[j];
                lines[j] = lines[j + 1];
                lines[j + 1] = temp;
            }
        }
    }

    // Output sorted lines
    for (int i = 0; i < line_count; i++) {
        printf("%s\n", lines[i]);
        free(lines[i]);
    }

    free(lines);
    return 0;
}

// Built-in: wc - count lines, words, characters
int builtin_wc(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("wc: missing file arguments");
        return -1;
    }

    int show_lines = 1;
    int show_words = 1;
    int show_chars = 1;
    int show_bytes = 0;

    // Parse options (simple implementation)
    int start_arg = 1;
    if (cmd->arguments[1] && cmd->arguments[1][0] == '-') {
        // For now, skip options parsing
        start_arg = 2;
    }

    int total_lines = 0;
    int total_words = 0;
    int total_chars = 0;

    // Process each file
    for (int i = start_arg; i < cmd->argument_count; i++) {
        const char *filename = cmd->arguments[i];

        FILE *fp = fopen(filename, "r");
        if (fp == NULL) {
            print_error("wc: cannot open file");
            continue;
        }

        int lines = 0;
        int words = 0;
        int chars = 0;
        int in_word = 0;

        int c;
        while ((c = fgetc(fp)) != EOF) {
            chars++;

            if (c == '\n') {
                lines++;
            }

            if (isspace(c)) {
                in_word = 0;
            } else if (!in_word) {
                words++;
                in_word = 1;
            }
        }

        fclose(fp);

        // Display results
        if (show_lines) printf("%d ", lines);
        if (show_words) printf("%d ", words);
        if (show_chars) printf("%d ", chars);

        if (cmd->argument_count > 2) {
            printf("%s", filename);
        }

        printf("\n");

        total_lines += lines;
        total_words += words;
        total_chars += chars;
    }

    // Show totals if multiple files
    if (cmd->argument_count > 2) {
        if (show_lines) printf("%d ", total_lines);
        if (show_words) printf("%d ", total_words);
        if (show_chars) printf("%d ", total_chars);
        printf("total\n");
    }

    return 0;
}

// Built-in: uniq - remove duplicate lines
int builtin_uniq(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 2) {
        print_error("uniq: missing file arguments");
        return -1;
    }

    FILE *input = stdin;
    if (cmd->argument_count > 2) {
        const char *filename = cmd->arguments[cmd->argument_count - 1];
        input = fopen(filename, "r");
        if (input == NULL) {
            print_error("uniq: cannot open file");
            return -1;
        }
    }

    char previous[1024] = {0};
    char current[1024];

    while (fgets(current, sizeof(current), input)) {
        // Remove newline for comparison
        current[strcspn(current, "\n")] = '\0';

        // Skip if same as previous line
        if (strcmp(previous, current) != 0) {
            printf("%s\n", current);
            strcpy(previous, current);
        }
    }

    if (input != stdin) {
        fclose(input);
    }

    return 0;
}

// Built-in: cut - extract columns from files
int builtin_cut(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("cut: missing arguments");
        return -1;
    }

    // Simple implementation: assume format like "cut -d: -f1,3"
    char delimiter = '\t'; // Default delimiter
    char *fields = NULL;

    // Parse options (very basic implementation)
    if (cmd->arguments[1] && strcmp(cmd->arguments[1], "-d") == 0 && cmd->argument_count > 3) {
        if (strlen(cmd->arguments[2]) == 1) {
            delimiter = cmd->arguments[2][0];
        }
    }

    if (cmd->arguments[cmd->argument_count - 2] && strcmp(cmd->arguments[cmd->argument_count - 2], "-f") == 0) {
        fields = cmd->arguments[cmd->argument_count - 1];
    }

    const char *filename = cmd->arguments[cmd->argument_count - 1];

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        print_error("cut: cannot open file");
        return -1;
    }

    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), fp)) {
        // Remove newline
        buffer[strcspn(buffer, "\n")] = '\0';

        // Simple implementation: split by delimiter and show field 1
        char *token = strtok(buffer, &delimiter);
        if (token) {
            printf("%s\n", token);
        }
    }

    fclose(fp);
    return 0;
}

// Built-in: tr - translate or delete characters
int builtin_tr(Command *cmd) {
    if (cmd == NULL || cmd->argument_count < 3) {
        print_error("tr: missing arguments");
        return -1;
    }

    const char *set1 = cmd->arguments[1];
    const char *set2 = cmd->arguments[2];

    // Read from stdin and translate
    int c;
    while ((c = fgetc(stdin)) != EOF) {
        // Simple character translation
        char *pos = strchr(set1, c);
        if (pos != NULL) {
            int index = pos - set1;
            if (index < strlen(set2)) {
                c = set2[index];
            }
        }
        fputc(c, stdout);
    }

    return 0;
}
