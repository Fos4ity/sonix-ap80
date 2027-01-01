#!/bin/sh
# Files whose own tables are wrong, through the readers that take them, and
# ReplayGain at its loudest; no LVGL library or device needed.
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d "${TMPDIR:-/tmp}/sonix-damagedfiles-test.XXXXXX")
trap 'rm -rf "$test_dir"' EXIT
D=src/system/decode
${CC:-cc} -std=gnu11 -O1 -g -w -fsanitize=address -I. tests/damagedfiles-test.c src/system/audio/replaygain.c $D/mp4.c $D/dsd.c \
	$D/apedec.c $D/ape/apecore.c $D/alacdec.c $D/alac/alac.c -lm -lpthread -o "$test_dir/test"
"$test_dir/test" "$test_dir"
