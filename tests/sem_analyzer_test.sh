#!/usr/bin/env bash

set -u
set -o pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)" || exit 1
project_dir="$(cd -- "$script_dir/.." && pwd)" || exit 1
compiler="${CC:-gcc}"
binary="$script_dir/.sem_analyzer_test.bin"

trap 'rm -f -- "$binary"' EXIT

if ! "$compiler" \
    -std="${CSTD:-c23}" \
    -Wall -Wextra -Wpedantic -g \
    "$script_dir/sem_analyzer_test.c" \
    "$project_dir/sem_analyzer/sem_analyzer.c" \
    "$project_dir/parser/ast/ast.c" \
    "$project_dir/symtable/symtable.c" \
    -I"$project_dir" \
    -I"$project_dir/parser" \
    -I"$project_dir/parser/ast" \
    -I"$project_dir/symtable" \
    -o "$binary"
then
    printf '%s\n' 'Build failed; no tests were run.' >&2
    exit 1
fi

"$binary"
