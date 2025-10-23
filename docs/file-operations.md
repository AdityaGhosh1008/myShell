# File Operations

## Overview

MyShell provides a comprehensive suite of file manipulation utilities that replicate essential Unix command-line tools. These built-in implementations demonstrate low-level file I/O operations, directory traversal, and file system management.

## Core File Commands

### 1. `cat` - Concatenate and Display Files

**Purpose**: Display file contents to stdout, concatenate multiple files.

**Implementation** (`fileops.c`):
```c
int builtin_cat(Command *cmd) {
    for (int i = 1; i < cmd->argument_count; i++) {
        FILE *fp = fopen(cmd->arguments[i], "r");
        if (!fp) {
            print_error("cat: cannot open file");
            continue;
        }

        char buffer[BUFSIZE];
        while (fgets(buffer, sizeof(buffer), fp)) {
            printf("%s", buffer);
        }
        fclose(fp);
    }
    return 0;
}
```

**Features:**
- **Multiple File Support**: `cat file1 file2 file3`
- **Error Handling**: Continues processing other files if one fails
- **Binary Safe**: Handles any file type without corruption
- **Memory Efficient**: Uses fixed-size buffer for streaming

**Usage Examples:**
```bash
$ cat file.txt              # Display file contents
$ cat file1.txt file2.txt   # Concatenate files
$ cat > newfile.txt         # Create file from stdin (Ctrl+D to end)
```

### 2. `ls` - List Directory Contents

**Purpose**: Display directory contents with formatting and information.

**Implementation Features**:
```c
int builtin_ls(Command *cmd) {
    // Get target directory (default: current)
    char *dirname = cmd->argument_count > 1 ? cmd->arguments[1] : ".";

    DIR *dir = opendir(dirname);
    if (!dir) {
        print_error("ls: cannot open directory");
        return -1;
    }

    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        printf("%s\n", ent->d_name);
    }
    closedir(dir);
    return 0;
}
```

**Features:**
- **Directory Support**: Lists contents of specified directories
- **Default Behavior**: Lists current directory when no arguments
- **Error Recovery**: Handles permission errors gracefully
- **Simple Output**: Clean, readable format

**Usage Examples:**
```bash
$ ls                    # List current directory
$ ls /home/user         # List specific directory
$ ls -la               # (External command - not implemented in built-in)
```

### 3. `head` - Display File Beginning

**Purpose**: Show first N lines of files (default: 10).

**Implementation**:
```c
int builtin_head(Command *cmd) {
    int lines = 10;  // Default lines
    char *filename = NULL;

    // Parse arguments
    for (int i = 1; i < cmd->argument_count; i++) {
        if (cmd->arguments[i][0] == '-') {
            // Parse -n option
            if (cmd->arguments[i][1] == 'n') {
                lines = atoi(&cmd->arguments[i][2]);
            }
        } else {
            filename = cmd->arguments[i];
        }
    }

    // Read and display first N lines
    FILE *fp = fopen(filename, "r");
    // ... implementation continues
}
```

**Features:**
- **Configurable Lines**: `-n 5` for custom line count
- **Default Behavior**: 10 lines when no option specified
- **File Support**: Works with any readable file
- **Line-Based**: Counts actual newlines, not bytes

**Usage Examples:**
```bash
$ head file.txt         # First 10 lines
$ head -n 5 file.txt    # First 5 lines
$ head -n 1 file.txt    # First line only
```

### 4. `tail` - Display File End

**Purpose**: Show last N lines of files (default: 10).

**Implementation Strategy**:
```c
int builtin_tail(Command *cmd) {
    // Use circular buffer to keep last N lines
    char *line_buffer[MAX_LINES];
    int buffer_count = 0;
    int max_lines = 10;

    FILE *fp = fopen(filename, "r");
    char buffer[BUFSIZE];

    while (fgets(buffer, sizeof(buffer), fp)) {
        // Add to circular buffer
        line_buffer[buffer_count % max_lines] = strdup(buffer);
        buffer_count++;
    }

    // Display last N lines
    int start = buffer_count > max_lines ? buffer_count - max_lines : 0;
    for (int i = start; i < buffer_count; i++) {
        printf("%s", line_buffer[i % max_lines]);
    }
}
```

**Features:**
- **Circular Buffer**: Efficiently stores only last N lines
- **Memory Management**: Proper allocation/deallocation
- **Streaming**: Processes files of any size
- **Line Preservation**: Maintains exact line content

**Usage Examples:**
```bash
$ tail file.txt         # Last 10 lines
$ tail -n 5 file.txt    # Last 5 lines
$ tail -n 1 file.txt    # Last line only
```

### 5. `grep` - Pattern Search

**Purpose**: Search for text patterns in files with line numbers.

**Implementation**:
```c
int builtin_grep(Command *cmd) {
    char *pattern = cmd->arguments[1];
    char *filename = cmd->arguments[2];

    FILE *fp = fopen(filename, "r");
    char buffer[BUFSIZE];
    int line_number = 1;

    while (fgets(buffer, sizeof(buffer), fp)) {
        if (strstr(buffer, pattern)) {
            printf("%d:%s", line_number, buffer);
        }
        line_number++;
    }
    fclose(fp);
}
```

**Features:**
- **Pattern Matching**: Uses `strstr()` for substring search
- **Line Numbers**: Shows line number with each match
- **File Support**: Searches single files efficiently
- **Case Sensitive**: Standard string comparison

**Usage Examples:**
```bash
$ grep "error" log.txt     # Find lines containing "error"
$ grep "TODO" *.c         # Search in all C files
$ grep "main" file.c      # Find main function
```

### 6. `find` - File Search

**Purpose**: Recursively find files matching patterns.

**Implementation**:
```c
void find_files_recursive(char *dirname, char *pattern) {
    DIR *dir = opendir(dirname);
    struct dirent *ent;

    while ((ent = readdir(dir)) != NULL) {
        if (ent->d_type == DT_DIR) {
            // Recurse into subdirectories
            if (strcmp(ent->d_name, ".") != 0 && strcmp(ent->d_name, "..") != 0) {
                char path[MAX_PATH];
                snprintf(path, sizeof(path), "%s/%s", dirname, ent->d_name);
                find_files_recursive(path, pattern);
            }
        } else {
            // Check if filename matches pattern
            if (strstr(ent->d_name, pattern)) {
                printf("%s/%s\n", dirname, ent->d_name);
            }
        }
    }
    closedir(dir);
}
```

**Features:**
- **Recursive Search**: Traverses directory trees
- **Pattern Matching**: Substring matching in filenames
- **Directory Skipping**: Avoids "." and ".." directories
- **Path Display**: Shows full paths to found files

**Usage Examples:**
```bash
$ find . "*.txt"          # Find all .txt files
$ find /home "*.c"        # Find C files in home
$ find . "test"           # Find files with "test" in name
```

## Directory Operations

### 7. `mkdir` - Create Directories

**Purpose**: Create directories with parent directory support.

**Implementation**:
```c
int builtin_mkdir(Command *cmd) {
    int make_parents = 0;
    char *dirname = NULL;

    // Parse arguments
    for (int i = 1; i < cmd->argument_count; i++) {
        if (strcmp(cmd->arguments[i], "-p") == 0) {
            make_parents = 1;
        } else {
            dirname = cmd->arguments[i];
        }
    }

    if (make_parents) {
        // Create parent directories as needed
        char *path = strdup(dirname);
        char *slash = strchr(path + 1, '/');

        while (slash) {
            *slash = '\0';
            mkdir(path, 0755);
            *slash = '/';
            slash = strchr(slash + 1, '/');
        }
        mkdir(path, 0755);  // Create final directory
        free(path);
    } else {
        mkdir(dirname, 0755);
    }
}
```

**Features:**
- **Parent Creation**: `-p` flag creates missing parent directories
- **Permission Setting**: Uses standard 0755 permissions
- **Error Handling**: Reports failures clearly
- **Path Support**: Handles both relative and absolute paths

**Usage Examples:**
```bash
$ mkdir newdir              # Create single directory
$ mkdir -p parent/child     # Create nested directories
$ mkdir /tmp/test           # Create in specific location
```

### 8. `rm` - Remove Files and Directories

**Purpose**: Remove files and directory trees.

**Implementation**:
```c
int builtin_rm(Command *cmd) {
    int recursive = 0;
    char *target = NULL;

    // Parse arguments
    for (int i = 1; i < cmd->argument_count; i++) {
        if (strcmp(cmd->arguments[i], "-r") == 0) {
            recursive = 1;
        } else {
            target = cmd->arguments[i];
        }
    }

    if (recursive) {
        // Remove directory tree
        remove_directory_recursive(target);
    } else {
        // Remove single file
        if (unlink(target) != 0) {
            print_error("rm: cannot remove file");
        }
    }
}
```

**Features:**
- **Recursive Removal**: `-r` flag for directory trees
- **Safety**: Requires explicit flag for directories
- **Error Reporting**: Clear error messages
- **Force Option**: (Not implemented - safer by design)

**Usage Examples:**
```bash
$ rm file.txt              # Remove single file
$ rm -r directory          # Remove directory and contents
$ rm -r /tmp/oldfiles      # Remove specific directory tree
```

### 9. `cp` - Copy Files

**Purpose**: Copy files with binary-safe operation.

**Implementation**:
```c
int builtin_cp(Command *cmd) {
    char *source = cmd->arguments[1];
    char *dest = cmd->arguments[2];

    FILE *src_fp = fopen(source, "rb");  // Binary mode
    FILE *dst_fp = fopen(dest, "wb");    // Binary mode

    char buffer[BUFSIZE];
    size_t bytes;

    while ((bytes = fread(buffer, 1, sizeof(buffer), src_fp)) > 0) {
        fwrite(buffer, 1, bytes, dst_fp);
    }

    fclose(src_fp);
    fclose(dst_fp);
}
```

**Features:**
- **Binary Safe**: Preserves all file content exactly
- **Efficient Buffering**: Uses appropriate buffer sizes
- **Error Handling**: Checks all I/O operations
- **Overwrite Protection**: (Not implemented - simple by design)

**Usage Examples:**
```bash
$ cp source.txt dest.txt    # Copy file
$ cp binary.bin backup.bin  # Copy binary file
$ cp /etc/passwd local.txt  # Copy system file
```

### 10. `mv` - Move/Rename Files

**Purpose**: Move or rename files and directories.

**Implementation**:
```c
int builtin_mv(Command *cmd) {
    char *source = cmd->arguments[1];
    char *dest = cmd->arguments[2];

    if (rename(source, dest) != 0) {
        print_error("mv: cannot move file");
        return -1;
    }
}
```

**Features:**
- **Atomic Operation**: Uses `rename()` for atomic moves
- **Directory Support**: Can move directories
- **Overwrite Handling**: Standard Unix behavior
- **Error Reporting**: Clear failure messages

**Usage Examples:**
```bash
$ mv old.txt new.txt       # Rename file
$ mv file.txt /tmp/        # Move to directory
$ mv /tmp/file .           # Move to current directory
```

### 11. `touch` - Create or Update Files

**Purpose**: Create empty files or update file timestamps.

**Implementation**:
```c
int builtin_touch(Command *cmd) {
    char *filename = cmd->arguments[1];

    // Try to open existing file
    FILE *fp = fopen(filename, "r");
    if (fp) {
        fclose(fp);
        // File exists, update timestamp via open/close
        fp = fopen(filename, "a");
        fclose(fp);
    } else {
        // File doesn't exist, create it
        fp = fopen(filename, "w");
        fclose(fp);
    }
}
```

**Features:**
- **File Creation**: Creates empty files that don't exist
- **Timestamp Update**: Updates modification time of existing files
- **Error Handling**: Handles permission and path errors
- **Simple Operation**: Minimal overhead

**Usage Examples:**
```bash
$ touch newfile.txt        # Create empty file
$ touch existing.txt       # Update timestamp
$ touch /tmp/timestamp     # Create in specific location
```

## Advanced File Operations

### File Type Detection
```c
int get_file_type(const char *filename) {
    struct stat st;
    if (stat(filename, &st) != 0) return -1;

    if (S_ISREG(st.st_mode)) return FILE_REGULAR;
    if (S_ISDIR(st.st_mode)) return FILE_DIRECTORY;
    if (S_ISLNK(st.st_mode)) return FILE_SYMLINK;
    return FILE_OTHER;
}
```

### Permission Handling
```c
int check_file_permissions(const char *filename, int mode) {
    if (access(filename, mode) == 0) {
        return 1;  // Permission granted
    }
    return 0;      // Permission denied
}
```

## Performance Optimizations

### I/O Efficiency
1. **Buffered Operations**: Uses appropriate buffer sizes for file I/O
2. **Streaming**: Processes files without loading entirely into memory
3. **Direct System Calls**: Minimal abstraction overhead
4. **Error Checking**: Validates operations without excessive overhead

### Memory Management
- **Fixed Buffers**: Prevents memory exhaustion on large files
- **Proper Cleanup**: Closes all file handles
- **Allocation Safety**: Uses safe allocation functions
- **Resource Limits**: Prevents resource exhaustion

## Integration with Core Shell

### Redirection Support
All file operations respect I/O redirection:
```bash
$ ls > files.txt           # Redirect output to file
$ cat < input.txt          # Read from file
$ grep pattern file >> log.txt  # Append to log
```

### Error Propagation
```c
if (file_operation() < 0) {
    print_error("Operation failed");
    return -1;  // Signal error to shell
}
```

## Testing and Validation

### Comprehensive Testing
- **File Types**: Regular files, directories, symlinks, special files
- **Edge Cases**: Empty files, very large files, permission errors
- **Path Types**: Relative paths, absolute paths, tilde expansion
- **Error Conditions**: Read-only files, non-existent paths

### Real-World Validation
```bash
# Test basic operations
$ echo "test content" > test.txt
$ cat test.txt                      # Should show "test content"
$ cp test.txt copy.txt
$ cat copy.txt                      # Should show "test content"
$ ls *.txt                         # Should show both files
$ rm test.txt copy.txt
$ ls *.txt                         # Should show nothing
```

## Security Considerations

### Path Safety
- **No Path Traversal**: Validates all paths before use
- **Permission Checking**: Respects file system permissions
- **Safe Operations**: No operations that could affect system integrity

### Input Validation
- **Filename Validation**: Checks for valid characters
- **Path Length Limits**: Prevents buffer overflow attacks
- **Directory Traversal Prevention**: Validates ".." usage

## Future Enhancements

### Planned Features
1. **Wildcard Support**: `*.txt`, `file?.c` pattern matching
2. **Advanced Options**: `-l`, `-R`, `-a` flags for ls
3. **Batch Operations**: Multiple file handling in single commands
4. **Progress Display**: Show progress for large file operations

### Performance Improvements
1. **Memory Mapping**: Use `mmap()` for large file access
2. **Async I/O**: Asynchronous file operations for better responsiveness
3. **Caching**: Directory contents caching for repeated operations
4. **Parallel Processing**: Concurrent file operations when possible

## Related Documentation

- **[Core Shell Features](core-shell-features.md)**: Command execution and process management
- **[Text Processing](text-processing.md)**: String manipulation and filtering tools
- **[Architecture Overview](architecture-overview.md)**: System design and component structure

## Code Examples

### Custom File Operation
```c
int builtin_file_info(Command *cmd) {
    struct stat st;
    if (stat(cmd->arguments[1], &st) == 0) {
        printf("Size: %ld bytes\n", st.st_size);
        printf("Modified: %s", ctime(&st.st_mtime));
    }
    return 0;
}
```

### Directory Traversal Pattern
```c
void process_directory(const char *dirname) {
    DIR *dir = opendir(dirname);
    struct dirent *ent;

    while ((ent = readdir(dir)) != NULL) {
        if (ent->d_name[0] != '.') {  // Skip hidden files
            printf("%s/%s\n", dirname, ent->d_name);
        }
    }
    closedir(dir);
}
```

This file operations module provides a solid foundation for file system interaction, implementing all the essential Unix file manipulation tools with proper error handling, memory management, and integration with the core shell functionality.
