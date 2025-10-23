#!/bin/bash

# Test script for package manager functionality

echo "=== Testing Package Manager ==="

cd build

# Test 1: Initialize package manager
echo "1. Initializing package manager..."
echo -e "pkg init\nexit" | ./myshell

# Test 2: List available backends
echo "2. Listing available backends..."
echo -e "pkg backend-list\nexit" | ./myshell

# Test 3: List packages
echo "3. Listing packages..."
echo -e "pkg list\nexit" | ./myshell

# Test 4: Search for vim
echo "4. Searching for vim..."
echo -e "pkg search vim\nexit" | ./myshell

# Test 5: Show vim info
echo "5. Getting vim info..."
echo -e "pkg info vim\nexit" | ./myshell

# Test 6: Search for nano
echo "6. Searching for nano..."
echo -e "pkg search nano\nexit" | ./myshell

# Test 7: Show nano info
echo "7. Getting nano info..."
echo -e "pkg info nano\nexit" | ./myshell

echo "=== Test Complete ==="
