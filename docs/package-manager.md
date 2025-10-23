# Package Manager

## Overview

MyShell includes a sophisticated package management system that provides both high-level package management operations and direct system package manager integration. The system features automatic backend detection and persistent configuration, making it adapt to any Linux distribution seamlessly.

## Architecture

### Dual-Layer Architecture

The package manager operates on two levels:

1. **Custom Package System**: High-level package management with metadata, repositories, and dependency resolution
2. **System Integration**: Direct interface to native package managers (apt, pacman, dnf, yum, zypper, apk)

### Backend System

The package manager supports multiple backends through a unified interface:

```c
typedef enum {
    BACKEND_CUSTOM = 0,  // Original custom implementation
    BACKEND_PACMAN = 1,  // Arch Linux pacman
    BACKEND_APT = 2,     // Debian/Ubuntu apt
    BACKEND_YUM = 3,     // RHEL/CentOS yum
    BACKEND_DNF = 4,     // Fedora dnf
    BACKEND_ZYPPER = 5,  // SUSE zypper
    BACKEND_APK = 6      // Alpine apk
} PackageManagerBackend;
```

## Automatic Backend Detection

### Distribution Detection Algorithm

**Implementation** (`backend.c`):
```c
PackageManagerBackend pkg_detect_distribution_backend(void) {
    FILE *fp;
    char line[256];

    // Check /etc/os-release (most modern distributions)
    fp = fopen("/etc/os-release", "r");
    if (fp != NULL) {
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\n")] = 0;

            // Distribution-specific detection
            if (strstr(line, "ID=arch") || strstr(line, "ID=\"arch\"")) {
                fclose(fp);
                return BACKEND_PACMAN;
            } else if (strstr(line, "ID=ubuntu") || strstr(line, "ID=debian")) {
                fclose(fp);
                return BACKEND_APT;
            } else if (strstr(line, "ID=fedora")) {
                fclose(fp);
                return BACKEND_DNF;
            } else if (strstr(line, "ID=opensuse") || strstr(line, "ID=sles")) {
                fclose(fp);
                return BACKEND_ZYPPER;
            } else if (strstr(line, "ID=alpine")) {
                fclose(fp);
                return BACKEND_APK;
            } else if (strstr(line, "ID=centos") || strstr(line, "ID=rhel")) {
                fclose(fp);
                return BACKEND_YUM;
            }
        }
        fclose(fp);
    }

    // Fallback detection methods
    // ... additional fallback checks

    return BACKEND_CUSTOM;  // Default fallback
}
```

**Detection Priority:**
1. **Primary**: `/etc/os-release` (modern distributions)
2. **Fallback 1**: `/etc/redhat-release` (older RHEL systems)
3. **Fallback 2**: `/etc/debian_version` (Debian/Ubuntu)
4. **Fallback 3**: `/etc/alpine-release` (Alpine)
5. **Default**: Custom backend

### Persistent Configuration

**Configuration Storage**:
```c
// Save backend preference
int pkg_save_backend_config(PackageManagerBackend backend) {
    char config_path[MAX_PATH_LENGTH];
    snprintf(config_path, sizeof(config_path), "%s/%s", getenv("HOME"), CONFIG_FILE_PATH);

    FILE *fp = fopen(config_path, "w");
    if (fp != NULL) {
        fprintf(fp, "backend=%d\n", backend);
        fclose(fp);
        return 0;
    }
    return -1;
}

// Load backend preference
PackageManagerBackend pkg_load_backend_config(void) {
    // Read from ~/.myshell_config
    // Return saved backend or BACKEND_CUSTOM if not found
}
```

**Configuration Features:**
- **Automatic Saving**: Detected backend saved for future runs
- **User Override**: Manual backend selection persists
- **Validation**: Checks backend availability before using
- **Error Handling**: Graceful fallback if config corrupted

## System Integration Commands

### Installation Commands

#### `pkg system-install` - Install System Packages
```c
int pkg_system_install(const char *system_package_name) {
    char command[MAX_COMMAND_LENGTH];

    switch (current_backend) {
        case BACKEND_PACMAN:
            snprintf(command, sizeof(command), "sudo pacman -S %s --noconfirm", system_package_name);
            break;
        case BACKEND_APT:
            snprintf(command, sizeof(command), "sudo apt install %s -y", system_package_name);
            break;
        case BACKEND_DNF:
            snprintf(command, sizeof(command), "sudo dnf install %s -y", system_package_name);
            break;
        // ... other backends
    }

    printf("Executing: %s\n", command);
    return system(command);
}
```

**Backend-Specific Commands:**
- **Arch Linux**: `sudo pacman -S package --noconfirm`
- **Ubuntu/Debian**: `sudo apt install package -y`
- **Fedora**: `sudo dnf install package -y`
- **CentOS/RHEL**: `sudo yum install package -y`
- **SUSE**: `sudo zypper install package -y`
- **Alpine**: `sudo apk add package`

#### `pkg system-remove` - Remove System Packages
```c
int pkg_system_remove(const char *system_package_name) {
    // Similar implementation with backend-specific remove commands
    // pacman: -R, apt: remove, dnf: remove, yum: remove, etc.
}
```

#### `pkg system-update` - Update System Packages
```c
int pkg_system_update(void) {
    switch (current_backend) {
        case BACKEND_PACMAN:
            system("sudo pacman -Syu --noconfirm");
            break;
        case BACKEND_APT:
            system("sudo apt update && sudo apt upgrade -y");
            break;
        // ... other backends
    }
}
```

### Search and Query Commands

#### `pkg system-search` - Search System Packages
```c
int pkg_system_search(const char *query) {
    char command[MAX_COMMAND_LENGTH];

    switch (current_backend) {
        case BACKEND_PACMAN:
            snprintf(command, sizeof(command), "pacman -Ss %s", query);
            break;
        case BACKEND_APT:
            snprintf(command, sizeof(command), "apt search %s", query);
            break;
        // ... other backends
    }

    return system(command);
}
```

#### `pkg system-list` - List Installed Packages
```c
int pkg_system_list_installed(void) {
    // Backend-specific commands to list installed packages
    // pacman: -Q, apt: list --installed, dnf: list installed, etc.
}
```

#### `pkg system-info` - Show Package Information
```c
int pkg_system_info(const char *package_name) {
    // Show detailed information about specific packages
    // pacman: -Qi, apt: show, dnf: info, etc.
}
```

## Custom Package Management

### Database Structure

**SQLite Database Schema**:
```sql
-- Package metadata storage
CREATE TABLE packages (
    name TEXT PRIMARY KEY,
    version TEXT,
    description TEXT,
    dependencies TEXT,  -- Comma-separated
    files TEXT,         -- Space-separated installed files
    installed_path TEXT,
    installed INTEGER,
    backend INTEGER,    -- Which backend manages this package
    system_name TEXT    -- Actual system package name if different
);

-- Repository configuration
CREATE TABLE repositories (
    name TEXT PRIMARY KEY,
    url TEXT,
    enabled INTEGER
);

-- Configuration storage
CREATE TABLE config (
    key TEXT PRIMARY KEY,
    value TEXT
);
```

### Package Structure
```c
typedef struct {
    char name[MAX_PACKAGE_NAME];
    char version[MAX_PACKAGE_VERSION];
    char description[MAX_PACKAGE_DESC];
    char *dependencies;     // Comma-separated list
    char *files;           // Space-separated list of installed files
    char installed_path[MAX_PATH_LENGTH];
    int installed;
    PackageManagerBackend backend;
    char system_name[MAX_PACKAGE_NAME];
} Package;
```

### Core Package Operations

#### Installation Process
```c
int pkg_install(const char *package_name) {
    // 1. Resolve package in repositories
    // 2. Check dependencies
    // 3. Download package files
    // 4. Install to custom location
    // 5. Update database
    // 6. Create symlinks if needed
}
```

#### Repository Management
```c
int pkg_repo_add(const char *name, const char *url) {
    // Add repository to database
    // Download repository metadata
    // Update local package cache
}

int repo_download_metadata(const char *url, const char *local_path) {
    // Download and parse repository package lists
    // Support multiple repository formats
}
```

## Backend Management Commands

### Backend Information Commands

#### `pkg backend-list` - List Available Backends
```c
int builtin_pkg_backend_list(Command *cmd) {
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
    }

    pkg_free_backends(backends, count);
    return 0;
}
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

#### `pkg backend-set` - Manually Set Backend
```c
int builtin_pkg_backend_set(Command *cmd) {
    const char *backend_name = cmd->arguments[2];

    // Map string names to enum values
    if (strcmp(backend_name, "apt") == 0) {
        backend = BACKEND_APT;
    } else if (strcmp(backend_name, "pacman") == 0) {
        backend = BACKEND_PACMAN;
    }
    // ... other backends

    // Validate backend availability
    if (pkg_set_backend(backend) == 0) {
        // Save configuration for persistence
        pkg_save_backend_config(backend);
        printf("Backend set to: %s\n", backend_name);
    }
}
```

**Usage Examples:**
```bash
$ pkg backend-list                    # Show all backends
$ pkg backend-set apt                 # Set backend to apt
$ pkg backend-set pacman              # Set backend to pacman
$ pkg backend-save                    # Save current backend config
```

### Backend Validation

**Availability Checking**:
```c
int pkg_get_backend_info(PackageManagerBackend backend, BackendInfo *info) {
    // Check if backend command exists in PATH
    if (access(backend_info[i].command, F_OK) == 0) {
        info->available = 1;
    } else {
        // Try common system paths
        char full_path[MAX_PATH_LENGTH];
        snprintf(full_path, sizeof(full_path), "/usr/sbin/%s", backend_info[i].command);
        info->available = (access(full_path, F_OK) == 0);
    }
}
```

**Validation Features:**
- **PATH Checking**: Verifies command exists in standard locations
- **Common Paths**: Checks `/usr/bin/` and `/usr/sbin/`
- **Real-time Status**: Current availability, not cached
- **Error Reporting**: Clear messages for unavailable backends

## Advanced Features

### Dependency Resolution

**Dependency Structure**:
```c
int resolve_dependencies(char **deps, int dep_count) {
    // Topological sort of dependencies
    // Check for circular dependencies
    // Validate all dependencies can be satisfied
    // Return ordered installation list
}
```

**Resolution Algorithm**:
1. **Parse Dependencies**: Extract dependency lists from package metadata
2. **Build Graph**: Create dependency graph
3. **Topological Sort**: Order packages for installation
4. **Cycle Detection**: Detect and report circular dependencies
5. **Validation**: Ensure all dependencies can be resolved

### Repository Management

**Repository Structure**:
```c
typedef struct {
    char name[MAX_PACKAGE_NAME];
    char url[MAX_PATH_LENGTH];
    int enabled;
} Repository;
```

**Repository Operations**:
```c
int repo_update_all(void) {
    // Update metadata from all enabled repositories
    // Download package lists
    // Update local cache
    // Validate repository integrity
}
```

## Integration with Core Shell

### Command Integration

The package manager integrates seamlessly with the shell's command system:

```bash
# System package management
$ pkg system-install htop          # Install using system package manager
$ pkg system-search vim            # Search for vim package
$ pkg system-list                  # List installed system packages
$ pkg system-update                # Update all system packages

# Backend management
$ pkg backend-list                 # Show available backends
$ pkg backend-set apt              # Set backend to apt
$ pkg backend-save                 # Save backend configuration

# Custom package management (future)
$ pkg install mypackage            # Install custom package
$ pkg search mypackage             # Search custom packages
$ pkg list                         # List installed custom packages
```

### Auto-Detection on Startup

**Main Function Integration** (`main.c`):
```c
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
        }
    }

    // If no valid saved backend, auto-detect based on distribution
    if (saved_backend == BACKEND_CUSTOM) {
        PackageManagerBackend detected_backend = pkg_detect_distribution_backend();
        // ... auto-detection and saving logic
    }
}
```

**Startup Behavior:**
1. **Load Configuration**: Check for saved backend preference
2. **Validate Backend**: Ensure saved backend is still available
3. **Auto-Detection**: Detect distribution if no valid saved config
4. **Save Configuration**: Persist detected backend for future runs
5. **User Feedback**: Display selected backend and distribution

## Error Handling and Recovery

### Comprehensive Error Management

**Error Categories:**
1. **Backend Detection Errors**: Distribution detection failures
2. **Configuration Errors**: Corrupted or missing config files
3. **Availability Errors**: Selected backend not available
4. **Execution Errors**: Package manager command failures

**Recovery Mechanisms:**
```c
// Graceful fallback in main()
if (detected_backend != BACKEND_CUSTOM) {
    // Use detected backend
} else {
    printf("Could not detect distribution, using custom backend\n");
    printf("Use 'pkg backend' command to set a specific backend\n");
}
```

### User-Friendly Error Messages

**Example Error Output:**
```
Warning: Could not save backend configuration
Auto-detected distribution: Ubuntu 22.04.3 LTS
Using package manager backend: apt
```

**Error Recovery Options:**
- **Manual Override**: `pkg backend-set <backend>` to manually set backend
- **Configuration Reset**: Delete `~/.myshell_config` to force re-detection
- **Verbose Mode**: `pkg backend-list` to see all available options

## Performance Considerations

### Detection Efficiency
- **Caching**: Backend availability cached during session
- **Early Termination**: Stop detection on first successful match
- **Minimal I/O**: Few file system operations during detection
- **Background Processing**: Non-blocking configuration loading

### Memory Management
- **Fixed Structures**: Backend info uses fixed-size arrays
- **Dynamic Configuration**: Config file reading uses appropriate buffering
- **Resource Cleanup**: Proper cleanup of detection results
- **Memory Pooling**: Reuse detection structures when possible

## Security Considerations

### Safe Backend Execution
- **Command Validation**: Verify backend commands before execution
- **Path Safety**: Use absolute paths when possible
- **Privilege Management**: Proper sudo handling for system operations
- **Input Sanitization**: Validate package names and parameters

### Configuration Security
- **File Permissions**: Set appropriate permissions on config files
- **Input Validation**: Validate backend enum values
- **Path Traversal Prevention**: Safe path handling in config operations
- **Error Information**: Avoid exposing sensitive system information

## Testing and Validation

### Backend Detection Testing

**Test Coverage:**
- **All Supported Distributions**: Ubuntu, Debian, Arch, Fedora, CentOS, SUSE, Alpine
- **Detection Edge Cases**: Modified os-release files, missing files
- **Configuration Persistence**: Save/load cycle validation
- **Backend Availability**: Dynamic availability changes

**Test Commands:**
```bash
# Test detection on different systems
$ pkg backend-list                    # Should show available backends
$ pkg backend-set apt                 # Should set and save backend
$ ./myshell                           # Should load saved config on restart

# Test system integration
$ pkg system-search htop              # Should use correct backend syntax
$ pkg system-install tree             # Should execute appropriate install command
```

### Distribution-Specific Validation

**Ubuntu/Debian Testing:**
```bash
$ pkg system-search vim               # Should use: apt search vim
$ pkg system-install htop             # Should use: sudo apt install htop -y
```

**Arch Linux Testing:**
```bash
$ pkg system-search vim               # Should use: pacman -Ss vim
$ pkg system-install htop             # Should use: sudo pacman -S htop --noconfirm
```

## Future Enhancements

### Advanced Features
1. **Multi-Backend Support**: Use different backends for different operations
2. **Package Conversion**: Convert packages between different package formats
3. **Repository Mirroring**: Local repository mirroring for offline use
4. **Package Signing**: GPG signature verification for packages

### Performance Improvements
1. **Parallel Detection**: Concurrent backend availability checking
2. **Caching Layer**: Cache detection results and package metadata
3. **Incremental Updates**: Only update changed repository data
4. **Background Sync**: Non-blocking repository synchronization

### User Experience Enhancements
1. **Interactive Mode**: Interactive package selection and configuration
2. **Progress Display**: Show installation/update progress
3. **Rollback Support**: Undo package installations
4. **Package Groups**: Install packages by category or function

## Related Documentation

- **[Core Shell Features](core-shell-features.md)**: Command execution and process management
- **[Architecture Overview](architecture-overview.md)**: System design and component structure
- **[Built-in Commands](builtin-commands.md)**: Complete command reference

## Code Examples

### Custom Backend Implementation
```c
// Add new backend support
case BACKEND_NEW_DISTRO:
    snprintf(command, sizeof(command), "newpm install %s", package_name);
    break;
```

### Advanced Detection Logic
```c
PackageManagerBackend detect_custom_distribution(void) {
    // Custom detection logic for specific distributions
    // Check for proprietary package managers
    // Return appropriate backend enum
}
```

### Configuration Management
```c
int update_backend_config(const char *key, const char *value) {
    // Update configuration with new key-value pair
    // Save to both file and database
    // Validate configuration integrity
}
```

This package manager system provides a robust, distribution-aware package management solution that adapts to any Linux environment while maintaining a consistent user interface and comprehensive feature set.
