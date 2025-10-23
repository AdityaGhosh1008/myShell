#!/bin/bash

echo "=== MyShell Simple Test ==="
echo

echo "Testing basic commands:"
echo "pwd" | ./build/myshell
echo

echo "Testing echo command:"
echo "echo 'Hello World'" | ./build/myshell
echo

echo "Testing ls command:"
echo "ls" | ./build/myshell
echo

echo "Testing navigation:"
echo -e "pwd\necho 'Current dir'\nexit" | ./build/myshell
echo

echo "=== Test Complete ==="
