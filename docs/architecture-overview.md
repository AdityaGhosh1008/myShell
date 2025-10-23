# Architecture Overview

## System Design

MyShell is designed as a modular, extensible shell that implements core Unix shell functionality while maintaining clean separation of concerns. The architecture follows Unix philosophy of small, focused tools that work together through well-defined interfaces.

## Core Architecture Principles

### 1. Modularity
- **Single Responsibility**: Each module has one primary function
- **Loose Coupling**: Modules interact through stable interfaces
- **High Cohesion**: Related functionality grouped together

### 2. Unix Philosophy
- **Small Tools**: Each command does one thing well
- **Pipeline Support**: Tools work together through stdin/stdout
- **Text Interface**: Human-readable, scriptable interfaces
- **Composition**: Complex operations from simple tool combinations

### 3. Robustness
- **Error Handling**: Comprehensive error reporting and recovery
- **Resource Management**: Proper cleanup and memory management
- **Input Validation**: Safe handling of user input
- **Graceful Degradation**: Continue operation when possible

## Component Architecture

### Main Components

```
┌─────────────────────────────────────────────────────────┐
│                    MyShell                              │
├─────────────────────────────────────────────────────────┤
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────┐  │
│  │   Main      │  │  Parser     │  │   Executor      │  │
│  │   Loop      │  │             │  │                 │  │
│  └─────────────┘  └─────────────┘  └─────────────────┘  │
├─────────────────────────────────────────────────────────┤
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────┐  │
│  │  Builtins   │  │  History    │  │  File I/O       │  │
│  │             │  │             │  │                 │  │
│  └─────────────┘  └─────────────┘  └─────────────────┘  │
├─────────────────────────────────────────────────────────┤
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────┐  │
│  │ Text Proc   │  │   Utils     │  │ Package Mgr     │  │
│  │             │  │             │  │                 │  │
│  └─────────────┘  └─────────────┘  └─────────────────┘  │
└─────────────────────────────────────────────────────────┘
```

### Component Responsibilities

#### 1. Main Loop (`main.c`)
- **Terminal Setup**: Configure terminal for shell operation
- **Signal Handling**: Manage SIGINT, SIGTSTP, and other signals
- **Input Processing**: Read and process user commands
- **Initialization**: Set up shell environment and load configuration

#### 2. Parser (`parser.c`)
- **Tokenization**: Break input into tokens respecting quotes
- **Redirection**: Parse `<`, `>`, `>>` operators
- **Background Jobs**: Handle `&` background execution
- **Variable Expansion**: Process `$VAR` and `${VAR}` syntax

#### 3. Executor (`executor.c`)
- **Command Dispatch**: Route commands to appropriate handlers
- **Process Management**: Fork/exec external commands
- **Built-in Execution**: Execute internal shell commands
- **Redirection Handling**: Manage file descriptor redirection

#### 4. Built-ins (`builtins.c`)
- **Command Implementation**: Core shell built-in commands
- **Navigation**: `cd`, `pwd`, directory operations
- **Environment**: `export`, `echo`, variable management
- **Process Control**: `exit`, `history`, session management

#### 5. File Operations (`fileops.c`)
- **File Manipulation**: `cat`, `ls`, `head`, `tail`, `grep`, `find`
- **Directory Operations**: `mkdir`, `rm`, `cp`, `mv`, `touch`
- **I/O Management**: Efficient file reading and writing
- **Path Resolution**: Handle relative and absolute paths

#### 6. Text Processing (`textproc.c`)
- **Text Manipulation**: `sort`, `wc`, `uniq`, `cut`, `tr`
- **Line Processing**: Efficient line-by-line operations
- **Pattern Matching**: String search and manipulation
- **Data Transformation**: Convert between text formats

#### 7. History (`history.c`)
- **Command Storage**: Save/load command history
- **Persistence**: File-based history storage
- **Navigation**: (Planned) arrow key navigation
- **Deduplication**: Avoid storing duplicate commands

#### 8. Utilities (`utils.c`)
- **Memory Management**: Safe allocation functions
- **String Operations**: Path expansion, variable substitution
- **Error Reporting**: Consistent error message formatting
- **Validation**: Input sanitization and bounds checking

#### 9. Package Manager (`packagemanager/`)
- **Backend Detection**: Automatic distribution detection
- **System Integration**: Interface to native package managers
- **Custom Packages**: High-level package management system
- **Repository Management**: Package repository handling

## Data Flow Architecture

### Command Execution Flow

```
User Input
     ↓
   Parser
     ↓
Command Structure
     ↓
  Executor
     ↓
Built-in Check
     ↓
┌─────────────┐
│   Built-in  │  External Command
│   Command   │     ↓
│             │   Fork()
│             │     ↓
│             │   Child Process
│             │     ↓
│             │   execvp()
│             │     ↓
│             │   Execute
│             │     ↓
│             │   Exit
│             │     ↓
│             │  Parent Wait
└─────────────┘
       ↓
   Output
```

### Built-in Command Flow

```
Command Structure
     ↓
execute_builtin()
     ↓
Command-specific Function
     ↓
  (e.g., builtin_cd)
     ↓
System Call / Operation
     ↓
Return Result
```

### External Command Flow

```
Command Structure
     ↓
execute_external()
     ↓
fork()
     ↓
   ┌─────────────┐
   │   Parent    │
   │   Process   │
   │   waitpid() │
   └─────────────┘
          ↓
   ┌─────────────┐
   │   Child     │
   │   Process   │
   │   execvp()  │
   └─────────────┘
```

## Memory Architecture

### Memory Management Strategy

#### Safe Allocation Pattern
```c
void* safe_malloc(size_t size) {
    void *ptr = malloc(size);
    if (!ptr) {
        print_error("Memory allocation failed");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

char* safe_strdup(const char *str) {
    char *result = strdup(str);
    if (!result) {
        print_error("String duplication failed");
        exit(EXIT_FAILURE);
    }
    return result;
}
```

#### Memory Usage Patterns
- **Fixed Buffers**: Command input, file I/O buffers
- **Dynamic Allocation**: Variable-sized data structures
- **Automatic Cleanup**: Proper deallocation in all paths
- **Bounds Checking**: Prevent buffer overflow attacks

### Data Structure Design

#### Command Structure
```c
typedef struct {
    char *command;           // Command name
    char **arguments;        // Argument array
    int argument_count;      // Number of arguments
    char *input_file;        // Input redirection file
    char *output_file;       // Output redirection file
    int append_output;       // Append flag for output
    int background;          // Background execution flag
} Command;
```

#### History Structure
```c
typedef struct {
    char commands[MAX_HISTORY_SIZE][MAX_COMMAND_LENGTH];
    int count;               // Current number of commands
    int current_index;       // Current navigation position
} History;
```

## Process Architecture

### Process Management

#### Fork/Exec Pattern
```c
pid_t pid = fork();
if (pid == 0) {
    // Child process
    execvp(command, arguments);
    exit(EXIT_FAILURE);      // Only reached if exec fails
} else if (pid > 0) {
    // Parent process
    if (!background) {
        waitpid(pid, &status, 0);
    }
} else {
    // Fork failed
    print_error("fork failed");
}
```

#### Signal Handling Architecture
```c
void handle_sigint(int sig) {
    // Handle Ctrl+C gracefully
    printf("\n");
    printf("%s", get_prompt());
    fflush(stdout);
}

void setup_signal_handlers(void) {
    signal(SIGINT, handle_sigint);
    signal(SIGTSTP, SIG_IGN);    // Ignore Ctrl+Z
    signal(SIGQUIT, SIG_IGN);    // Ignore Ctrl+\
}
```

## File I/O Architecture

### I/O Redirection System

#### Redirection Implementation
```c
// Output redirection
if (cmd->output_file) {
    int fd = open(cmd->output_file, O_WRONLY|O_CREAT|O_TRUNC, 0644);
    dup2(fd, STDOUT_FILENO);
    close(fd);
}

// Input redirection
if (cmd->input_file) {
    int fd = open(cmd->input_file, O_RDONLY);
    dup2(fd, STDIN_FILENO);
    close(fd);
}
```

#### Pipeline Architecture (Planned)
```c
// Future pipe implementation
int pipe_fd[2];
pipe(pipe_fd);
pid_t pid1 = fork();
// First command writes to pipe
pid_t pid2 = fork();
// Second command reads from pipe
```

## Error Handling Architecture

### Error Management Strategy

#### Centralized Error Reporting
```c
void print_error(const char *message) {
    fprintf(stderr, "Error: %s\n", message);
    if (errno) {
        fprintf(stderr, "System error: %s\n", strerror(errno));
    }
}
```

#### Error Propagation
```c
// Functions return -1 on error
if (some_operation() < 0) {
    print_error("Operation failed");
    return -1;
}
```

#### Graceful Degradation
- **Continue Processing**: Skip failed operations when possible
- **Resource Cleanup**: Free resources even on error paths
- **User Feedback**: Clear error messages with recovery suggestions
- **Logging**: (Future) Comprehensive error logging

## Security Architecture

### Input Validation
- **Buffer Bounds**: All buffers have fixed maximum sizes
- **Path Validation**: Prevent directory traversal attacks
- **Command Validation**: Verify built-in commands
- **Quote Handling**: Proper parsing prevents injection

### Safe Execution
- **No Shell Injection**: Direct `execvp()` usage
- **Privilege Separation**: Minimal privilege requirements
- **Resource Limits**: Prevent resource exhaustion attacks
- **Input Sanitization**: Validate all user input

## Performance Architecture

### Optimization Strategies

#### Algorithmic Optimizations
- **Single-Pass Parsing**: Parse input in one pass when possible
- **Efficient Data Structures**: Choose appropriate structures for operations
- **Lazy Evaluation**: Only compute when needed
- **Caching**: Cache expensive operations (command paths, etc.)

#### Memory Optimizations
- **Fixed Buffers**: Prevent memory exhaustion
- **Streaming**: Process large files without full loading
- **Memory Pools**: Reuse allocations when possible
- **Garbage Collection**: Proper cleanup of dynamic structures

#### I/O Optimizations
- **Buffered I/O**: Use appropriate buffer sizes
- **Direct System Calls**: Minimize abstraction overhead
- **Async Operations**: (Future) asynchronous I/O for better responsiveness
- **Connection Pooling**: (Future) reuse connections for network operations

## Extensibility Architecture

### Plugin System (Future)

#### Extension Points
1. **New Built-ins**: Add to `execute_builtin()` dispatch
2. **Custom Parsers**: Extend `parse_command()` for new syntax
3. **Process Hooks**: Hook into fork/exec lifecycle
4. **I/O Filters**: Custom redirection behavior

#### Module Interface
```c
// Future plugin interface
typedef struct {
    char *name;
    int (*initialize)(void);
    int (*execute)(Command *cmd);
    void (*cleanup)(void);
} ShellModule;
```

### Configuration System

#### Configuration Management
- **File-Based**: `~/.myshell_config` for user preferences
- **Runtime Config**: In-memory configuration for session settings
- **Validation**: Validate configuration values
- **Hot Reload**: (Future) reload configuration without restart

## Testing Architecture

### Test Organization

#### Unit Tests
- **Individual Functions**: Test each function in isolation
- **Mock Objects**: Mock external dependencies
- **Edge Cases**: Test boundary conditions and error cases
- **Performance Tests**: Validate performance characteristics

#### Integration Tests
- **Command Chains**: Test command combinations
- **Pipeline Testing**: (Future) test pipeline operations
- **End-to-End**: Full workflow testing
- **Regression Tests**: Ensure existing functionality preserved

#### Test Infrastructure
```c
// Example test structure
void test_command_parsing(void) {
    Command *cmd = parse_command("ls -la > output.txt");
    assert(cmd->command != NULL);
    assert(cmd->argument_count == 2);
    assert(cmd->output_file != NULL);
    free_command(cmd);
}
```

## Deployment Architecture

### Build System

#### CMake Configuration
```cmake
cmake_minimum_required(VERSION 3.16)
project(myshell C)

add_executable(myshell
    src/main.c
    src/parser.c
    src/executor.c
    src/builtins.c
    src/history.c
    src/utils.c
    src/fileops/fileops.c
    src/fileops/textproc.c
    src/packagemanager/*.c
)

target_include_directories(myshell PRIVATE include)
```

#### Build Process
1. **Configuration**: CMake generates build files
2. **Compilation**: GCC compiles source files
3. **Linking**: Link object files into executable
4. **Installation**: (Optional) install to system paths

### Distribution Strategy

#### Binary Distribution
- **Single Binary**: Self-contained executable
- **No Dependencies**: Only requires standard C library
- **Size Optimization**: Minimal binary footprint
- **Cross-Platform**: (Future) support for different Unix systems

#### Source Distribution
- **CMake Build**: Standard CMake build process
- **Documentation**: Comprehensive documentation included
- **Test Suite**: (Future) automated test suite
- **Examples**: Usage examples and demos

## Quality Assurance Architecture

### Code Quality Measures

#### Static Analysis
- **Compiler Warnings**: Treat warnings as errors
- **Code Formatting**: Consistent style across codebase
- **Documentation**: Comprehensive function documentation
- **Type Safety**: Proper use of C type system

#### Runtime Validation
- **Bounds Checking**: Validate array access
- **Null Pointer Checks**: Validate pointer operations
- **Resource Validation**: Check resource availability
- **Error Propagation**: Proper error handling chains

### Maintenance Strategy

#### Code Organization
- **Clear Separation**: Distinct responsibilities for each module
- **Interface Stability**: Stable interfaces between modules
- **Documentation**: Up-to-date documentation for all features
- **Changelog**: Track changes and improvements

#### Refactoring Support
- **Modular Design**: Easy to modify individual components
- **Test Coverage**: Tests protect against regressions
- **Gradual Updates**: Incremental improvements possible
- **Backward Compatibility**: Maintain compatibility with existing usage

## Future Architecture Evolution

### Scalability Considerations

#### Growth Areas
1. **Command Set**: Add more built-in commands
2. **Feature Set**: Implement advanced shell features
3. **Performance**: Optimize for larger workloads
4. **Extensibility**: Support third-party extensions

#### Architecture Adaptations
1. **Plugin System**: Dynamic loading of extensions
2. **Configuration Management**: More sophisticated configuration
3. **Performance Monitoring**: Built-in performance tracking
4. **Security Hardening**: Enhanced security features

### Technology Evolution

#### Language Features
- **C11 Standards**: Use modern C language features
- **POSIX Compliance**: Adhere to POSIX shell standards
- **Cross-Platform**: Support for different Unix variants
- **Performance**: Leverage modern compiler optimizations

#### System Integration
- **Desktop Integration**: (Future) GUI integration
- **Network Operations**: (Future) network-aware commands
- **Cloud Integration**: (Future) cloud service integration
- **Container Support**: (Future) container environment support

## Related Documentation

- **[Core Shell Features](core-shell-features.md)**: Detailed command execution implementation
- **[File Operations](file-operations.md)**: File manipulation system details
- **[Text Processing](text-processing.md)**: Text manipulation algorithms
- **[Package Manager](package-manager.md)**: Package management system architecture
- **[Built-in Commands](builtin-commands.md)**: Complete command reference

## Architecture Benefits

### Design Advantages
1. **Simplicity**: Clear, understandable component structure
2. **Maintainability**: Easy to modify and extend individual components
3. **Reliability**: Robust error handling and resource management
4. **Performance**: Efficient algorithms and memory usage
5. **Security**: Safe input handling and execution model

### Learning Value
1. **Operating Systems**: Demonstrates core OS concepts
2. **C Programming**: Advanced C techniques and patterns
3. **Software Design**: Clean architecture and modular design
4. **System Programming**: Low-level system API usage
5. **Tool Building**: Creating practical system tools

This architecture provides a solid foundation for a production-quality shell while maintaining the educational clarity that makes the codebase valuable for learning systems programming concepts.
