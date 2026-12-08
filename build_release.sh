#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

cmake --preset linux-x64-release
cmake --build --preset linux-x64-release -j"$(nproc)"
