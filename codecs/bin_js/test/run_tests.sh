#!/bin/sh

set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(CDPATH= cd -- "$test_dir/../../.." && pwd)
schema="$project_dir/codecs/bin_c/test/device_info.schema"

python3 "$project_dir/schemacheck.py" --json full "$schema" --out-path="$test_dir/"
node "$test_dir/test_codec.js"
node "$test_dir/test_allitems.js"
