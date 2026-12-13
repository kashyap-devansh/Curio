#!/bin/bash
# Curio tests: runs every test program and compares its output with the .expected file next to it.
#
#   tests/run.sh            run all tests
#   tests/run.sh --update   save the current output as the new .expected (only after checking it is right!)
#
# A test is a .cuo file, plus:
#   name.expected   what it must print (and the exit code, if it is not 0)
#   name.input      optional: what to type when the program uses take

cd "$(dirname "$0")/.." || exit 1

build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT

if ! gcc src/*.c -I include -o "$build_dir/curio" -O2 -Wall; then
    echo "BUILD FAILED"
    exit 1
fi

passed=0
failed=0
update=0
if [ "$1" = "--update" ]; then update=1; fi

for program in tests/*.cuo tests/errors/*.cuo examples/*.cuo; do
    name=${program%.cuo}
    expected=$name.expected
    input=/dev/null
    if [ -f "$name.input" ]; then input=$name.input; fi

    output=$(timeout 10 "$build_dir/curio" "$program" < "$input" 2>&1)
    code=$?
    if [ $code -ne 0 ]; then output="$output"$'\n'"[exit code $code]"; fi

    if [ $update -eq 1 ]; then
        printf '%s\n' "$output" > "$expected"
        continue
    fi

    if [ ! -f "$expected" ]; then
        echo "NEW   $program  (no .expected yet: check its output, then run tests/run.sh --update)"
        failed=$((failed + 1))
    elif [ "$output" = "$(cat "$expected")" ]; then
        passed=$((passed + 1))
    else
        echo "FAIL  $program"
        diff <(cat "$expected") <(printf '%s\n' "$output") | head -20 | sed 's/^/      /'
        failed=$((failed + 1))
    fi
done

if [ $update -eq 1 ]; then
    echo "Saved the output of every test as its .expected file."
    exit 0
fi

echo "$passed passed, $failed failed"
if [ $failed -ne 0 ]; then exit 1; fi
