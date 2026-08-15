#!/bin/bash
#
# Rebuild the tests, run them, and generate an annotated HTML coverage report.
#

set -euo pipefail

test_dir="$(cd "$(dirname "$0")" && pwd)"
build_dir="${test_dir}/build"

if ! command -v gcovr >/dev/null 2>&1; then
    echo "gcovr is required; on Fedora install it with: sudo dnf install gcovr" >&2
    exit 1
fi

rm -rf "${build_dir}" "${test_dir}/bin"
cmake -S "${test_dir}" -B "${build_dir}"
cmake --build "${build_dir}" --target coverage
