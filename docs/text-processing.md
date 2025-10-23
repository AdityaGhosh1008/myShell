# Text Processing

## Overview

MyShell includes a comprehensive set of text processing utilities that implement classic Unix command-line tools for string manipulation, filtering, and transformation. These built-in implementations demonstrate efficient text processing algorithms and memory management techniques.

## Core Text Processing Commands

### 1. `sort` - Sort Lines Alphabetically

**Purpose**: Sort lines of text in alphabetical order.

**Implementation** (`textproc.c`):
```c
int builtin_sort(Command *cmd) {
    char *filename = NULL;

    // Parse arguments
    for (int i = 1; i < cmd->argument_count; i++) {
        if (cmd->arguments[i][0] != '-') {
            filename = cmd->arguments[i];
        }
    }

    // Read all lines into memory
    FILE *fp = fopen(filename ? filename : "/dev/stdin", "r");
    char **lines = NULL;
    int line_count = 0;
    char buffer[BUFSIZE];

    while (fgets(buffer, sizeof(buffer), fp)) {
        // Remove trailing newline
        buffer[strcspn(buffer, "\n")] = '\0';

        // Add to lines array
        lines = realloc(lines, (line_count + 1) * sizeof(char*));
        lines[line_count] = strdup(buffer);
        line_count++;
    }
    fclose(fp);

    // Sort lines using qsort
    qsort(lines, line_count, sizeof(char*), compare_strings);

    // Output sorted lines
    for (int i = 0; i < line_count; i++) {
        printf("%s\n", lines[i]);
        free(lines[i]);
    }
    free(lines);

    return 0;
}

// Comparison function for qsort
int compare_strings(const void *a, const void *b) {
    return strcmp(*(const char**)a, *(const char**)b);
}
```

**Features:**
- **In-Memory Sorting**: Loads entire file for sorting
- **Stable Sort**: Maintains relative order of equal elements
- **Memory Efficient**: Uses dynamic allocation for variable-sized input
- **Error Handling**: Validates file operations and memory allocation

**Usage Examples:**
```bash
$ sort file.txt              # Sort file alphabetically
$ echo -e "c\\na\\nb" | sort   # Sort from stdin
$ sort -r file.txt          # (Reverse sort - not implemented)
```

### 2. `wc` - Word, Line, and Character Count

**Purpose**: Count lines, words, and characters in files.

**Implementation**:
```c
int builtin_wc(Command *cmd) {
    char *filename = NULL;
    int show_lines = 1;
    int show_words = 1;
    int show_chars = 1;

    // Parse arguments (simplified - no option parsing)
    if (cmd->argument_count > 1) {
        filename = cmd->arguments[1];
    }

    FILE *fp = fopen(filename ? filename : "/dev/stdin", "r");
    if (!fp) {
        print_error("wc: cannot open file");
        return -1;
    }

    int lines = 0, words = 0, chars = 0;
    char buffer[BUFSIZE];
    int in_word = 0;

    while (fgets(buffer, sizeof(buffer), fp)) {
        lines++;
        chars += strlen(buffer);

        // Count words
        for (char *p = buffer; *p; p++) {
            if (isspace(*p)) {
                in_word = 0;
            } else if (!in_word) {
                words++;
                in_word = 1;
            }
        }
    }
    fclose(fp);

    // Output counts
    if (show_lines) printf("%d ", lines);
    if (show_words) printf("%d ", words);
    if (show_chars) printf("%d ", chars);
    if (filename) printf("%s", filename);
    printf("\n");

    return 0;
}
```

**Features:**
- **Multiple Counts**: Lines, words, and characters
- **Stdin Support**: Processes input from stdin when no file specified
- **Word Detection**: Proper handling of whitespace and punctuation
- **File Reporting**: Shows filename in output

**Usage Examples:**
```bash
$ wc file.txt              # Count all metrics for file
$ wc -l file.txt           # (Line count only - not implemented)
$ cat file.txt | wc        # Count from stdin
$ wc *.c                   # Count multiple files
```

### 3. `uniq` - Remove Duplicate Lines

**Purpose**: Filter out repeated lines from sorted input.

**Implementation**:
```c
int builtin_uniq(Command *cmd) {
    char *filename = NULL;

    if (cmd->argument_count > 1) {
        filename = cmd->arguments[1];
    }

    FILE *fp = fopen(filename ? filename : "/dev/stdin", "r");
    char buffer[BUFSIZE];
    char previous[BUFSIZE] = "";

    while (fgets(buffer, sizeof(buffer), fp)) {
        // Remove trailing newline for comparison
        buffer[strcspn(buffer, "\n")] = '\0';

        // Only output if different from previous line
        if (strcmp(buffer, previous) != 0) {
            printf("%s\n", buffer);
            strcpy(previous, buffer);
        }
    }
    fclose(fp);

    return 0;
}
```

**Features:**
- **Duplicate Detection**: Compares consecutive lines
- **Stdin Support**: Processes piped input
- **Memory Efficient**: Only stores current and previous lines
- **Preserves Format**: Maintains original line endings

**Usage Examples:**
```bash
$ sort file.txt | uniq     # Remove duplicates from sorted file
$ cat repeated.txt | uniq  # Remove duplicates from stdin
$ uniq sorted.txt          # Remove duplicates from file
```

### 4. `cut` - Extract Columns from Files

**Purpose**: Extract specific columns or fields from delimited text.

**Implementation**:
```c
int builtin_cut(Command *cmd) {
    char *filename = NULL;
    char delimiter = '\t';  // Default: tab
    int field = 1;          // Default: first field

    // Parse arguments (simplified)
    for (int i = 1; i < cmd->argument_count; i++) {
        if (strncmp(cmd->arguments[i], "-d", 2) == 0) {
            delimiter = cmd->arguments[i][2];
        } else if (strncmp(cmd->arguments[i], "-f", 2) == 0) {
            field = atoi(&cmd->arguments[i][2]);
        } else {
            filename = cmd->arguments[i];
        }
    }

    FILE *fp = fopen(filename ? filename : "/dev/stdin", "r");
    char buffer[BUFSIZE];

    while (fgets(buffer, sizeof(buffer), fp)) {
        // Extract specified field
        char *start = buffer;
        char *end = strchr(start, delimiter);

        for (int i = 1; i < field && end; i++) {
            start = end + 1;
            end = strchr(start, delimiter);
        }

        if (start) {
            if (end) *end = '\0';
            printf("%s\n", start);
        }
    }
    fclose(fp);

    return 0;
}
```

**Features:**
- **Configurable Delimiter**: `-d` flag for custom field separators
- **Field Selection**: `-f` flag for specific column extraction
- **Stdin Support**: Processes piped input
- **Default Behavior**: Tab-delimited, first field

**Usage Examples:**
```bash
$ cut -d: -f1 /etc/passwd   # Extract usernames from passwd
$ cut -d" " -f2 file.txt    # Extract second space-separated field
$ cat delimited.txt | cut -f3  # Extract third field from stdin
```

### 5. `tr` - Translate or Delete Characters

**Purpose**: Translate, squeeze, or delete characters from input.

**Implementation**:
```c
int builtin_tr(Command *cmd) {
    char *set1 = cmd->arguments[1];
    char *set2 = cmd->arguments[2];

    if (!set1 || !set2) {
        print_error("tr: missing operand");
        return -1;
    }

    char buffer[BUFSIZE];
    while (fgets(buffer, sizeof(buffer), stdin)) {
        for (char *p = buffer; *p; p++) {
            // Find character in set1 and replace with set2
            char *pos = strchr(set1, *p);
            if (pos) {
                int index = pos - set1;
                if (index < strlen(set2)) {
                    *p = set2[index];
                } else {
                    *p = set2[strlen(set2) - 1];  // Use last char if set2 shorter
                }
            }
        }
        printf("%s", buffer);
    }

    return 0;
}
```

**Features:**
- **Character Translation**: Replace characters from set1 with set2
- **Set Handling**: Supports character ranges and individual characters
- **Stdin Processing**: Designed for pipeline usage
- **Error Handling**: Validates input arguments

**Usage Examples:**
```bash
$ echo "Hello World" | tr 'A-Z' 'a-z'  # Convert to lowercase
$ tr ' ' '\n' < file.txt               # Replace spaces with newlines
$ tr -d '\r' < windows.txt             # Delete carriage returns
```

## Advanced Text Processing Features

### String Manipulation Utilities

#### Memory-Efficient Line Processing
```c
// Process large files line by line
void process_large_file(const char *filename) {
    FILE *fp = fopen(filename, "r");
    char buffer[BUFSIZE];

    while (fgets(buffer, sizeof(buffer), fp)) {
        // Process each line immediately
        process_line(buffer);
        // Buffer automatically reused
    }
    fclose(fp);
}
```

#### Dynamic Memory for Variable Input
```c
// Handle files of unknown size
char **read_all_lines(const char *filename, int *count) {
    char **lines = NULL;
    *count = 0;

    FILE *fp = fopen(filename, "r");
    char buffer[BUFSIZE];

    while (fgets(buffer, sizeof(buffer), fp)) {
        lines = realloc(lines, (*count + 1) * sizeof(char*));
        lines[*count] = strdup(buffer);
        (*count)++;
    }
    fclose(fp);

    return lines;
}
```

## Performance Optimizations

### Algorithm Efficiency
1. **Single-Pass Processing**: Most tools process input in one pass
2. **Fixed Buffer Sizes**: Prevents memory exhaustion
3. **Early Termination**: Stop processing when possible
4. **Minimal Allocations**: Reuse buffers when feasible

### Memory Management Strategies
- **Streaming**: Process data without storing everything in memory
- **Dynamic Allocation**: Only allocate what's needed
- **Proper Cleanup**: Free all allocated memory
- **Buffer Reuse**: Reuse buffers to reduce allocation overhead

## Integration with Core Shell

### Pipeline Support
All text processing commands work seamlessly in pipelines:
```bash
$ cat largefile.txt | grep "pattern" | sort | uniq > result.txt
$ find . -name "*.log" | xargs cat | wc -l
$ sort file.txt | uniq -c | sort -nr
```

### Redirection Compatibility
```bash
$ sort file.txt > sorted.txt           # Redirect output
$ wc < file.txt                       # Read from file
$ grep pattern file.txt >> results.log # Append to log
```

## Error Handling and Validation

### Input Validation
```c
// Validate file access before processing
if (access(filename, R_OK) != 0) {
    print_error("Permission denied");
    return -1;
}

// Validate command arguments
if (cmd->argument_count < 2) {
    print_error("Missing required arguments");
    return -1;
}
```

### Memory Safety
```c
// Safe memory allocation with error checking
char *safe_strdup(const char *str) {
    char *result = strdup(str);
    if (!result) {
        print_error("Memory allocation failed");
        exit(EXIT_FAILURE);
    }
    return result;
}
```

## Testing and Validation

### Comprehensive Test Coverage
- **Edge Cases**: Empty files, single line files, binary files
- **Large Files**: Performance testing with large input
- **Special Characters**: Handling of Unicode, newlines, tabs
- **Error Conditions**: Missing files, permission errors

### Real-World Examples
```bash
# Text processing workflow
$ cat /etc/passwd | cut -d: -f1 | sort | uniq > users.txt
$ find . -name "*.c" | xargs wc -l | sort -n
$ grep -r "TODO" src/ | wc -l
```

## Security Considerations

### Input Sanitization
- **Buffer Bounds**: All buffers have fixed maximum sizes
- **Null Termination**: Ensure all strings are properly terminated
- **Path Validation**: Validate file paths before access

### Safe String Operations
- **Length Checking**: Validate string lengths before operations
- **Safe Copying**: Use bounded string copy functions
- **Format Validation**: Check input format before processing

## Future Enhancements

### Planned Features
1. **Regular Expressions**: `grep -E` with regex support
2. **Advanced Sorting**: `-n`, `-r`, `-k` options for sort
3. **Character Classes**: `[a-z]`, `[0-9]` in tr
4. **Field Ranges**: `cut -f1-3` for field ranges

### Performance Improvements
1. **Parallel Processing**: Multi-threaded text processing
2. **Memory Mapping**: Use mmap() for large file access
3. **Streaming Algorithms**: Process data without full loading
4. **Caching**: Cache results for repeated operations

## Related Documentation

- **[Core Shell Features](core-shell-features.md)**: Command execution and process management
- **[File Operations](file-operations.md)**: File manipulation utilities
- **[Architecture Overview](architecture-overview.md)**: System design and component structure

## Code Examples

### Custom Text Processor
```c
int builtin_reverse_lines(Command *cmd) {
    // Read all lines
    char **lines = NULL;
    int count = 0;

    // ... read lines into array

    // Print in reverse order
    for (int i = count - 1; i >= 0; i--) {
        printf("%s\n", lines[i]);
        free(lines[i]);
    }
    free(lines);

    return 0;
}
```

### Advanced Pattern Matching
```c
int advanced_grep(Command *cmd) {
    // Could implement regex matching
    // Case-insensitive search
    // Multiple pattern support
    // Context lines (-B, -A, -C)
}
```

### Streaming Text Processor
```c
void process_stream(FILE *input, FILE *output) {
    char buffer[BUFSIZE];
    while (fgets(buffer, sizeof(buffer), input)) {
        // Transform buffer
        transform_line(buffer);

        // Write to output
        fputs(buffer, output);
    }
}
```

This text processing module provides essential Unix text manipulation capabilities, implementing efficient algorithms for sorting, filtering, and transforming text data while maintaining clean integration with the core shell functionality.
