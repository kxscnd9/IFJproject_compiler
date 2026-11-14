#!/usr/bin/env bash

# ai generated parser script, along with this i used manual edgecase controls

set -u
set -o pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)" || exit 1
project_dir="$(cd -- "$script_dir/.." && pwd)" || exit 1

compiler="${CC:-gcc}"
standard="${CSTD:-c23}"
mode="${1:-all}"

case "$mode" in
    all|valid) ;;
    *)
        printf 'Usage: bash %s [all|valid]\n' "$0" >&2
        exit 2
        ;;
esac

for tool in "$compiler" timeout; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Required tool not found: %s\n' "$tool" >&2
        exit 1
    fi
done

temp_dir="$(mktemp -d)" || exit 1
trap 'rm -rf -- "$temp_dir"' EXIT

binary="$temp_dir/parser_test"
source_file="$temp_dir/input.ifj"
stdout_file="$temp_dir/stdout"
stderr_file="$temp_dir/stderr"

extra_flags=()
if [[ "${SANITIZE:-0}" == 1 ]]; then
    extra_flags=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

printf 'Building complete parser tester...\n'

if ! "$compiler" \
    "-std=$standard" \
    -Wall -Wextra -g \
    "${extra_flags[@]}" \
    "$project_dir/tests/parser_tester.c" \
    "$project_dir/parser/parser.c" \
    "$project_dir/parser/expression.c" \
    "$project_dir/parser/ast/ast.c" \
    "$project_dir/compiler/scanner.c" \
    "$project_dir/symtable/symtable.c" \
    "$project_dir/symtable/scope_table.c" \
    -lm -o "$binary"
then
    printf 'Build failed; no tests were run.\n' >&2
    exit 1
fi

passed=0
failed=0

# Arguments: label, expected exit code, source, required complete output lines.
check()
{
    local label="$1"
    local expected="$2"
    local source="$3"
    shift 3

    local status
    local ok=1
    local line

    printf '%s' "$source" >"$source_file"

    if timeout "${TEST_TIMEOUT:-5}s" "$binary" \
        <"$source_file" >"$stdout_file" 2>"$stderr_file"
    then
        status=0
    else
        status=$?
    fi

    if [[ "$status" -ne "$expected" ]]; then
        ok=0
    fi

    if [[ "$expected" -eq 0 ]]; then
        grep -Fqx -- 'result: 0' "$stdout_file" || ok=0
        grep -Fqx -- 'ast: valid' "$stdout_file" || ok=0
    fi

    # The scanner can exit directly with code 1 or 2, so error tests
    # do not require the tester to have printed a "result" line.
    for line in "$@"; do
        grep -Fqx -- "$line" "$stdout_file" || ok=0
    done

    if [[ "$ok" -eq 1 ]]; then
        printf 'PASS: %s\n' "$label"
        passed=$((passed + 1))
    else
        printf '\nFAIL: %s\n' "$label"
        printf 'Exit code: %s; expected: %s\n' "$status" "$expected"
        if [[ "$status" -eq 124 ]]; then
            printf 'The test exceeded its time limit.\n'
        fi
        printf '%s\n' '--- source ---'
        cat "$source_file"
        printf '\n%s\n' '--- stdout ---'
        cat "$stdout_file"
        printf '%s\n' '--- stderr ---'
        cat "$stderr_file"
        if [[ "$#" -gt 0 ]]; then
            printf '%s\n' '--- required output lines ---'
            printf '%s\n' "$@"
        fi
        printf '\n'
        failed=$((failed + 1))
    fi
}

# Wrap helper functions in a complete program with one valid entry point.
good()
{
    local label="$1"
    local body="$2"
    shift 2

    check "$label" 0 \
        $'import ifj26.*\n'"$body"$'\n@main def entry(): Unit = ()\n' \
        "$@"
}

bad()
{
    local label="$1"
    local body="$2"

    check "$label" 2 \
        $'import ifj26.*\n'"$body"$'\n@main def entry(): Unit = ()\n'
}

printf '\n=== VALID PROGRAMS ===\n'

check 'minimal program' 0 \
    $'import ifj26.*\n@main def entry(): Unit = ()\n' \
    'functions: 1' \
    'function: entry main=1 params=0 body=value'

check 'EOF without final newline' 0 \
    $'import ifj26.*\n@main def entry(): Unit = ()' \
    'functions: 1'

check 'blank lines and comments before prologue' 0 \
    $'\n// heading\n/* comment */\nimport ifj26.*\n@main def entry(): Unit = ()\n'

check 'spaces between prologue tokens' 0 \
    $'import  ifj26 . *\n@main def entry(): Unit = ()\n'

check 'main annotation on separate line' 0 \
    $'import ifj26.*\n@main\ndef entry(): Unit = ()\n' \
    'function: entry main=1 params=0 body=value'

check 'comments between annotation and definition' 0 \
    $'import ifj26.*\n@main\n// entry point\n\ndef entry(): Unit = ()\n'

good 'explicit return type' \
    'def f(): Int = 42' \
    'functions: 2'

good 'inferred return type' \
    'def f() = 42'

good 'parameter reference' \
    'def identity(x: Int): Int = x' \
    'function: identity main=0 params=1 body=value'

good 'all basic parameter types' \
    'def f(i: Int, d: Double, s: String, u: Unit): Unit = ()' \
    'function: f main=0 params=4 body=value'

good 'arithmetic and parentheses' \
    'def f(): Int = (1 + 2) * 3 - 8 / 2'

good 'expression beginning with identifier' \
    'def f(x: Int): Int = x + 2 * 3'

good 'unary minus inside logical line' \
    'def f(x: Int): Int = -(x + 1)'

good 'double literal' \
    'def f(): Double = 1.25'

good 'empty string' \
    'def f(): String = ""'

good 'escaped string' \
    'def f(): String = "a\nb\t\"c\\d"'

good 'multiline string literal' \
    $'def f(): String = """first\nsecond\nthird"""'

good 'multiline parenthesized expression' \
    $'def f(): Int = (1 +\n  2 *\n     3)'

good 'multiline parameters with trailing comma' \
    $'def f(\n  x: Int,\n  y: Int,\n  ): Int = x + y'

good 'parameter type on another physical line' \
    $'def f(x:\n  Int): Int = x'

good 'forward call' \
    $'def f(): Int = g(1)\ndef g(x: Int): Int = x' \
    'calls: 1' 'builtin-calls: 0' 'functions: 3'

good 'recursive call' \
    'def f(x: Int): Int = f(x)' \
    'calls: 1' 'builtin-calls: 0'

good 'mutual recursion' \
    $'def f(x: Int): Int = g(x)\ndef g(x: Int): Int = f(x)' \
    'calls: 2' 'builtin-calls: 0'

good 'builtin call' \
    'def f(): Unit = print("hello")' \
    'calls: 1' 'builtin-calls: 1'

good 'negative numeric argument' \
    $'def id(x: Int): Int = x\ndef f(): Int = id(-1)'

good 'unit argument' \
    $'def id(x: Unit): Unit = x\ndef f(): Unit = id(())'

good 'multiline arguments and trailing comma' \
    $'def id(x: Int): Int = x\ndef f(): Int = id(\n  1,\n  )'

good 'comment after trailing comma' \
    $'def id(x: Int): Int = x\ndef f(): Int = id(1, // argument\n  )'

good 'simple block' \
    $'def f(): Int =\n  42' \
    'blocks: 1' 'statements: 1'

good 'one-space block indent' \
    $'def f(): Int =\n 1'

good 'five-space block indent' \
    $'def f(): Int =\n     1'

good 'declarations and assignment' \
    $'def f(): Int =\n  val a: Int = 1\n  var b = a + 1\n  b = b + 1\n  b' \
    'definitions: 2' 'assignments: 1' 'statements: 4'

good 'semicolon separators' \
    $'def f(): Int =\n  var x = 1; x = 2; x' \
    'statements: 3' 'assignments: 1'

good 'blank and comment-only lines in block' \
    $'def f(): Int =\n  val x = 1\n\n// comment at column zero\n       // indented comment\n  x'

good 'return with value' \
    $'def f(): Int =\n  return 1' \
    'returns: 1'

good 'return without value' \
    $'def f(): Unit =\n  return' \
    'returns: 1'

good 'return call' \
    $'def f(): Int =\n  return readInt()' \
    'returns: 1' 'builtin-calls: 1'

good 'call initializer and assignment' \
    $'def f(): Int =\n  var x = readInt()\n  x = readInt()\n  x' \
    'definitions: 1' 'assignments: 1' 'builtin-calls: 2'

good 'if with returning branches' \
    $'def f(x: Int): Int =\n  if x < 0 then\n    return 0\n  else\n    return x' \
    'ifs: 1' 'blocks: 3' 'returns: 2'

good 'statement after if' \
    $'def f(x: Int): Int =\n  var y = 0\n  if x == 0 then\n    y = 1\n  else\n    y = 2\n  y' \
    'ifs: 1' 'assignments: 2' 'statements: 5'

good 'while and following statement' \
    $'def f(): Int =\n  var x = 0\n  while x < 3 do\n    x = x + 1\n  x' \
    'whiles: 1' 'blocks: 2' 'statements: 4'

good 'if inside while' \
    $'def f(): Int =\n  var x = 0\n  while x < 3 do\n    if x == 0 then\n      x = 1\n    else\n      x = x + 1\n  x' \
    'whiles: 1' 'ifs: 1' 'blocks: 4'

good 'while inside if' \
    $'def f(): Unit =\n  var x = 0\n  if x == 0 then\n    while x < 2 do\n      x = x + 1\n  else\n    ()' \
    'whiles: 1' 'ifs: 1' 'blocks: 4'

good 'nested if and matching else branches' \
    $'def f(x: Int): Int =\n  if x < 0 then\n    if x < -10 then\n      return 1\n    else\n      return 2\n  else\n    return 3' \
    'ifs: 2' 'returns: 3' 'blocks: 5'

good 'independent declarations in sibling branches' \
    $'def f(): Unit =\n  if 1 < 2 then\n    val x = 1\n    print(x)\n  else\n    val x = 2\n    print(x)' \
    'definitions: 2' 'builtin-calls: 2'

good 'shadowing outer variable' \
    $'def f(): Int =\n  val x = 1\n  if x == 1 then\n    val x = 2\n    print(x)\n  else\n    print(x)\n  x' \
    'definitions: 2'

good 'shadow initializer refers to outer declaration' \
    $'def f(): Unit =\n  val x = 1\n  if x == 1 then\n    val x = x + 1\n    print(x)\n  else\n    ()'

good 'nonuniform increments between nested block levels' \
    $'def f(): Unit =\n   if 1 < 2 then\n        ()\n   else\n     ()' \
    'blocks: 3'

check 'EOF directly after last block statement' 0 \
    $'import ifj26.*\n@main def entry(): Unit =\n  ()' \
    'blocks: 1' 'statements: 1'

# Optional integration stress: this also exercises symbol-table growth.
if [[ "${STRESS:-0}" == 1 ]]; then
    many_functions=''
    for ((i = 0; i < 150; ++i)); do
        many_functions+="def f${i}(): Int = ${i}"$'\n'
    done
    good '150 functions / global symbol-table growth' "$many_functions" \
        'functions: 151'

    many_variables=$'def f(): Int =\n'
    for ((i = 0; i < 150; ++i)); do
        many_variables+="  val x${i} = ${i}"$'\n'
    done
    many_variables+='  x149'
    good '150 declarations / local symbol-table growth' "$many_variables" \
        'definitions: 150' 'statements: 151'
fi

if [[ "$mode" == all ]]; then
    printf '\n=== INVALID SYNTAX ===\n'

    check 'empty input' 2 ''
    check 'missing prologue' 2 \
        $'@main def entry(): Unit = ()\n'
    check 'wrong import name' 2 \
        $'import wrong.*\n@main def entry(): Unit = ()\n'
    check 'repeated prologue' 2 \
        $'import ifj26.*\nimport ifj26.*\n@main def entry(): Unit = ()\n'

    bad 'indented function definition' \
        '  def f(): Int = 1'

    bad 'indented annotation' \
        $'  @main\ndef f(): Unit = ()'

    bad 'space inside annotation' \
        '@ main def f(): Unit = ()'

    bad 'missing parameter type' \
        'def f(x): Int = 1'

    bad 'missing assignment before function body' \
        'def f(): Int 1'

    bad 'empty function body' \
        'def f(): Int ='

    bad 'unindented block body' \
        $'def f(): Int =\n1'

    bad 'unexpected deeper indentation' \
        $'def f(): Int =\n  val x = 1\n    x'

    bad 'dedent to nonexistent outer level' \
        $'def f(): Unit =\n  while 1 < 2 do\n      ()\n    ()'

    bad 'operator at logical line start' \
        $'def f(): Int =\n  -1'

    bad 'unfinished expression across logical lines' \
        $'def f(): Int =\n  1 +\n  2'

    bad 'parenthesis continuation without increased indent' \
        $'def f(): Int = (1 +\n2)'

    bad 'missing closing parenthesis' \
        'def f(): Int = (1 + 2'

    bad 'extra closing parenthesis' \
        'def f(): Int = 1)'

    bad 'adjacent operands' \
        'def f(): Int = 1 2'

    bad 'parameter trailing comma without newline' \
        'def f(x: Int,): Int = x'

    bad 'argument trailing comma without newline' \
        'def f(): Unit = print(1,)'

    bad 'double comma in arguments' \
        'def f(): Unit = print(1,,2)'

    bad 'expression as argument without FUNEXP' \
        'def f(): Unit = print(1 + 2)'

    bad 'nested call without FUNEXP' \
        'def f(): Unit = print(readInt())'

    bad 'call inside arithmetic without FUNEXP' \
        'def f(): Int = 1 + readInt()'

    bad 'arithmetic after call without FUNEXP' \
        'def f(): Int = readInt() + 1'

    bad 'variable without initializer' \
        $'def f(): Unit =\n  val x: Int'

    bad 'two statements without separator' \
        $'def f(): Unit =\n  val x = 1 print(x)'

    bad 'two consecutive semicolons' \
        $'def f(): Unit =\n  ();; ()'

    bad 'semicolon at start of logical line' \
        $'def f(): Unit =\n  ()\n  ; ()'

    bad 'if without then' \
        $'def f(): Unit =\n  if 1 < 2\n    ()\n  else\n    ()'

    bad 'if without mandatory else' \
        $'def f(): Unit =\n  if 1 < 2 then\n    ()'

    bad 'else at wrong indentation' \
        $'def f(): Unit =\n  if 1 < 2 then\n    ()\n   else\n    ()'

    bad 'empty then branch' \
        $'def f(): Unit =\n  if 1 < 2 then\n  else\n    ()'

    bad 'one-line if branch without extension' \
        $'def f(): Unit =\n  if 1 < 2 then ()\n  else\n    ()'

    bad 'while without do' \
        $'def f(): Unit =\n  while 1 < 2\n    ()'

    bad 'empty while body' \
        $'def f(): Unit =\n  while 1 < 2 do'

    bad 'nested function definition' \
        $'def f(): Unit =\n  def g(): Unit = ()'

    bad 'top-level variable declaration' \
        'val x = 1'

    printf '\n=== EXISTING PARSER SEMANTIC CHECKS ===\n'

    check 'undefined variable' 3 \
        $'import ifj26.*\n@main def entry(): Unit =\n  print(missing)\n'

    check 'duplicate local declaration' 4 \
        $'import ifj26.*\n@main def entry(): Unit =\n  val x = 1\n  val x = 2\n'

    check 'duplicate parameter' 4 \
        $'import ifj26.*\ndef f(x: Int, x: Int): Int = x\n'

    check 'duplicate function definition' 4 \
        $'import ifj26.*\ndef f(): Int = 1\ndef f(): Int = 2\n'

    check 'assignment to val' 7 \
        $'import ifj26.*\n@main def entry(): Unit =\n  val x = 1\n  x = 2\n'

    check 'assignment to parameter' 7 \
        $'import ifj26.*\ndef f(x: Int): Unit =\n  x = 2\n'

    check 'branch-local variable outside its scope' 3 \
        $'import ifj26.*\n@main def entry(): Unit =\n  if 1 < 2 then\n    val x = 1\n  else\n    ()\n  print(x)\n'
fi

printf '\nPassed: %d\nFailed: %d\n' "$passed" "$failed"
[[ "$failed" -eq 0 ]]