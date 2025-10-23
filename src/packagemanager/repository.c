#include "../../include/packagemanager.h"
#include <sqlite3.h>
#include <curl/curl.h>

// Download repository metadata
int repo_download_metadata(const char *url, const char *local_path) {
    // For now, create a simple package list
    // In a full implementation, this would download from the URL

    FILE *fp = fopen(local_path, "w");
    if (fp == NULL) {
        print_error("Cannot create local repository file");
        return -1;
    }

    // Create some sample packages for demonstration
    fprintf(fp, "nano:2.9.8:A simple text editor:libc\n");
    fprintf(fp, "wget:1.20.3:A network utility to retrieve files:openssl\n");
    fprintf(fp, "curl:7.68.0:A command line tool for transferring data:openssl,zlib\n");
    fprintf(fp, "git:2.25.0:A distributed version control system:zlib,openssl\n");
    fprintf(fp, "vim:8.2:A highly configurable text editor:ncurses\n");

    fclose(fp);
    return 0;
}

// Parse package list file
int repo_parse_package_list(const char *file_path) {
    FILE *fp = fopen(file_path, "r");
    if (fp == NULL) {
        print_error("Cannot open package list file");
        return -1;
    }

    sqlite3 *db;
    if (pkg_db_init(&db) != 0) {
        fclose(fp);
        return -1;
    }

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        // Remove newline
        line[strcspn(line, "\n")] = '\0';

        // Parse format: name:version:description:dependencies
        char *token = strtok(line, ":");
        if (token == NULL) continue;

        Package pkg;
        strncpy(pkg.name, token, MAX_PACKAGE_NAME - 1);

        token = strtok(NULL, ":");
        if (token == NULL) continue;
        strncpy(pkg.version, token, MAX_PACKAGE_VERSION - 1);

        token = strtok(NULL, ":");
        if (token == NULL) continue;
        strncpy(pkg.description, token, MAX_PACKAGE_DESC - 1);

        token = strtok(NULL, ":");
        if (token) {
            pkg.dependencies = safe_strdup(token);
        } else {
            pkg.dependencies = safe_strdup("");
        }

        pkg.files = safe_strdup("");
        strcpy(pkg.installed_path, "");
        pkg.installed = 0;

        // Add to database
        pkg_db_add_package(db, &pkg);

        if (pkg.dependencies) free(pkg.dependencies);
        if (pkg.files) free(pkg.files);
    }

    fclose(fp);
    sqlite3_close(db);
    return 0;
}

// Update all repositories
int repo_update_all(void) {
    sqlite3 *db;
    sqlite3_stmt *stmt;

    if (pkg_db_init(&db) != 0) {
        return -1;
    }

    const char *sql = "SELECT name, url FROM repositories WHERE enabled = 1";

    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        print_error("Cannot prepare statement");
        sqlite3_close(db);
        return -1;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *repo_name = (const char*)sqlite3_column_text(stmt, 0);
        const char *repo_url = (const char*)sqlite3_column_text(stmt, 1);

        char local_file[MAX_PATH_LENGTH];
        snprintf(local_file, sizeof(local_file), "%s/%s.list", PACKAGE_REPO_PATH, repo_name);

        printf("Updating repository: %s\n", repo_name);

        if (repo_download_metadata(repo_url, local_file) == 0) {
            repo_parse_package_list(local_file);
            remove(local_file); // Clean up temporary file
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return 0;
}
