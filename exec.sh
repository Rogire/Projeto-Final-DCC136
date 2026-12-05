#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$0")"

BUILD_DIR="build"
BUILD_ONLY=0

for arg in "$@"; do
    case "$arg" in
        --build)
            BUILD_ONLY=1
            ;;
        *)
            echo "Parâmetro desconhecido: $arg"
            echo "Uso: ./exec.sh [--build]"
            exit 1
            ;;
    esac
done

cmake -S . -B "$BUILD_DIR"
cmake --build "$BUILD_DIR" --parallel

if [ "$BUILD_ONLY" -eq 0 ]; then
    "$BUILD_DIR/bin/PROJETO_FINAL_DCC136"
fi