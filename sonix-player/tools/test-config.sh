#!/bin/sh
# What is written to the settings file; no LVGL library or device needed.
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d "${TMPDIR:-/tmp}/sonix-config-test.XXXXXX")
trap 'rm -rf "$test_dir"' EXIT
${CC:-cc} -Wall -Wextra -I. tests/config-test.c -lpthread -o "$test_dir/test"
"$test_dir/test" "$test_dir"
