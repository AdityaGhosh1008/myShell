# Built-in Commands

## Overview

MyShell provides 26+ built-in commands that implement essential shell functionality without requiring external processes. These commands are executed directly by the shell for maximum efficiency and integration.

## Command Categories

### Core Shell Commands

#### `cd` - Change Directory
```bash
$ cd /home/user     # Change to specific directory
$ cd ~              # Change to home directory
$ cd ..             # Go up one directory
$ cd -              # Go to previous directory
```

**Features:**
- **Path Expansion**: Supports `~` for home directory
- **Relative Path Support**: Handles `..` and `.` properly
- **Previous Directory**: `cd -` returns to last directory
- **PWD Update**: Updates `PWD` environment variable

**Implementation**:
```c
int builtin_cd(Command *cmd) {
    char *target_dir = cmd->argument_count > 1 ? cmd->arguments[1] : "~";
    char *expanded_path = expand_path(target_dir);
    char *final_path = expand_variables(expanded_path);

    if (chdir(final_path) == 0) {
        setenv("PWD", final_path, 1);
        return 0;
    }
    return -1;
}
```

#### `pwd` - Print Working Directory
```bash
$ pwd               # Print current directory
```

**Features:**
- **Current Directory**: Shows absolute path of current location
- **No Arguments**: Simple, no-option command
- **Error Handling**: Reports when directory cannot be determined

#### `exit` - Exit Shell
```bash
$ exit              # Exit the shell
```

**Features:**
- **Clean Termination**: Properly terminates shell session
- **History Saving**: Saves command history before exit
- **No Arguments**: Simple exit command

#### `history` - Command History
```bash
$ history           # Show command history
```

**Features:**
- **Persistent Storage**: Commands saved across sessions
- **Numbered Output**: Shows command numbers for reference
- **Recent Commands**: Shows most recent commands first

### Environment Management

#### `export` - Environment Variables
```bash
$ export           # List all environment variables
$ export PATH=/new/path  # Set PATH variable
$ export MY_VAR="hello"   # Set custom variable
```

**Features:**
- **Variable Display**: Shows all environment variables when no arguments
- **Variable Setting**: Sets environment variables with `VAR=value` syntax
- **Error Handling**: Validates variable names and values

#### `echo` - Print Arguments
```bash
$ echo "Hello World"     # Print text
$ echo $HOME            # Print with variable expansion
$ echo $USER $HOME      # Print multiple variables
```

**Features:**
- **Variable Expansion**: Expands `$VAR` and `${VAR}` in arguments
- **Multiple Arguments**: Prints all arguments separated by spaces
- **Newline Termination**: Always ends with newline

### File Operations

#### `cat` - Concatenate Files
```bash
$ cat file.txt           # Display file contents
$ cat file1.txt file2.txt # Concatenate multiple files
$ cat > newfile.txt      # Create file from stdin (Ctrl+D to end)
```

**Features:**
- **Multiple Files**: Concatenates multiple files in order
- **Stdin Support**: Reads from stdin when no files specified
- **Binary Safe**: Handles any file type without corruption
- **Error Recovery**: Continues with other files if one fails

#### `ls` - List Directory
```bash
$ ls                    # List current directory
$ ls /home/user         # List specific directory
```

**Features:**
- **Directory Support**: Lists contents of specified directories
- **Default Current**: Lists current directory when no arguments
- **Simple Output**: Clean, one-file-per-line format

#### `head` - File Beginning
```bash
$ head file.txt         # First 10 lines
$ head -n 5 file.txt    # First 5 lines
$ head -n 1 file.txt    # First line only
```

**Features:**
- **Configurable Lines**: `-n N` for custom line count
- **Default 10**: Shows 10 lines when no option specified
- **File Support**: Works with any readable file

#### `tail` - File End
```bash
$ tail file.txt         # Last 10 lines
$ tail -n 5 file.txt    # Last 5 lines
$ tail -n 1 file.txt    # Last line only
```

**Features:**
- **Circular Buffer**: Efficiently stores only last N lines
- **Memory Efficient**: Handles large files without loading entirely
- **Streaming**: Processes files of any size

#### `grep` - Pattern Search
```bash
$ grep "pattern" file.txt    # Search for pattern in file
$ grep "error" *.log        # Search in all log files
$ grep "TODO" src/*.c       # Search in C source files
```

**Features:**
- **Pattern Matching**: Uses `strstr()` for substring search
- **Line Numbers**: Shows line number with each match
- **File Support**: Searches single files efficiently

#### `find` - File Search
```bash
$ find . "*.txt"           # Find all .txt files
$ find /home "*.c"         # Find C files in home
$ find . "test"            # Find files with "test" in name
```

**Features:**
- **Recursive Search**: Traverses directory trees
- **Pattern Matching**: Substring matching in filenames
- **Path Display**: Shows full paths to found files

### Directory Operations

#### `mkdir` - Create Directories
```bash
$ mkdir newdir             # Create single directory
$ mkdir -p parent/child    # Create nested directories
$ mkdir /tmp/test          # Create in specific location
```

**Features:**
- **Parent Creation**: `-p` flag creates missing parent directories
- **Permission Setting**: Uses standard 0755 permissions
- **Path Support**: Handles both relative and absolute paths

#### `rm` - Remove Files
```bash
$ rm file.txt              # Remove single file
$ rm -r directory          # Remove directory and contents
```

**Features:**
- **Recursive Removal**: `-r` flag for directory trees
- **Safety**: Requires explicit flag for directories
- **Error Reporting**: Clear error messages

#### `cp` - Copy Files
```bash
$ cp source.txt dest.txt   # Copy file
$ cp binary.bin backup.bin # Copy binary file
```

**Features:**
- **Binary Safe**: Preserves all file content exactly
- **Efficient Buffering**: Uses appropriate buffer sizes
- **Error Handling**: Checks all I/O operations

#### `mv` - Move Files
```bash
$ mv old.txt new.txt       # Rename file
$ mv file.txt /tmp/        # Move to directory
```

**Features:**
- **Atomic Operation**: Uses `rename()` for atomic moves
- **Directory Support**: Can move directories
- **Overwrite Handling**: Standard Unix behavior

#### `touch` - Create/Update Files
```bash
$ touch newfile.txt        # Create empty file
$ touch existing.txt       # Update timestamp
```

**Features:**
- **File Creation**: Creates empty files that don't exist
- **Timestamp Update**: Updates modification time of existing files
- **Error Handling**: Handles permission and path errors

### Text Processing

#### `sort` - Sort Lines
```bash
$ sort file.txt            # Sort file alphabetically
$ cat unsorted.txt | sort  # Sort from stdin
```

**Features:**
- **In-Memory Sorting**: Loads entire file for sorting
- **Stable Sort**: Maintains relative order of equal elements
- **Dynamic Memory**: Handles variable-sized input

#### `wc` - Word Count
```bash
$ wc file.txt              # Count lines, words, characters
$ cat file.txt | wc        # Count from stdin
$ wc *.c                   # Count multiple files
```

**Features:**
- **Multiple Metrics**: Lines, words, and characters
- **Stdin Support**: Processes input from stdin
- **File Reporting**: Shows filename in output

#### `uniq` - Remove Duplicates
```bash
$ sort file.txt | uniq     # Remove duplicates from sorted file
$ cat repeated.txt | uniq  # Remove duplicates from stdin
```

**Features:**
- **Duplicate Detection**: Compares consecutive lines
- **Memory Efficient**: Only stores current and previous lines
- **Stdin Support**: Processes piped input

#### `cut` - Extract Columns
```bash
$ cut -d: -f1 /etc/passwd   # Extract usernames from passwd
$ cut -d" " -f2 file.txt    # Extract second space-separated field
```

**Features:**
- **Configurable Delimiter**: `-d` flag for custom field separators
- **Field Selection**: `-f` flag for specific column extraction
- **Stdin Support**: Processes piped input

#### `tr` - Translate Characters
```bash
$ echo "Hello" | tr 'A-Z' 'a-z'  # Convert to lowercase
$ tr ' ' '\n' < file.txt         # Replace spaces with newlines
```

**Features:**
- **Character Translation**: Replace characters from set1 with set2
- **Set Handling**: Supports character ranges and individual characters
- **Stdin Processing**: Designed for pipeline usage

## Package Manager Commands

### System Package Management

#### `pkg system-install` - Install System Packages
```bash
$ pkg system-install htop     # Install htop using system package manager
$ pkg system-install vim      # Install vim
$ pkg system-install git      # Install git
```

**Features:**
- **Auto-Detection**: Uses appropriate package manager for your distribution
- **Sudo Handling**: Automatically uses sudo for installation
- **Backend-Specific**: Uses correct syntax for each package manager

#### `pkg system-search` - Search System Packages
```bash
$ pkg system-search vim       # Search for vim package
$ pkg system-search python   # Search for python packages
```

**Features:**
- **Distribution-Aware**: Uses correct search syntax for each backend
- **Real-time Results**: Shows current package availability

#### `pkg system-list` - List Installed Packages
```bash
$ pkg system-list             # List all installed system packages
```

**Features:**
- **Complete Listing**: Shows all installed packages
- **Backend Integration**: Uses native package manager listing

#### `pkg system-update` - Update System Packages
```bash
$ pkg system-update           # Update all system packages
```

**Features:**
- **Full System Update**: Updates packages and system
- **Distribution-Specific**: Uses appropriate update commands

### Backend Management

#### `pkg backend-list` - List Available Backends
```bash
$ pkg backend-list            # Show all available package manager backends
```

**Output Example:**
```
Available package manager backends:
  pacman [available]
  apt [available]
  yum [unavailable]
  dnf [available]
  zypper [unavailable]
  apk [unavailable]
  custom [available]

Current backend: apt
```

**Features:**
- **Availability Status**: Shows which backends are available on current system
- **Current Backend**: Displays currently active backend
- **Real-time Detection**: Checks availability dynamically

#### `pkg backend-set` - Set Package Manager Backend
```bash
$ pkg backend-set apt         # Set backend to apt
$ pkg backend-set pacman      # Set backend to pacman
$ pkg backend-set dnf         # Set backend to dnf
```

**Features:**
- **Persistent Configuration**: Saves backend choice for future sessions
- **Validation**: Checks backend availability before setting
- **User Feedback**: Confirms backend change

#### `pkg backend-save` - Save Backend Configuration
```bash
$ pkg backend-save            # Save current backend configuration
```

**Features:**
- **Configuration Persistence**: Saves current backend to config file
- **Validation**: Confirms successful save operation

## Command Implementation Details

### Built-in Command Dispatch

**Dispatch Mechanism** (`executor.c`):
```c
int execute_builtin(Command *cmd) {
    if (strcmp(cmd->command, "cd") == 0) {
        return builtin_cd(cmd);
    } else if (strcmp(cmd->command, "pwd") == 0) {
        return builtin_pwd(cmd);
    } else if (strcmp(cmd->command, "pkg") == 0) {
        // Handle pkg subcommands
        return execute_pkg_command(cmd);
    }
    // ... other built-ins
}
```

**Benefits:**
- **Fast Execution**: No process creation overhead
- **Direct Integration**: Direct access to shell internals
- **Memory Efficient**: No argument array copying
- **State Access**: Direct access to shell state

### Error Handling Pattern

**Consistent Error Handling**:
```c
int builtin_example(Command *cmd) {
    if (cmd == NULL) return -1;

    // Validate arguments
    if (cmd->argument_count < 2) {
        print_error("Missing required arguments");
        return -1;
    }

    // Perform operation
    if (some_operation() < 0) {
        print_error("Operation failed");
        return -1;
    }

    return 0;  // Success
}
```

**Error Categories:**
1. **Invalid Arguments**: Wrong number or format of arguments
2. **System Errors**: File not found, permission denied, etc.
3. **Operation Failures**: Command-specific failures
4. **Resource Errors**: Memory allocation, file access failures

## Performance Characteristics

### Execution Speed
- **No Fork Overhead**: Built-ins execute in same process
- **Direct System Calls**: Minimal abstraction layers
- **Efficient Algorithms**: Optimized for common use cases
- **Memory Locality**: Good cache performance

### Memory Usage
- **Fixed Overhead**: Small memory footprint per command
- **No Argument Copying**: Direct access to command structures
- **Streaming Operations**: Process data without storing everything
- **Resource Cleanup**: Proper memory deallocation

## Integration Features

### Redirection Support
All built-in commands support I/O redirection:
```bash
$ ls > files.txt              # Redirect output to file
$ cat < input.txt             # Read from file
$ grep pattern file.txt >> log.txt  # Append to log
```

### Pipeline Compatibility
Built-ins work seamlessly in command pipelines:
```bash
$ find . -name "*.c" | grep "main" | wc -l
$ cat largefile.txt | head -n 20 | tail -n 10
$ ls | sort | uniq > unique_files.txt
```

### Variable Expansion
Built-ins support environment variable expansion:
```bash
$ echo $HOME                  # Expands to home directory
$ cd $PROJECT_DIR             # Changes to project directory
$ export MY_PATH=$HOME/bin    # Sets path with expansion
```

## Testing and Validation

### Command Testing
Each built-in command is tested for:
- **Basic Functionality**: Core operation works correctly
- **Argument Handling**: Proper parsing of command arguments
- **Error Conditions**: Graceful handling of error cases
- **Edge Cases**: Empty input, large files, special characters

### Integration Testing
- **Pipeline Testing**: Commands work correctly in pipelines
- **Redirection Testing**: I/O redirection works properly
- **Variable Testing**: Environment variable expansion
- **Error Propagation**: Errors propagate correctly through pipelines

## Future Built-in Commands

### Planned Additions
1. **Job Control**: `jobs`, `fg`, `bg` for process management
2. **Advanced Navigation**: `pushd`, `popd`, `dirs` for directory stack
3. **Process Information**: `ps`, `kill`, `top`-like commands
4. **Network Commands**: `ping`, `wget`, `curl` implementations

### Enhancement Opportunities
1. **Command Options**: Add more command-line options to existing commands
2. **Interactive Mode**: Interactive versions of commands like `rm -i`
3. **Progress Display**: Show progress for long-running operations
4. **Batch Operations**: Multi-file operations in single commands

## Related Documentation

- **[Core Shell Features](core-shell-features.md)**: Command execution and process management
- **[File Operations](file-operations.md)**: Detailed file manipulation implementations
- **[Text Processing](text-processing.md)**: Text manipulation algorithms
- **[Package Manager](package-manager.md)**: Package management system details
- **[Architecture Overview](architecture-overview.md)**: System design and component structure

## Command Summary Table

| Command | Category | Description | Key Features |
|---------|----------|-------------|--------------|
| `cd` | Navigation | Change directory | Path expansion, PWD update |
| `pwd` | Navigation | Print working directory | Current directory display |
| `exit` | Process | Exit shell | Clean termination |
| `history` | Process | Command history | Persistent storage |
| `export` | Environment | Environment variables | Variable setting/display |
| `echo` | Environment | Print arguments | Variable expansion |
| `cat` | File | Concatenate files | Multiple files, binary safe |
| `ls` | File | List directory | Directory contents |
| `head` | File | File beginning | Configurable line count |
| `tail` | File | File end | Circular buffer, streaming |
| `grep` | File | Pattern search | Line numbers, pattern matching |
| `find` | File | File search | Recursive search, patterns |
| `mkdir` | Directory | Create directories | Parent creation (-p) |
| `rm` | Directory | Remove files | Recursive removal (-r) |
| `cp` | Directory | Copy files | Binary safe, efficient |
| `mv` | Directory | Move files | Atomic operations |
| `touch` | Directory | Create/update files | Timestamp management |
| `sort` | Text | Sort lines | In-memory sorting, stable |
| `wc` | Text | Word count | Multiple metrics, stdin |
| `uniq` | Text | Remove duplicates | Memory efficient, stdin |
| `cut` | Text | Extract columns | Field extraction, delimiters |
| `tr` | Text | Translate characters | Character translation, sets |
| `pkg system-*` | Package | System package management | Auto-detection, multi-backend |
| `pkg backend-*` | Package | Backend management | Configuration, validation |

This comprehensive set of built-in commands provides all essential shell functionality while maintaining high performance, robust error handling, and seamless integration with the core shell architecture.
