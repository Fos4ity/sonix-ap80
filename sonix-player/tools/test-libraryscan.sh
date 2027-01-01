#!/bin/sh
# The library scan over a real folder; no device, card, or ALSA runtime needed.
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d "${TMPDIR:-/tmp}/sonix-libraryscan-test.XXXXXX")
trap 'chmod -R u+rwx "$test_dir"; rm -rf "$test_dir"' EXIT
# audio.h is transitively included but this test uses no ALSA types or calls.
mkdir -p "$test_dir/include/alsa"
touch "$test_dir/include/alsa/asoundlib.h"
case $(uname -s) in
    Darwin) platform_flags='-Dst_mtim=st_mtimespec -Wl,-dead_strip -Wl,-undefined,dynamic_lookup' ;;
    *) platform_flags='-Wl,--gc-sections' ;;
esac
${CC:-cc} ${TEST_CFLAGS:-} -O1 -ffunction-sections -fdata-sections -DHOST_BUILD=1 -DLV_CONF_INCLUDE_SIMPLE=1 \
    -I"$test_dir/include" -I. -Ilvgl $platform_flags tests/libraryscan-test.c \
    src/system/db/sqlite3_impl.c src/system/library/cue.c src/system/library/discname.c src/system/decode/mp4.c -lpthread -lm -o "$test_dir/test"
"$test_dir/test" "$test_dir"
