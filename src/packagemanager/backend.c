#include "../../include/packagemanager.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>

// Global variable to store current backend
static PackageManagerBackend current_backend = BACKEND_CUSTOM;

// Backend information mapping
static const struct {
    PackageManagerBackend backend;
    const char *name;
    const char *command;
} backend_info[] = {
    {BACKEND_PACMAN, "pacman", "pacman"},
    {BACKEND_APT, "apt", "apt"},
    {BACKEND_YUM, "yum", "yum"},
    {BACKEND_DNF, "dnf", "dnf"},
    {BACKEND_ZYPPER, "zypper", "zypper"},
    {BACKEND_APK, "apk", "apk"},
    {BACKEND_CUSTOM, "custom", "custom"}
};

// Detect available backends on the system
int pkg_detect_backends(BackendInfo **backends, int *count) {
    *count = 0;
    *backends = NULL;

    // Count available backends
    int available_count = 0;
    for (int i = 0; i < sizeof(backend_info) / sizeof(backend_info[0]); i++) {
        if (backend_info[i].backend == BACKEND_CUSTOM) {
            available_count++; // Custom is always available
        } else {
            // Check if command exists (try both with and without common paths)
            if (access(backend_info[i].command, F_OK) == 0) {
                available_count++;
            } else {
                // Try with common paths
                char full_path[MAX_PATH_LENGTH];
                snprintf(full_path, sizeof(full_path), "/usr/sbin/%s", backend_info[i].command);
                if (access(full_path, F_OK) == 0) {
                    available_count++;
                } else {
                    snprintf(full_path, sizeof(full_path), "/usr/bin/%s", backend_info[i].command);
                    if (access(full_path, F_OK) == 0) {
                        available_count++;
                    }
                }
            }
        }
    }

    if (available_count == 0) {
        return -1;
    }

    // Allocate memory for backends
    *backends = safe_malloc(available_count * sizeof(BackendInfo));

    // Fill backend information
    int index = 0;
    for (int i = 0; i < sizeof(backend_info) / sizeof(backend_info[0]); i++) {
        BackendInfo *info = &(*backends)[index];

        info->backend = backend_info[i].backend;
        strncpy(info->name, backend_info[i].name, MAX_BACKEND_NAME - 1);
        info->name[MAX_BACKEND_NAME - 1] = '\0';

        if (backend_info[i].backend == BACKEND_CUSTOM) {
            info->available = 1;
        } else {
            // Check if command exists (try both with and without common paths)
            info->available = (access(backend_info[i].command, F_OK) == 0);
            if (!info->available) {
                char full_path[MAX_PATH_LENGTH];
                snprintf(full_path, sizeof(full_path), "/usr/sbin/%s", backend_info[i].command);
                info->available = (access(full_path, F_OK) == 0);
                if (!info->available) {
                    snprintf(full_path, sizeof(full_path), "/usr/bin/%s", backend_info[i].command);
                    info->available = (access(full_path, F_OK) == 0);
                }
            }
        }

        if (info->available) {
            index++;
        }
    }

    *count = index;
    return 0;
}

// Set current backend
int pkg_set_backend(PackageManagerBackend backend) {
    current_backend = backend;
    return 0;
}

// Get current backend
PackageManagerBackend pkg_get_current_backend(void) {
    return current_backend;
}

// Get backend information
int pkg_get_backend_info(PackageManagerBackend backend, BackendInfo *info) {
    for (int i = 0; i < sizeof(backend_info) / sizeof(backend_info[0]); i++) {
        if (backend_info[i].backend == backend) {
            info->backend = backend_info[i].backend;
            strncpy(info->name, backend_info[i].name, MAX_BACKEND_NAME - 1);
            info->name[MAX_BACKEND_NAME - 1] = '\0';

            // Check if backend is actually available
            if (backend == BACKEND_CUSTOM) {
                info->available = 1;
            } else {
                info->available = (access(backend_info[i].command, F_OK) == 0);
                if (!info->available) {
                    char full_path[MAX_PATH_LENGTH];
                    snprintf(full_path, sizeof(full_path), "/usr/sbin/%s", backend_info[i].command);
                    info->available = (access(full_path, F_OK) == 0);
                    if (!info->available) {
                        snprintf(full_path, sizeof(full_path), "/usr/bin/%s", backend_info[i].command);
                        info->available = (access(full_path, F_OK) == 0);
                    }
                }
            }
            return 0;
        }
    }
    return -1;
}

// System package manager integration functions
int pkg_system_install(const char *system_package_name) {
    char command[MAX_COMMAND_LENGTH];

    switch (current_backend) {
        case BACKEND_PACMAN:
            snprintf(command, sizeof(command), "sudo pacman -S %s --noconfirm", system_package_name);
            break;
        case BACKEND_APT:
            snprintf(command, sizeof(command), "sudo apt install %s -y", system_package_name);
            break;
        case BACKEND_YUM:
            snprintf(command, sizeof(command), "sudo yum install %s -y", system_package_name);
            break;
        case BACKEND_DNF:
            snprintf(command, sizeof(command), "sudo dnf install %s -y", system_package_name);
            break;
        case BACKEND_ZYPPER:
            snprintf(command, sizeof(command), "sudo zypper install %s -y", system_package_name);
            break;
        case BACKEND_APK:
            snprintf(command, sizeof(command), "sudo apk add %s", system_package_name);
            break;
        default:
            print_error("Unsupported backend for system installation");
            return -1;
    }

    printf("Executing: %s\n", command);
    return system(command);
}

int pkg_system_remove(const char *system_package_name) {
    char command[MAX_COMMAND_LENGTH];

    switch (current_backend) {
        case BACKEND_PACMAN:
            snprintf(command, sizeof(command), "sudo pacman -R %s --noconfirm", system_package_name);
            break;
        case BACKEND_APT:
            snprintf(command, sizeof(command), "sudo apt remove %s -y", system_package_name);
            break;
        case BACKEND_YUM:
            snprintf(command, sizeof(command), "sudo yum remove %s -y", system_package_name);
            break;
        case BACKEND_DNF:
            snprintf(command, sizeof(command), "sudo dnf remove %s -y", system_package_name);
            break;
        case BACKEND_ZYPPER:
            snprintf(command, sizeof(command), "sudo zypper remove %s -y", system_package_name);
            break;
        case BACKEND_APK:
            snprintf(command, sizeof(command), "sudo apk del %s", system_package_name);
            break;
        default:
            print_error("Unsupported backend for system removal");
            return -1;
    }

    printf("Executing: %s\n", command);
    return system(command);
}

int pkg_system_search(const char *query) {
    char command[MAX_COMMAND_LENGTH];

    switch (current_backend) {
        case BACKEND_PACMAN:
            snprintf(command, sizeof(command), "pacman -Ss %s", query);
            break;
        case BACKEND_APT:
            snprintf(command, sizeof(command), "apt search %s", query);
            break;
        case BACKEND_YUM:
            snprintf(command, sizeof(command), "yum search %s", query);
            break;
        case BACKEND_DNF:
            snprintf(command, sizeof(command), "dnf search %s", query);
            break;
        case BACKEND_ZYPPER:
            snprintf(command, sizeof(command), "zypper search %s", query);
            break;
        case BACKEND_APK:
            snprintf(command, sizeof(command), "apk search %s", query);
            break;
        default:
            print_error("Unsupported backend for system search");
            return -1;
    }

    printf("Executing: %s\n", command);
    return system(command);
}

int pkg_system_list_installed(void) {
    char command[MAX_COMMAND_LENGTH];

    switch (current_backend) {
        case BACKEND_PACMAN:
            snprintf(command, sizeof(command), "pacman -Q");
            break;
        case BACKEND_APT:
            snprintf(command, sizeof(command), "apt list --installed");
            break;
        case BACKEND_YUM:
            snprintf(command, sizeof(command), "yum list installed");
            break;
        case BACKEND_DNF:
            snprintf(command, sizeof(command), "dnf list installed");
            break;
        case BACKEND_ZYPPER:
            snprintf(command, sizeof(command), "zypper search -i");
            break;
        case BACKEND_APK:
            snprintf(command, sizeof(command), "apk list -I");
            break;
        default:
            print_error("Unsupported backend for system list");
            return -1;
    }

    printf("Executing: %s\n", command);
    return system(command);
}

int pkg_system_info(const char *package_name) {
    char command[MAX_COMMAND_LENGTH];

    switch (current_backend) {
        case BACKEND_PACMAN:
            snprintf(command, sizeof(command), "pacman -Qi %s", package_name);
            break;
        case BACKEND_APT:
            snprintf(command, sizeof(command), "apt show %s", package_name);
            break;
        case BACKEND_YUM:
            snprintf(command, sizeof(command), "yum info %s", package_name);
            break;
        case BACKEND_DNF:
            snprintf(command, sizeof(command), "dnf info %s", package_name);
            break;
        case BACKEND_ZYPPER:
            snprintf(command, sizeof(command), "zypper info %s", package_name);
            break;
        case BACKEND_APK:
            snprintf(command, sizeof(command), "apk info %s", package_name);
            break;
        default:
            print_error("Unsupported backend for system info");
            return -1;
    }

    printf("Executing: %s\n", command);
    return system(command);
}

int pkg_system_update(void) {
    char command[MAX_COMMAND_LENGTH];

    switch (current_backend) {
        case BACKEND_PACMAN:
            snprintf(command, sizeof(command), "sudo pacman -Syu --noconfirm");
            break;
        case BACKEND_APT:
            snprintf(command, sizeof(command), "sudo apt update && sudo apt upgrade -y");
            break;
        case BACKEND_YUM:
            snprintf(command, sizeof(command), "sudo yum update -y");
            break;
        case BACKEND_DNF:
            snprintf(command, sizeof(command), "sudo dnf update -y");
            break;
        case BACKEND_ZYPPER:
            snprintf(command, sizeof(command), "sudo zypper update -y");
            break;
        case BACKEND_APK:
            snprintf(command, sizeof(command), "sudo apk update && sudo apk upgrade");
            break;
        default:
            print_error("Unsupported backend for system update");
            return -1;
    }

    printf("Executing: %s\n", command);
    return system(command);
}

// Detect Linux distribution and return appropriate backend
PackageManagerBackend pkg_detect_distribution_backend(void) {
    FILE *fp;
    char line[256];

    // Check /etc/os-release (most modern distributions)
    fp = fopen("/etc/os-release", "r");
    if (fp != NULL) {
        while (fgets(line, sizeof(line), fp)) {
            // Remove trailing newline
            line[strcspn(line, "\n")] = 0;

            // Check for distribution identifiers
            if (strstr(line, "ID=arch") || strstr(line, "ID=\"arch\"") || strstr(line, "ID='arch'")) {
                fclose(fp);
                return BACKEND_PACMAN;
            } else if (strstr(line, "ID=ubuntu") || strstr(line, "ID=debian") ||
                       strstr(line, "ID=\"ubuntu\"") || strstr(line, "ID=\"debian\"") ||
                       strstr(line, "ID='ubuntu'") || strstr(line, "ID='debian'")) {
                fclose(fp);
                return BACKEND_APT;
            } else if (strstr(line, "ID=fedora") || strstr(line, "ID=\"fedora\"") || strstr(line, "ID='fedora'")) {
                fclose(fp);
                return BACKEND_DNF;
            } else if (strstr(line, "ID=opensuse") || strstr(line, "ID=sles") ||
                       strstr(line, "ID=\"opensuse\"") || strstr(line, "ID=\"sles\"") ||
                       strstr(line, "ID='opensuse'") || strstr(line, "ID='sles'")) {
                fclose(fp);
                return BACKEND_ZYPPER;
            } else if (strstr(line, "ID=alpine") || strstr(line, "ID=\"alpine\"") || strstr(line, "ID='alpine'")) {
                fclose(fp);
                return BACKEND_APK;
            } else if (strstr(line, "ID=centos") || strstr(line, "ID=rhel") ||
                       strstr(line, "ID=\"centos\"") || strstr(line, "ID=\"rhel\"") ||
                       strstr(line, "ID='centos'") || strstr(line, "ID='rhel'")) {
                fclose(fp);
                return BACKEND_YUM;
            }
        }
        fclose(fp);
    }

    // Fallback: Check /etc/redhat-release (older RHEL/CentOS)
    fp = fopen("/etc/redhat-release", "r");
    if (fp != NULL) {
        if (fgets(line, sizeof(line), fp)) {
            if (strstr(line, "Fedora")) {
                fclose(fp);
                return BACKEND_DNF;
            } else if (strstr(line, "CentOS") || strstr(line, "Red Hat") || strstr(line, "RHEL")) {
                fclose(fp);
                return BACKEND_YUM;
            }
        }
        fclose(fp);
    }

    // Fallback: Check /etc/debian_version (Debian/Ubuntu)
    fp = fopen("/etc/debian_version", "r");
    if (fp != NULL) {
        fclose(fp);
        return BACKEND_APT;
    }

    // Fallback: Check /etc/alpine-release (Alpine)
    fp = fopen("/etc/alpine-release", "r");
    if (fp != NULL) {
        fclose(fp);
        return BACKEND_APK;
    }

    // Default to custom if detection fails
    return BACKEND_CUSTOM;
}

// Get distribution name for display
char* pkg_get_distribution_name(void) {
    static char dist_name[64] = "Unknown";
    FILE *fp;
    char line[256];

    // Check /etc/os-release
    fp = fopen("/etc/os-release", "r");
    if (fp != NULL) {
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\n")] = 0;

            if (strstr(line, "PRETTY_NAME=")) {
                // Extract the pretty name
                char *start = strchr(line, '"');
                if (start) {
                    start++;
                    char *end = strchr(start, '"');
                    if (end) {
                        *end = '\0';
                        strncpy(dist_name, start, sizeof(dist_name) - 1);
                        dist_name[sizeof(dist_name) - 1] = '\0';
                        fclose(fp);
                        return dist_name;
                    }
                }
            }
        }
        fclose(fp);
    }

    // Fallback: Check /etc/redhat-release
    fp = fopen("/etc/redhat-release", "r");
    if (fp != NULL) {
        if (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\n")] = 0;
            strncpy(dist_name, line, sizeof(dist_name) - 1);
            dist_name[sizeof(dist_name) - 1] = '\0';
            fclose(fp);
            return dist_name;
        }
        fclose(fp);
    }

    return dist_name;
}

// Configuration functions for saving/loading backend preference
#define CONFIG_FILE_PATH ".myshell_config"

// Save backend preference to config file
int pkg_save_backend_config(PackageManagerBackend backend) {
    char config_path[MAX_PATH_LENGTH];
    snprintf(config_path, sizeof(config_path), "%s/%s", getenv("HOME"), CONFIG_FILE_PATH);

    FILE *fp = fopen(config_path, "w");
    if (fp == NULL) {
        return -1;
    }

    fprintf(fp, "backend=%d\n", backend);
    fclose(fp);
    return 0;
}

// Load backend preference from config file
PackageManagerBackend pkg_load_backend_config(void) {
    char config_path[MAX_PATH_LENGTH];
    snprintf(config_path, sizeof(config_path), "%s/%s", getenv("HOME"), CONFIG_FILE_PATH);

    FILE *fp = fopen(config_path, "r");
    if (fp == NULL) {
        return BACKEND_CUSTOM; // No config file found
    }

    char line[256];
    PackageManagerBackend backend = BACKEND_CUSTOM;

    while (fgets(line, sizeof(line), fp)) {
        // Remove trailing newline
        line[strcspn(line, "\n")] = 0;

        // Parse backend setting
        if (strncmp(line, "backend=", 8) == 0) {
            int backend_value = atoi(line + 8);
            if (backend_value >= BACKEND_CUSTOM && backend_value <= BACKEND_APK) {
                backend = (PackageManagerBackend)backend_value;
            }
            break;
        }
    }

    fclose(fp);
    return backend;
}

// Free backend list memory
void pkg_free_backends(BackendInfo *backends, int count) {
    if (backends) {
        free(backends);
    }
}
