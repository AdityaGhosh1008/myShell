#include "../../include/packagemanager.h"

// Get installation path for a package
char* pkg_get_install_path(const char *package_name) {
    static char path[MAX_PATH_LENGTH];
    snprintf(path, sizeof(path), "packages/installed/%s", package_name);
    return path;
}

// Check package dependencies
int check_dependencies(Package *pkg) {
    if (pkg == NULL || pkg->dependencies == NULL) {
        return 0;
    }

    if (strlen(pkg->dependencies) == 0) {
        return 0; // No dependencies
    }

    // For now, just check if dependencies are "available"
    // In a full implementation, this would check if they're installed
    printf("Checking dependencies: %s\n", pkg->dependencies);

    // Simple check - assume dependencies are available
    return 0;
}

// Install package files
int install_package_files(Package *pkg) {
    if (pkg == NULL) return -1;

    // If using system package manager, delegate to system
    if (pkg->backend != BACKEND_CUSTOM) {
        if (strlen(pkg->system_name) > 0) {
            return pkg_system_install(pkg->system_name);
        } else {
            return pkg_system_install(pkg->name);
        }
    }

    // Original custom installation logic
    char *install_path = pkg_get_install_path(pkg->name);

    // Create installation directory
    char command[MAX_COMMAND_LENGTH];
    snprintf(command, sizeof(command), "mkdir -p %s", install_path);

    if (system(command) != 0) {
        print_error("Cannot create installation directory");
        return -1;
    }

    // Create a simple script file as the "package"
    char script_path[MAX_PATH_LENGTH];
    snprintf(script_path, sizeof(script_path), "%s/%s.sh", install_path, pkg->name);

    FILE *fp = fopen(script_path, "w");
    if (fp == NULL) {
        print_error("Cannot create package script");
        return -1;
    }

    fprintf(fp, "#!/bin/bash\n");
    fprintf(fp, "echo \"%s installed successfully\"\n", pkg->name);
    fprintf(fp, "echo \"Version: %s\"\n", pkg->version);
    fprintf(fp, "echo \"Description: %s\"\n", pkg->description);

    fclose(fp);

    // Make script executable
    snprintf(command, sizeof(command), "chmod +x %s", script_path);
    system(command);

    // Update package files list
    if (pkg->files) free(pkg->files);
    pkg->files = safe_malloc(strlen(script_path) + 1);
    strcpy(pkg->files, script_path);

    return 0;
}

// Remove package files
int remove_package_files(Package *pkg) {
    if (pkg == NULL) return -1;

    // If using system package manager, delegate to system
    if (pkg->backend != BACKEND_CUSTOM) {
        if (strlen(pkg->system_name) > 0) {
            return pkg_system_remove(pkg->system_name);
        } else {
            return pkg_system_remove(pkg->name);
        }
    }

    // Original custom removal logic
    char *install_path = pkg_get_install_path(pkg->name);

    // Remove installation directory
    char command[MAX_COMMAND_LENGTH];
    snprintf(command, sizeof(command), "rm -rf %s", install_path);

    if (system(command) != 0) {
        print_error("Cannot remove package files");
        return -1;
    }

    return 0;
}

// Verify package installation
int pkg_verify_installation(Package *pkg) {
    if (pkg == NULL || !pkg->installed) {
        return -1;
    }

    // Check if installation directory exists
    char *install_path = pkg_get_install_path(pkg->name);
    struct stat st;

    if (stat(install_path, &st) != 0) {
        return -1;
    }

    if (!S_ISDIR(st.st_mode)) {
        return -1;
    }

    return 0;
}

// Free package list memory
void pkg_free_package_list(Package *packages, int count) {
    if (packages == NULL) return;

    for (int i = 0; i < count; i++) {
        if (packages[i].dependencies) free(packages[i].dependencies);
        if (packages[i].files) free(packages[i].files);
    }

    free(packages);
}
