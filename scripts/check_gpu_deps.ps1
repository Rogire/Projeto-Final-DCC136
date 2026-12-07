#Requires -RunAsAdministrator

Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " Instalador de Dependencias - Projeto Final DCC136" -ForegroundColor Cyan
Write-Host " Windows (CUDA + OpenCL) - PowerShell" -ForegroundColor Cyan
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host ""

# Função para instalar via winget
function Install-WingetPackage {
    param(
        [string]$PackageId,
        [string]$DisplayName
    )
    
    Write-Host "Verificando $DisplayName..." -ForegroundColor Yellow
    $installed = winget list --id $PackageId --accept-source-agreements 2>$null
    
    if ($LASTEXITCODE -ne 0 -or -not $installed) {
        Write-Host "Instalando $DisplayName..." -ForegroundColor Green
        winget install --id $PackageId --silent --accept-package-agreements --accept-source-agreements
        
        if ($LASTEXITCODE -ne 0) {
            Write-Host "[ERRO] Falha ao instalar $DisplayName" -ForegroundColor Red
            return $false
        }
        Write-Host "[OK] $DisplayName instalado com sucesso!" -ForegroundColor Green
    } else {
        Write-Host "[OK] $DisplayName ja instalado." -ForegroundColor Green
    }
    return $true
}

# Verificar winget
Write-Host "[1/7] Verificando winget..." -ForegroundColor Cyan
if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
    Write-Host "[ERRO] winget nao encontrado!" -ForegroundColor Red
    Write-Host "Instale o winget: https://aka.ms/getwinget" -ForegroundColor Yellow
    Read-Host "Pressione ENTER para sair"
    exit 1
}
Write-Host "[OK] winget encontrado." -ForegroundColor Green
Write-Host ""

# Instalar Visual Studio Build Tools
Write-Host "[2/7] Instalando Visual Studio Build Tools..." -ForegroundColor Cyan
Install-WingetPackage -PackageId "Microsoft.VisualStudio.2022.BuildTools" -DisplayName "Visual Studio Build Tools"
Write-Host ""

# Instalar CMake
Write-Host "[3/7] Instalando CMake..." -ForegroundColor Cyan
Install-WingetPackage -PackageId "Kitware.CMake" -DisplayName "CMake"
Write-Host ""

# Instalar Git
Write-Host "[4/7] Instalando Git..." -ForegroundColor Cyan
Install-WingetPackage -PackageId "Git.Git" -DisplayName "Git"
Write-Host ""

# Verificar driver NVIDIA
Write-Host "[5/7] Verificando driver NVIDIA..." -ForegroundColor Cyan
if (-not (Get-Command nvidia-smi -ErrorAction SilentlyContinue)) {
    Write-Host "[ERRO] Driver NVIDIA nao encontrado!" -ForegroundColor Red
    Write-Host "Instale o driver: https://www.nvidia.com/Download/index.aspx" -ForegroundColor Yellow
    Read-Host "Pressione ENTER para sair"
    exit 1
}
Write-Host "[OK] Driver NVIDIA encontrado." -ForegroundColor Green
nvidia-smi --query-gpu=name,driver_version --format=csv,noheader
Write-Host ""

# Instalar CUDA Toolkit
Write-Host "[6/7] Instalando CUDA Toolkit..." -ForegroundColor Cyan
Install-WingetPackage -PackageId "NVIDIA.CUDA" -DisplayName "CUDA Toolkit"
Write-Host ""

# Instalar OpenCL
Write-Host "[7/7] Instalando OpenCL..." -ForegroundColor Cyan
Write-Host "[INFO] O driver NVIDIA ja inclui OpenCL runtime." -ForegroundColor Yellow

if (-not (Get-Command vcpkg -ErrorAction SilentlyContinue)) {
    Write-Host "Instalando vcpkg..." -ForegroundColor Yellow
    Install-WingetPackage -PackageId "Microsoft.Vcpkg" -DisplayName "vcpkg"
}

if (Get-Command vcpkg -ErrorAction SilentlyContinue) {
    Write-Host "Instalando OpenCL via vcpkg..." -ForegroundColor Green
    vcpkg install opencl:x64-windows
    Write-Host "[OK] OpenCL instalado via vcpkg." -ForegroundColor Green
} else {
    Write-Host "[AVISO] vcpkg nao disponivel. OpenCL headers podem ser obtidos do CUDA Toolkit." -ForegroundColor Yellow
}
Write-Host ""

Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " Instalacao concluida!" -ForegroundColor Green
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Proximos passos:" -ForegroundColor Yellow
Write-Host "1. Reinicie o terminal/computador para carregar variaveis de ambiente."
Write-Host "2. Abra o 'x64 Native Tools Command Prompt for VS 2022'."
Write-Host "3. Navegue ate a pasta do projeto."
Write-Host "4. Execute: setup_build.bat"
Write-Host ""
Write-Host "Para verificar as instalacoes:" -ForegroundColor Yellow
Write-Host "  nvidia-smi"
Write-Host "  nvcc --version"
Write-Host "  cmake --version"
Write-Host ""

Read-Host "Pressione ENTER para sair"