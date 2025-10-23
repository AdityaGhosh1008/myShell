#include "../../include/packagemanager.h"
#include <sqlite3.h>

// Forward declarations
void pkg_add_default_packages(sqlite3 *db);
void pkg_detect_installed_packages(sqlite3 *db);

// Detect and set backend function
void pkg_detect_and_set_backend(sqlite3 *db) {
    // First try to detect distribution and use appropriate backend
    PackageManagerBackend dist_backend = pkg_detect_distribution_backend();
    BackendInfo dist_info;

    if (pkg_get_backend_info(dist_backend, &dist_info) == 0 && dist_info.available) {
        // Use distribution-appropriate backend
        pkg_set_backend(dist_backend);
        printf("Auto-detected distribution backend: %s\n", dist_info.name);
    } else {
        // Fallback to manual detection
        BackendInfo *backends;
        int backend_count;
        if (pkg_detect_backends(&backends, &backend_count) == 0) {
            // Set the first available backend as default (prefer pacman if available)
            PackageManagerBackend default_backend = BACKEND_CUSTOM;
            for (int i = 0; i < backend_count; i++) {
                if (backends[i].backend == BACKEND_PACMAN && backends[i].available) {
                    default_backend = BACKEND_PACMAN;
                    break;
                } else if (backends[i].available && default_backend == BACKEND_CUSTOM) {
                    default_backend = backends[i].backend;
                }
            }
            pkg_set_backend(default_backend);
            pkg_free_backends(backends, backend_count);

            if (default_backend != BACKEND_CUSTOM) {
                printf("Auto-detected available backend: %s\n", default_backend == BACKEND_PACMAN ? "pacman" :
                                                               default_backend == BACKEND_APT ? "apt" :
                                                               default_backend == BACKEND_YUM ? "yum" :
                                                               default_backend == BACKEND_DNF ? "dnf" :
                                                               default_backend == BACKEND_ZYPPER ? "zypper" :
                                                               default_backend == BACKEND_APK ? "apk" : "custom");
            }
        }
    }

    // Save default backend to config
    PackageManagerBackend current = pkg_get_current_backend();
    char backend_str[16];
    snprintf(backend_str, sizeof(backend_str), "%d", current);
    pkg_db_set_config(db, "default_backend", backend_str);
}

// Initialize package manager database
int pkg_init_database(void) {
    sqlite3 *db;
    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    // Create directories if they don't exist
    mkdir("packages", 0755);
    mkdir(PACKAGE_REPO_PATH, 0755);

    // Load backend configuration from database or detect and set default
    char backend_str[16];
    if (pkg_db_get_config(db, "default_backend", backend_str, sizeof(backend_str)) == 0) {
        // Load saved backend
        PackageManagerBackend saved_backend = (PackageManagerBackend)atoi(backend_str);
        BackendInfo info;
        if (pkg_get_backend_info(saved_backend, &info) == 0 && info.available) {
            pkg_set_backend(saved_backend);
        } else {
            // Fallback to auto-detection
            pkg_detect_and_set_backend(db);
        }
    } else {
        // First time initialization - detect and set backend
        pkg_detect_and_set_backend(db);
    }

    // Add default text editor packages
    pkg_add_default_packages(db);

    // Detect installed system packages and update database
    pkg_detect_installed_packages(db);

    sqlite3_close(db);
    printf("Package manager initialized successfully.\n");
    return 0;
}

// Add default text editor packages
void pkg_add_default_packages(sqlite3 *db) {
    // Add vim package
    Package vim_pkg;
    strcpy(vim_pkg.name, "vim");
    strcpy(vim_pkg.version, "system");
    strcpy(vim_pkg.description, "Vi IMproved - a highly configurable text editor");
    vim_pkg.dependencies = safe_strdup("");
    vim_pkg.files = safe_strdup("");
    strcpy(vim_pkg.installed_path, "");
    vim_pkg.installed = 0; // Will be detected
    vim_pkg.backend = BACKEND_PACMAN; // Default to pacman
    strcpy(vim_pkg.system_name, "vim");

    pkg_db_add_package(db, &vim_pkg);

    // Add nano package
    Package nano_pkg;
    strcpy(nano_pkg.name, "nano");
    strcpy(nano_pkg.version, "system");
    strcpy(nano_pkg.description, "GNU nano - a simple text editor");
    nano_pkg.dependencies = safe_strdup("");
    nano_pkg.files = safe_strdup("");
    strcpy(nano_pkg.installed_path, "");
    nano_pkg.installed = 0; // Will be detected
    nano_pkg.backend = BACKEND_PACMAN; // Default to pacman
    strcpy(nano_pkg.system_name, "nano");

    pkg_db_add_package(db, &nano_pkg);

    if (vim_pkg.dependencies) free(vim_pkg.dependencies);
    if (nano_pkg.dependencies) free(nano_pkg.dependencies);
}

// Detect installed system packages and update database
void pkg_detect_installed_packages(sqlite3 *db) {
    // Check if vim is installed
    if (access("/usr/sbin/vim", F_OK) == 0 || access("/usr/bin/vim", F_OK) == 0) {
        Package pkg;
        if (pkg_db_get_package(db, "vim", &pkg) == 0) {
            pkg.installed = 1;
            pkg_db_update_package(db, &pkg);
        }
    }

    // Check if nano is installed
    if (access("/usr/sbin/nano", F_OK) == 0 || access("/usr/bin/nano", F_OK) == 0) {
        Package pkg;
        if (pkg_db_get_package(db, "nano", &pkg) == 0) {
            pkg.installed = 1;
            pkg_db_update_package(db, &pkg);
        }
    }
}

// Install a package
int pkg_install(const char *package_name) {
    sqlite3 *db;
    Package pkg;

    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    // Check if package exists in database
    if (pkg_db_get_package(db, package_name, &pkg) != 0) {
        print_error("Package not found in repositories");
        sqlite3_close(db);
        return -1;
    }

    // Check if already installed
    if (pkg.installed) {
        printf("Package %s is already installed.\n", package_name);
        sqlite3_close(db);
        return 0;
    }

    // Check dependencies
    if (check_dependencies(&pkg) != 0) {
        print_error("Dependency check failed");
        sqlite3_close(db);
        return -1;
    }

    // Install package files
    if (install_package_files(&pkg) != 0) {
        print_error("Package installation failed");
        sqlite3_close(db);
        return -1;
    }

    // Update database
    pkg.installed = 1;
    strcpy(pkg.installed_path, pkg_get_install_path(package_name));
    pkg_db_update_package(db, &pkg);

    printf("Package %s installed successfully.\n", package_name);
    sqlite3_close(db);
    return 0;
}

// Remove a package
int pkg_remove(const char *package_name) {
    sqlite3 *db;
    Package pkg;

    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    // Get package info
    if (pkg_db_get_package(db, package_name, &pkg) != 0) {
        print_error("Package not found");
        sqlite3_close(db);
        return -1;
    }

    // Check if installed
    if (!pkg.installed) {
        printf("Package %s is not installed.\n", package_name);
        sqlite3_close(db);
        return 0;
    }

    // Remove package files
    if (remove_package_files(&pkg) != 0) {
        print_error("Package removal failed");
        sqlite3_close(db);
        return -1;
    }

    // Update database
    pkg.installed = 0;
    strcpy(pkg.installed_path, "");
    pkg_db_update_package(db, &pkg);

    printf("Package %s removed successfully.\n", package_name);
    sqlite3_close(db);
    return 0;
}

// Update package repositories
int pkg_update(void) {
    printf("Updating package repositories...\n");

    if (repo_update_all() != 0) {
        print_error("Repository update failed");
        return -1;
    }

    printf("Repositories updated successfully.\n");
    return 0;
}

// Search for packages
int pkg_search(const char *query) {
    sqlite3 *db;
    Package *packages;
    int count;

    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    if (pkg_db_search_packages(db, query, &packages, &count) != 0) {
        sqlite3_close(db);
        return -1;
    }

    if (count == 0) {
        printf("No packages found matching: %s\n", query);
    } else {
        printf("Found %d package(s):\n", count);
        for (int i = 0; i < count; i++) {
            printf("  %s %s - %s [%s]\n",
                   packages[i].name,
                   packages[i].version,
                   packages[i].description,
                   packages[i].installed ? "installed" : "available");
        }
    }

    pkg_free_package_list(packages, count);
    sqlite3_close(db);
    return 0;
}

// List installed packages
int pkg_list_installed(void) {
    sqlite3 *db;
    Package *packages;
    int count;

    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    if (pkg_db_list_packages(db, &packages, &count) != 0) {
        sqlite3_close(db);
        return -1;
    }

    printf("Installed packages (%d):\n", count);
    for (int i = 0; i < count; i++) {
        if (packages[i].installed) {
            printf("  %s %s - %s\n",
                   packages[i].name,
                   packages[i].version,
                   packages[i].description);
        }
    }

    pkg_free_package_list(packages, count);
    sqlite3_close(db);
    return 0;
}

// Show package information
int pkg_info(const char *package_name) {
    sqlite3 *db;
    Package pkg;

    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    if (pkg_db_get_package(db, package_name, &pkg) != 0) {
        print_error("Package not found");
        sqlite3_close(db);
        return -1;
    }

    printf("Package: %s\n", pkg.name);
    printf("Version: %s\n", pkg.version);
    printf("Description: %s\n", pkg.description);
    printf("Status: %s\n", pkg.installed ? "installed" : "not installed");

    if (strlen(pkg.dependencies) > 0) {
        printf("Dependencies: %s\n", pkg.dependencies);
    }

    if (pkg.installed && strlen(pkg.installed_path) > 0) {
        printf("Install Path: %s\n", pkg.installed_path);
    }

    if (pkg.dependencies) free(pkg.dependencies);
    if (pkg.files) free(pkg.files);

    sqlite3_close(db);
    return 0;
}

// Add repository
int pkg_repo_add(const char *name, const char *url) {
    sqlite3 *db;
    sqlite3_stmt *stmt;

    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    const char *sql = "INSERT OR REPLACE INTO repositories (name, url, enabled) VALUES (?, ?, 1)";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare statement");
        sqlite3_close(db);
        return -1;
    }

    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, url, -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        print_error("Cannot add repository");
        sqlite3_close(db);
        return -1;
    }

    printf("Repository %s added successfully.\n", name);
    sqlite3_close(db);
    return 0;
}

// List repositories
int pkg_repo_list(void) {
    sqlite3 *db;
    sqlite3_stmt *stmt;

    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    const char *sql = "SELECT name, url, enabled FROM repositories ORDER BY name";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare statement");
        sqlite3_close(db);
        return -1;
    }

    printf("Configured repositories:\n");
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        printf("  %s - %s [%s]\n",
               sqlite3_column_text(stmt, 0),
               sqlite3_column_text(stmt, 1),
               sqlite3_column_int(stmt, 2) ? "enabled" : "disabled");
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return 0;
}

// Update repositories
int pkg_repo_update(void) {
    printf("Updating repositories...\n");

    if (repo_update_all() != 0) {
        print_error("Repository update failed");
        return -1;
    }

    printf("Repositories updated successfully.\n");
    return 0;
}
