#!/usr/bin/env bash

# full ai generovany test skript
# na testovani expressionparseru jsem pouzival tento skript plus par manualnich kontrol jinych edgecases co me napadly

binary="./expression_test"

if [[ ! -x "$binary" ]]; then
    printf 'Chybi spustitelny soubor: %s\n' "$binary"
    exit 1
fi

passed=0
failed=0

check_valid()
{
    local input="$1"
    local expected_ast="$2"
    local expected_remaining="${3:-TOKEN_NEWLINE}"
    local ending="${4:-newline}"

    local output
    local status
    local expected

    if [[ "$ending" == "eof" ]]; then
        output=$(printf '%s' "$input" | "$binary")
        status=$?
    else
        output=$(printf '%s\n' "$input" | "$binary")
        status=$?
    fi

    expected=$(printf 'result: 0\nremaining: %s\nast: %s' \
        "$expected_remaining" "$expected_ast")

    if [[ "$status" -eq 0 && "$output" == "$expected" ]]; then
        printf 'PASS: %s\n' "$input"
        passed=$((passed + 1))
    else
        printf 'FAIL: %s\n' "$input"
        printf '  Exit code: %s (expected 0)\n' "$status"
        printf 'Expected:\n%s\nActual:\n%s\n' "$expected" "$output"
        failed=$((failed + 1))
    fi
}

check_invalid()
{
    local input="$1"
    local output
    local status

    output=$(printf '%s\n' "$input" | "$binary")
    status=$?

    if [[ "$status" -eq 2 ]] &&
       [[ "$output" == result:\ 2$'\n'* ]] &&
       [[ "$output" == *$'\n'ast:\ \<null\> ]]; then
        printf 'PASS: rejected [%s]\n' "$input"
        passed=$((passed + 1))
    else
        printf 'FAIL: expected syntax error for [%s]\n' "$input"
        printf '  Exit code: %s (expected 2)\n' "$status"
        printf 'Actual:\n%s\n' "$output"
        failed=$((failed + 1))
    fi
}

check_valid '0' '0'
check_valid '42' '42'
check_valid '1_000' '1000'
check_valid '1.5' 'double(1.5)'
check_valid '0.25' 'double(0.25)'
check_valid 'value' 'id(value)'
check_valid '""' '""'
check_valid '"hello"' '"hello"'
check_valid '"a\nb"' '"a\nb"'
check_valid '()' '()'

check_valid '2 + 3' '(+ 2 3)'
check_valid '8 - 3' '(- 8 3)'
check_valid '2 * 3' '(* 2 3)'
check_valid '8 / 2' '(/ 8 2)'

check_valid '2 + 3 * 4' '(+ 2 (* 3 4))'
check_valid '2 * 3 + 4' '(+ (* 2 3) 4)'
check_valid '10 - 3 - 2' '(- (- 10 3) 2)'
check_valid '20 / 5 / 2' '(/ (/ 20 5) 2)'
check_valid '20 / 5 * 2' '(* (/ 20 5) 2)'
check_valid '8 - 6 / 2 + 1' '(+ (- 8 (/ 6 2)) 1)'

check_valid '(2 + 3) * 4' '(* (+ 2 3) 4)'
check_valid '2 * (3 + 4)' '(* 2 (+ 3 4))'
check_valid '(((42)))' '42'
check_valid '(())' '()'
check_valid '(2 + 3) * (4 - 1)' '(* (+ 2 3) (- 4 1))'

check_valid '-2' '(neg 2)'
check_valid '--2' '(neg (neg 2))'
check_valid '---2' '(neg (neg (neg 2)))'
check_valid '-2 * 3' '(* (neg 2) 3)'
check_valid '2 * -3' '(* 2 (neg 3))'
check_valid '10--2' '(- 10 (neg 2))'
check_valid '-(2 + 3)' '(neg (+ 2 3))'
check_valid '2 / -(3 + 4)' '(/ 2 (neg (+ 3 4)))'
check_valid '-value' '(neg id(value))'
check_valid '-1.5' '(neg double(1.5))'

check_valid 'value + 2 * other' '(+ id(value) (* 2 id(other)))'
check_valid '1.5 + 2' '(+ double(1.5) 2)'
check_valid '"a" + "b"' '(+ "a" "b")'

check_valid '"a" + 2' '(+ "a" 2)'
check_valid '-()' '(neg ())'

check_valid '  2  +  3  ' '(+ 2 3)'
check_valid $'2\t+\t3' '(+ 2 3)'
check_valid '2 /////////// (3 + 4)' '2'

check_valid '2 + 3; 4' '(+ 2 3)' 'TOKEN_SEMICOLON'
check_valid '2 + 3' '(+ 2 3)' 'TOKEN_EOF' 'eof'

check_invalid ''
check_invalid '-'
check_invalid '2 +'
check_invalid '2 * -'
check_invalid '(-)'
check_invalid '(2 +)'

check_invalid '*2'
check_invalid '/2'
check_invalid '2 + * 3'
check_invalid '2 / / 3'
check_invalid '2 3'
check_invalid 'value other'
check_invalid '2(3)'
check_invalid '()()'

check_invalid '(2'
check_invalid '2)'
check_invalid '((2)'
check_invalid '(2))'
check_invalid ')('

check_valid '1 < 2' '(< 1 2)'
check_valid '1 <= 2' '(<= 1 2)'
check_valid '2 > 1' '(> 2 1)'
check_valid '2 >= 1' '(>= 2 1)'
check_valid '2 == 2' '(== 2 2)'
check_valid '2 != 3' '(!= 2 3)'

check_valid '1 + 2 < 3 * 4' '(< (+ 1 2) (* 3 4))'
check_valid '1 < 2 + 3' '(< 1 (+ 2 3))'
check_valid '1 + 2 == 3' '(== (+ 1 2) 3)'
check_valid '8 / 2 != 3 - 1' '(!= (/ 8 2) (- 3 1))'

check_valid '-1 < 2' '(< (neg 1) 2)'
check_valid '1 > -2' '(> 1 (neg 2))'
check_valid '-1 == -1' '(== (neg 1) (neg 1))'

check_valid '(1 < 2)' '(< 1 2)'
check_valid '((1 <= 2))' '(<= 1 2)'
check_valid '(1 + 2) >= (3 * 4)' '(>= (+ 1 2) (* 3 4))'
check_valid 'a != b' '(!= id(a) id(b))'
check_valid '1.5 < 2' '(< double(1.5) 2)'
check_valid '"abc" == "abc"' '(== "abc" "abc")'
check_valid '"abc" < "def"' '(< "abc" "def")'

check_valid '(1 < 2) == (3 < 4)' '(== (< 1 2) (< 3 4))'

check_valid '1 < 2; 3' '(< 1 2)' 'TOKEN_SEMICOLON'
check_valid '1 < 2' '(< 1 2)' 'TOKEN_EOF' 'eof'

check_invalid '< 2'
check_invalid '1 <'
check_invalid '1 =='
check_invalid '1 < > 2'
check_invalid '1 == != 2'
check_invalid '1 < * 2'

check_invalid '1 < 2 < 3'
check_invalid '1 <= 2 > 3'
check_invalid '1 == 2 == 3'
check_invalid '1 != 2 == 3'
check_invalid '1 < 2 == 3'
check_invalid '1 == 2 < 3'

check_invalid '1 < (2) < 3'

printf '\nPassed: %d\nFailed: %d\n' "$passed" "$failed"

if [[ "$failed" -ne 0 ]]; then
    exit 1
fi

exit 0
