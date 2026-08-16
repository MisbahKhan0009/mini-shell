#!/usr/bin/env bash
set -euo pipefail

SHELL_BIN=${1:-./bin/myshell}
SHELL_BIN=$(cd "$(dirname "$SHELL_BIN")" && pwd)/$(basename "$SHELL_BIN")
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT

run_shell() {
    local input=$1
    printf '%s' "$input" | "$SHELL_BIN"
}

cd "$TMP_DIR"

output=$(run_shell $'pwd\nexit\n')
grep -Fq "$TMP_DIR" <<<"$output"

a=$(mkdir -p nested)
output=$(run_shell $'cd nested\npwd\ncd ..\npwd\nexit\n')
grep -Fq "$TMP_DIR/nested" <<<"$output"
grep -Fq "$TMP_DIR" <<<"$output"

run_shell $'echo hello > out.txt\ncat < out.txt\necho world >> out.txt\nexit\n' >/dev/null
[[ "$(cat out.txt)" == $'hello\nworld' ]]

output=$(run_shell $'echo apple | grep apple\nexit\n')
grep -Fxq "apple" <<<"$output"

output=$(run_shell $'sleep 1 &\njobs\nexit\n')
grep -Eq '\[[0-9]+\] (Running|Done)' <<<"$output"

output=$(run_shell $'echo first\nhistory\nexit\n')
grep -Fq "echo first" <<<"$output"
grep -Fq "history" <<<"$output"

output=$(run_shell $'foobar123\nexit\n' 2>&1)
grep -Fq 'myshell: foobar123:' <<<"$output"

output=$(run_shell $'echo bad |\nexit\n' 2>&1)
grep -Fq 'myshell: parse error:' <<<"$output"

printf 'All shell command tests passed.\n'
