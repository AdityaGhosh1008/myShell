cmake_minimum_required(VERSION 3.16)
project(myshell VERSION 1.0.0 LANGUAGES C)

# Set C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Include directories
include_directories(include)

# Source files
set(SOURCES
    src/main.c
    src/parser.c
    src/executor.c
    src/builtins.c
    src/history.c
    src/completion.c
    src/utils.c
    src/fileops/fileops.c
    src/fileops/textproc.c
    src/packagemanager/database.c
    src/packagemanager/pkg.c
    src/packagemanager/repository.c
    src/packagemanager/installer.c
    src/packagemanager/backend.c
)

# Create executable
add_executable(myshell ${SOURCES})

# Compiler flags
target_compile_options(myshell PRIVATE -Wall -Wextra -pedantic)

# Find and link required libraries
find_package(PkgConfig)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(READLINE readline)
    if(READLINE_FOUND)
        target_include_directories(myshell PRIVATE ${READLINE_INCLUDE_DIRS})
        target_link_libraries(myshell ${READLINE_LIBRARIES})
        target_compile_definitions(myshell PRIVATE USE_READLINE)
    endif()

    # Find SQLite3
    pkg_check_modules(SQLITE3 sqlite3)
    if(SQLITE3_FOUND)
        target_include_directories(myshell PRIVATE ${SQLITE3_INCLUDE_DIRS})
        target_link_libraries(myshell ${SQLITE3_LIBRARIES})
    endif()
endif()

# Installation
install(TARGETS myshell DESTINATION bin)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
