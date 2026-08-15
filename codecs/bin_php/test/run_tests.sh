#!/bin/sh

set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

php "$test_dir/test_buf.php"
php "$test_dir/test_flater.php"
php "$test_dir/test_codec_conversion.php"
php "$test_dir/test_allitems.php"
