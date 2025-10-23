#!/bin/bash

echo "=== MyShell Command Testing ==="
echo

# Test individual commands using process substitution
echo "Testing pwd:"
./build/myshell <<< "pwd"
echo

echo "Testing echo:"
./build/myshell <<< "echo 'Hello from MyShell test'"
echo

echo "Testing ls:"
./build/myshell <<< "ls"
echo

echo "Testing cd navigation:"
./build/myshell <<< $'pwd\necho "Current directory:"\ncd /tmp\necho "After cd to /tmp:"\npwd\ncd -\necho "Back to original:"\npwd\nexit'
echo

echo "Testing file operations:"
./build/myshell <<< $'echo "Creating test file"\necho "This is a test file" > test.txt\necho "Reading test file:"\ncat test.txt\nexit'
echo

# Clean up
rm -f test.txt

echo "=== Testing Complete ==="
