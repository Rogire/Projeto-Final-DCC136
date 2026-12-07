#!/usr/bin/env bash

set -euo pipefail

echo "==================================="
echo "Verificação de dependências GPU"
echo "==================================="

echo
echo "--- OpenCL ---"

if command -v clinfo >/dev/null 2>&1; then
    echo "clinfo encontrado."
    clinfo | head -n 20 || true
else
    echo "clinfo não encontrado."
    echo "Em Debian/Ubuntu: sudo apt install clinfo ocl-icd-opencl-dev opencl-headers"
    echo "Em Arch: sudo pacman -S opencl-headers ocl-icd clinfo"
    echo "Em Fedora: sudo dnf install opencl-headers ocl-icd-devel clinfo"
fi

echo

if ldconfig -p 2>/dev/null | grep -q "libOpenCL"; then
    echo "libOpenCL encontrada."
else
    echo "libOpenCL não encontrada. Instale o loader OpenCL, por exemplo ocl-icd-opencl-dev."
fi

echo

if [ -f /usr/include/CL/cl.h ]; then
    echo "Header OpenCL encontrado em /usr/include/CL/cl.h"
else
    echo "Header OpenCL não encontrado em /usr/include/CL/cl.h"
fi

echo
echo "--- CUDA ---"

if command -v nvidia-smi >/dev/null 2>&1; then
    echo "nvidia-smi encontrado."
    nvidia-smi || true
else
    echo "nvidia-smi não encontrado. Instale o driver NVIDIA."
fi

echo

if command -v nvcc >/dev/null 2>&1; then
    echo "nvcc encontrado."
    nvcc --version
else
    echo "nvcc não encontrado. Instale o CUDA Toolkit."
    echo "Em Debian/Ubuntu: sudo apt install nvidia-cuda-toolkit ou cuda-toolkit"
    echo "Em Arch: sudo pacman -S cuda"
    echo "Em Fedora: sudo dnf install cuda-toolkit"
fi

echo

if ldconfig -p 2>/dev/null | grep -q "libcudart"; then
    echo "libcudart encontrada."
else
    echo "libcudart não encontrada. Verifique a instalação do CUDA Toolkit."
fi

echo
echo "==================================="
echo "Verificação concluída."
echo "==================================="