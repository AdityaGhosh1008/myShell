#ifndef PACKAGEMANAGER_H
#define PACKAGEMANAGER_H

#include "../include/myshell.h"
#include <sqlite3.h>

// Package manager constants
#define PACKAGE_DB_PATH "packages/metadata.db"
#define PACKAGE_REPO_PATH "packages/repo"
#define MAX_PACKAGE_NAME 256
#define MAX_PACKAGE_VERSION 64
#define MAX_PACKAGE_DESC 1024
#define MAX_BACKEND_NAME 32

// Package manager backends
typedef enum {
    BACKEND_CUSTOM = 0,  // Original custom implementation
    BACKEND_PACMAN = 1,  // Arch Linux pacman
    BACKEND_APT = 2,     // Debian/Ubuntu apt
    BACKEND_YUM = 3,     // RHEL/CentOS yum
    BACKEND_DNF = 4,     // Fedora dnf
    BACKEND_ZYPPER = 5,  // SUSE zypper
    BACKEND_APK = 6      // Alpine apk
} PackageManagerBackend;

// Package structure
typedef struct {
    char name[MAX_PACKAGE_NAME];
    char version[MAX_PACKAGE_VERSION];
    char description[MAX_PACKAGE_DESC];
    char *dependencies; // Comma-separated list
    char *files;        // Space-separated list of installed files
    char installed_path[MAX_PATH_LENGTH];
    int installed;
    PackageManagerBackend backend; // Which backend manages this package
    char system_name[MAX_PACKAGE_NAME]; // Actual system package name if different
} Package;

// Repository structure
typedef struct {
    char name[MAX_PACKAGE_NAME];
    char url[MAX_PATH_LENGTH];
    int enabled;
} Repository;

// Backend configuration
typedef struct {
    PackageManagerBackend backend;
    char name[MAX_BACKEND_NAME];
    int available; // Whether this backend is available on the system
} BackendInfo;

// Package manager functions
int pkg_init_database(void);
int pkg_install(const char *package_name);
int pkg_remove(const char *package_name);
int pkg_update(void);
int pkg_search(const char *query);
int pkg_list_installed(void);
int pkg_info(const char *package_name);
int pkg_repo_add(const char *name, const char *url);
int pkg_repo_list(void);
int pkg_repo_update(void);

// Database functions
int pkg_db_init(sqlite3 **db);
int pkg_db_add_package(sqlite3 *db, Package *pkg);
int pkg_db_get_package(sqlite3 *db, const char *name, Package *pkg);
int pkg_db_update_package(sqlite3 *db, Package *pkg);
int pkg_db_list_packages(sqlite3 *db, Package **packages, int *count);
int pkg_db_search_packages(sqlite3 *db, const char *query, Package **packages, int *count);
int pkg_db_set_config(sqlite3 *db, const char *key, const char *value);
int pkg_db_get_config(sqlite3 *db, const char *key, char *value, size_t value_size);

// Repository functions
int repo_download_metadata(const char *url, const char *local_path);
int repo_parse_package_list(const char *file_path);
int repo_update_all(void);

// Installation functions
int install_package_files(Package *pkg);
int remove_package_files(Package *pkg);
int check_dependencies(Package *pkg);
int resolve_dependencies(char **deps, int dep_count);

// Backend management functions
int pkg_detect_backends(BackendInfo **backends, int *count);
int pkg_set_backend(PackageManagerBackend backend);
PackageManagerBackend pkg_get_current_backend(void);
int pkg_get_backend_info(PackageManagerBackend backend, BackendInfo *info);
int pkg_backend_install(const char *package_name);
int pkg_backend_remove(const char *package_name);
int pkg_backend_search(const char *query);
int pkg_backend_list_installed(void);
int pkg_backend_info(const char *package_name);
int pkg_backend_update(void);
PackageManagerBackend pkg_detect_distribution_backend(void);
char* pkg_get_distribution_name(void);

// System integration functions
int pkg_system_install(const char *system_package_name);
int pkg_system_remove(const char *system_package_name);
int pkg_system_search(const char *query);
int pkg_system_list_installed(void);
int pkg_system_info(const char *package_name);
int pkg_system_update(void);

// Configuration functions
int pkg_save_backend_config(PackageManagerBackend backend);
PackageManagerBackend pkg_load_backend_config(void);

// Utility functions
char* pkg_get_install_path(const char *package_name);
int pkg_verify_installation(Package *pkg);
void pkg_free_package_list(Package *packages, int count);
void pkg_free_backends(BackendInfo *backends, int count);

#endif // PACKAGEMANAGER_H
