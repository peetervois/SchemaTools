#!/bin/sh
set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
project_root=$(CDPATH= cd -- "$test_dir/../../.." && pwd)
python3 "$project_root/schemacheck.py" --json full "$project_root/codecs/bin_c/test/device_info.schema" --out-path "$test_dir/"
PYTHONPATH="$test_dir/../src${PYTHONPATH:+:$PYTHONPATH}" python3 "$test_dir/test_codec.py"
PYTHONPATH="$test_dir/../src${PYTHONPATH:+:$PYTHONPATH}" python3 "$test_dir/test_allitems.py"
