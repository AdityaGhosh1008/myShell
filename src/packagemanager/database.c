#include "../../include/packagemanager.h"
#include <sqlite3.h>

// Initialize SQLite database for package management
int pkg_db_init(sqlite3 **db) {
    // Create directory if it doesn't exist
    char dir_path[MAX_PATH_LENGTH];
    snprintf(dir_path, sizeof(dir_path), "%s", PACKAGE_DB_PATH);
    char *last_slash = strrchr(dir_path, '/');
    if (last_slash) {
        *last_slash = '\0';
        mkdir(dir_path, 0755);
        *last_slash = '/';
    }

    int rc = sqlite3_open(PACKAGE_DB_PATH, db);
    if (rc != SQLITE_OK) {
        print_error("Cannot open package database");
        return -1;
    }

    // Create tables if they don't exist
    const char *sql =
        "CREATE TABLE IF NOT EXISTS packages ("
        "name TEXT PRIMARY KEY,"
        "version TEXT NOT NULL,"
        "description TEXT,"
        "dependencies TEXT,"
        "files TEXT,"
        "installed_path TEXT,"
        "installed INTEGER DEFAULT 0,"
        "backend INTEGER DEFAULT 0,"
        "system_name TEXT"
        ");"
        "CREATE TABLE IF NOT EXISTS repositories ("
        "name TEXT PRIMARY KEY,"
        "url TEXT NOT NULL,"
        "enabled INTEGER DEFAULT 1"
        ");"
        "CREATE TABLE IF NOT EXISTS config ("
        "key TEXT PRIMARY KEY,"
        "value TEXT NOT NULL"
        ");";

    rc = sqlite3_exec(*db, sql, NULL, NULL, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot create database tables");
        sqlite3_close(*db);
        return -1;
    }

    return 0;
}

// Add package to database
int pkg_db_add_package(sqlite3 *db, Package *pkg) {
    sqlite3_stmt *stmt;
    const char *sql = "INSERT OR REPLACE INTO packages "
                     "(name, version, description, dependencies, files, installed_path, installed, backend, system_name) "
                     "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare statement");
        return -1;
    }

    sqlite3_bind_text(stmt, 1, pkg->name, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, pkg->version, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, pkg->description, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, pkg->dependencies ? pkg->dependencies : "", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, pkg->files ? pkg->files : "", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, pkg->installed_path, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 7, pkg->installed);
    sqlite3_bind_int(stmt, 8, pkg->backend);
    sqlite3_bind_text(stmt, 9, pkg->system_name, -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        print_error("Cannot insert package");
        return -1;
    }

    return 0;
}

// Get package from database
int pkg_db_get_package(sqlite3 *db, const char *name, Package *pkg) {
    sqlite3_stmt *stmt;
    const char *sql = "SELECT * FROM packages WHERE name = ?";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare statement");
        return -1;
    }

    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        strncpy(pkg->name, (const char*)sqlite3_column_text(stmt, 0), MAX_PACKAGE_NAME - 1);
        strncpy(pkg->version, (const char*)sqlite3_column_text(stmt, 1), MAX_PACKAGE_VERSION - 1);
        strncpy(pkg->description, (const char*)sqlite3_column_text(stmt, 2), MAX_PACKAGE_DESC - 1);

        const char *deps = (const char*)sqlite3_column_text(stmt, 3);
        if (deps) pkg->dependencies = safe_strdup(deps);
        else pkg->dependencies = safe_strdup("");

        const char *files = (const char*)sqlite3_column_text(stmt, 4);
        if (files) pkg->files = safe_strdup(files);
        else pkg->files = safe_strdup("");

        strncpy(pkg->installed_path, (const char*)sqlite3_column_text(stmt, 5), MAX_PATH_LENGTH - 1);
        pkg->installed = sqlite3_column_int(stmt, 6);
        pkg->backend = sqlite3_column_int(stmt, 7);

        const char *sys_name = (const char*)sqlite3_column_text(stmt, 8);
        if (sys_name) {
            strncpy(pkg->system_name, sys_name, MAX_PACKAGE_NAME - 1);
        } else {
            strcpy(pkg->system_name, "");
        }

        sqlite3_finalize(stmt);
        return 0;
    }

    sqlite3_finalize(stmt);
    return -1; // Package not found
}

// Update package in database
int pkg_db_update_package(sqlite3 *db, Package *pkg) {
    return pkg_db_add_package(db, pkg); // Use INSERT OR REPLACE
}

// List all packages
int pkg_db_list_packages(sqlite3 *db, Package **packages, int *count) {
    sqlite3_stmt *stmt;
    const char *sql = "SELECT name, version, description, installed FROM packages ORDER BY name";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare statement");
        return -1;
    }

    *count = 0;
    *packages = NULL;

    // Count total packages first
    int total_count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        total_count++;
    }
    sqlite3_reset(stmt);

    if (total_count == 0) {
        sqlite3_finalize(stmt);
        return 0;
    }

    // Allocate memory for packages
    *packages = safe_malloc(total_count * sizeof(Package));

    // Read packages
    int index = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && index < total_count) {
        Package *pkg = &(*packages)[index];

        strncpy(pkg->name, (const char*)sqlite3_column_text(stmt, 0), MAX_PACKAGE_NAME - 1);
        strncpy(pkg->version, (const char*)sqlite3_column_text(stmt, 1), MAX_PACKAGE_VERSION - 1);
        strncpy(pkg->description, (const char*)sqlite3_column_text(stmt, 2), MAX_PACKAGE_DESC - 1);
        pkg->installed = sqlite3_column_int(stmt, 3);

        // Set default values for other fields
        pkg->dependencies = safe_strdup("");
        pkg->files = safe_strdup("");
        strcpy(pkg->installed_path, "");

        index++;
    }

    *count = index;
    sqlite3_finalize(stmt);
    return 0;
}

// Configuration management functions
int pkg_db_set_config(sqlite3 *db, const char *key, const char *value) {
    sqlite3_stmt *stmt;
    const char *sql = "INSERT OR REPLACE INTO config (key, value) VALUES (?, ?)";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare config statement");
        return -1;
    }

    sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, value, -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        print_error("Cannot set config");
        return -1;
    }

    return 0;
}

int pkg_db_get_config(sqlite3 *db, const char *key, char *value, size_t value_size) {
    sqlite3_stmt *stmt;
    const char *sql = "SELECT value FROM config WHERE key = ?";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare config statement");
        return -1;
    }

    sqlite3_bind_text(stmt, 1, key, -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        const char *val = (const char*)sqlite3_column_text(stmt, 0);
        if (val) {
            strncpy(value, val, value_size - 1);
            value[value_size - 1] = '\0';
        } else {
            value[0] = '\0';
        }
        sqlite3_finalize(stmt);
        return 0;
    }

    sqlite3_finalize(stmt);
    value[0] = '\0';
    return -1; // Config not found
}

// Search packages
int pkg_db_search_packages(sqlite3 *db, const char *query, Package **packages, int *count) {
    sqlite3_stmt *stmt;
    char sql[512];
    snprintf(sql, sizeof(sql),
             "SELECT name, version, description, installed FROM packages "
             "WHERE name LIKE '%%%s%%' OR description LIKE '%%%s%%' ORDER BY name",
             query, query);

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare search statement");
        return -1;
    }

    *count = 0;
    *packages = NULL;

    // Count results
    int total_count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        total_count++;
    }
    sqlite3_reset(stmt);

    if (total_count == 0) {
        sqlite3_finalize(stmt);
        return 0;
    }

    // Allocate memory
    *packages = safe_malloc(total_count * sizeof(Package));

    // Read results
    int index = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && index < total_count) {
        Package *pkg = &(*packages)[index];

        strncpy(pkg->name, (const char*)sqlite3_column_text(stmt, 0), MAX_PACKAGE_NAME - 1);
        strncpy(pkg->version, (const char*)sqlite3_column_text(stmt, 1), MAX_PACKAGE_VERSION - 1);
        strncpy(pkg->description, (const char*)sqlite3_column_text(stmt, 2), MAX_PACKAGE_DESC - 1);
        pkg->installed = sqlite3_column_int(stmt, 3);

        pkg->dependencies = safe_strdup("");
        pkg->files = safe_strdup("");
        strcpy(pkg->installed_path, "");

        index++;
    }

    *count = index;
    sqlite3_finalize(stmt);
    return 0;
}
