#!/usr/bin/env bash
set -euo pipefail

[ -d "/path/to/directory" ] || cmake -S . -B build

cmake --build build
./build/mooc moo.moo
