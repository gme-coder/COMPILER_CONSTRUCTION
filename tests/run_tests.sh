
#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

TEMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TEMP_DIR"' EXIT

PASS=0
FAIL=0

run_test() {
    local name="$1"
    local source="$2"
    local expected="$3"
    local executable="$TEMP_DIR/$name"

    if ! ./minilang "$source" -o "$executable" \
        >"$TEMP_DIR/compiler.log" 2>&1; then
        echo "[FAIL] $name - compilation failed"
        cat "$TEMP_DIR/compiler.log"
        FAIL=$((FAIL + 1))
        return
    fi

    if ! "$executable" >"$TEMP_DIR/actual.txt"; then
        echo "[FAIL] $name - execution failed"
        FAIL=$((FAIL + 1))
        return
    fi

    if diff -u "$expected" "$TEMP_DIR/actual.txt"; then
        echo "[PASS] $name"
        PASS=$((PASS + 1))
    else
        echo "[FAIL] $name - output mismatch"
        FAIL=$((FAIL + 1))
    fi
}

expect_compile_failure() {
    local name="$1"
    local source="$2"

    if ./minilang "$source" -o "$TEMP_DIR/invalid" \
        >"$TEMP_DIR/error.log" 2>&1; then
        echo "[FAIL] $name - invalid program was accepted"
        FAIL=$((FAIL + 1))
    else
        echo "[PASS] $name - rejected correctly"
        PASS=$((PASS + 1))
    fi
}

cat > "$TEMP_DIR/expected.txt" <<'EOF'
62.5
1
1
2
3
60
EOF

run_test \
    "integer-float-integration" \
    "examples/final_integration_test.mini" \
    "$TEMP_DIR/expected.txt"

cat > "$TEMP_DIR/float-expected.txt" <<'EOF'
25.5
0.666667
12.75
EOF

cat > "$TEMP_DIR/float-input.mini" <<'EOF'
float age = 20.0;
float result = age + 5.5;
write(result);
float x = 4.0 / 2.0;
float y = x / 3.0;
write(y);
float number = 0.0;
read(number);
write(number);
EOF

# This test is handled separately because it needs standard input.
if ./minilang "$TEMP_DIR/float-input.mini" \
    -o "$TEMP_DIR/float-input" \
    >"$TEMP_DIR/compiler.log" 2>&1 &&
    printf '12.75\n' | "$TEMP_DIR/float-input" \
    >"$TEMP_DIR/float-actual.txt" &&
    diff -u "$TEMP_DIR/float-expected.txt" "$TEMP_DIR/float-actual.txt"; then
    echo "[PASS] floating-point input and arithmetic"
    PASS=$((PASS + 1))
else
    echo "[FAIL] floating-point input and arithmetic"
    cat "$TEMP_DIR/compiler.log"
    FAIL=$((FAIL + 1))
fi

cat > "$TEMP_DIR/duplicate.mini" <<'EOF'
int number = 10;
int number = 20;
write(number);
EOF

expect_compile_failure "duplicate declaration" "$TEMP_DIR/duplicate.mini"

cat > "$TEMP_DIR/undeclared.mini" <<'EOF'
int number = 10;
result = number + 5;
EOF

expect_compile_failure "undeclared variable" "$TEMP_DIR/undeclared.mini"

cat > "$TEMP_DIR/syntax.mini" <<'EOF'
int number = 10
write(number);
EOF

expect_compile_failure "syntax error" "$TEMP_DIR/syntax.mini"

cat > "$TEMP_DIR/lexical.mini" <<'EOF'
int number = 10;
@
EOF

expect_compile_failure "invalid character" "$TEMP_DIR/lexical.mini"

echo
echo "================================="
echo "TEST SUMMARY"
echo "Passed: $PASS"
echo "Failed: $FAIL"
echo "================================="

if [ "$FAIL" -gt 0 ]; then
    exit 1
fi
