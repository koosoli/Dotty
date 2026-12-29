#!/bin/sh
set -eu
# Fresh disposable ignored directory only; no installs, network or actual
# user data. On Linux choose local filesystem with O_TMPFILE support.
if [ "$#" -ne 1 ]; then echo "usage: $0 /absolute/path/to/new/disposable/build-dir" >&2; exit 2; fi
case "$1" in /*) ;; *) echo "absolute build directory required" >&2; exit 2;; esac
if [ -e "$1" ]; then echo "choose a fresh build directory" >&2; exit 2; fi
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
mkdir -m 700 -- "$1"
cd -- "$1"
cp -- "$script_dir/posix_atomic.c" "$script_dir/test_atomic_posix.py" .
case "$(uname -s)" in
 Linux) cc -std=c11 -O2 -Wall -Wextra -Werror -fPIC -shared posix_atomic.c -o libposix_atomic.so ;;
 Darwin) cc -std=c11 -O2 -Wall -Wextra -Werror -fPIC -dynamiclib posix_atomic.c -o libposix_atomic.dylib ;;
 *) echo "unsupported OS" >&2; exit 2 ;;
esac
python3 test_atomic_posix.py
