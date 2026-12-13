#!/usr/bin/env bash
set -euo pipefail

project_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
uzebox_root=$(cd -- "${1:?Usage: build.sh /path/to/uzebox}" && pwd)

# Build the native tools from the same upstream tree as the unmodified kernel.
mkdir -p "$uzebox_root/bin"
make -C "$uzebox_root/tools/gconvert" release DEST_DIR="$uzebox_root/bin"
make -C "$uzebox_root/tools/packrom" release DEST_DIR="$uzebox_root/bin"

build_options=(
  "KERNEL_DIR=$uzebox_root/kernel"
  "UZEBIN_DIR=$uzebox_root/bin"
)
make -C "$project_root/default" "${build_options[@]}" clean
make -C "$project_root/default" "${build_options[@]}" all test test-input check-package

# Publish only the padded UZE; packrom already appended DREAMOFF.MOD.
mkdir -p "$project_root/dist"
cp "$project_root/default/UzeMOD.uze" "$project_root/dist/UzeMOD.uze"
sha256sum "$project_root/dist/UzeMOD.uze"
