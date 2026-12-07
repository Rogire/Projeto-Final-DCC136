#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$0")"

BUILD_ONLY=0
GPU_REQUESTED=0
GPU_BACKEND="NONE"

for arg in "$@"; do
    case "$arg" in
        --build)
            BUILD_ONLY=1
            ;;
        --GPU)
            GPU_REQUESTED=1
            ;;
        --Cuda|--cuda|--CUDA)
            if [ "$GPU_BACKEND" != "NONE" ]; then
                echo "Erro: mais de um backend GPU foi informado."
                echo "Use apenas --Cuda ou apenas --opencl."
                exit 1
            fi
            GPU_BACKEND="CUDA"
            ;;
        --opencl|--OpenCL|--OPENCL)
            if [ "$GPU_BACKEND" != "NONE" ]; then
                echo "Erro: mais de um backend GPU foi informado."
                echo "Use apenas --Cuda ou apenas --opencl."
                exit 1
            fi
            GPU_BACKEND="OPENCL"
            ;;
        *)
            echo "Parâmetro desconhecido: $arg"
            echo "Uso:"
            echo "  ./exec.sh [--build]"
            echo "  ./exec.sh [--GPU --Cuda]"
            echo "  ./exec.sh [--GPU --opencl]"
            exit 1
            ;;
    esac
done

if [ "$GPU_BACKEND" != "NONE" ]; then
    GPU_REQUESTED=1
fi

if [ "$GPU_REQUESTED" -eq 1 ] && [ "$GPU_BACKEND" = "NONE" ]; then
    echo "Erro: --GPU requer um backend: --Cuda ou --opencl."
    exit 1
fi

CMAKE_ARGS=(
    -DUSE_CUDA_FOEVAL=OFF
    -DUSE_OPENCL_FOEVAL=OFF
)

if [ "$GPU_BACKEND" = "CUDA" ]; then
    BUILD_DIR="build-cuda"
    CMAKE_ARGS+=(
        -DUSE_CUDA_FOEVAL=ON
        -DCMAKE_BUILD_TYPE=Release
    )
elif [ "$GPU_BACKEND" = "OPENCL" ]; then
    BUILD_DIR="build-opencl"
    CMAKE_ARGS+=(
        -DUSE_OPENCL_FOEVAL=ON
        -DCMAKE_BUILD_TYPE=Release
    )
else
    BUILD_DIR="build"
    CMAKE_ARGS+=(
        -DCMAKE_BUILD_TYPE="${BUILD_TYPE:-Debug}"
    )
fi

echo "Configurando build em: $BUILD_DIR"
cmake -S . -B "$BUILD_DIR" "${CMAKE_ARGS[@]}"

echo "Compilando..."
cmake --build "$BUILD_DIR" --parallel

if [ "$BUILD_ONLY" -eq 0 ]; then
    echo "Executando..."
    "$BUILD_DIR/bin/PROJETO_FINAL_DCC136"
fi