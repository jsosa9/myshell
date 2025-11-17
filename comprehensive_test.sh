cat > comprehensive_test.sh << EOF
# Test built-ins
pwd
echo "Testing built-in commands"
which python3

# Test pipes  
ls | head -3
echo "hello" | cat

# Test redirection
echo "test content" > test_output.txt
cat test_output.txt

# Test conditionals
pwd and echo "pwd worked"
fakecommand or echo "fakecommand failed"

# Test comments
# This is a comment
pwd # inline comment

exit
EOF

./mysh comprehensive_test.sh
