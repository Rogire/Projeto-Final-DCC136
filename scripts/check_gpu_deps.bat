@echo off
setlocal enabledelayedexpansion

:: Verificar privilégios de administrador
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo [ERRO] Este script precisa ser executado como Administrador.
    echo Clique com o botao direito e selecione "Executar como administrador".
    pause
    exit /b 1
)

echo ============================================================
echo  Instalador de Dependencias - Projeto Final DCC136
echo  Windows (CUDA + OpenCL)
echo ============================================================
echo.

:: Verificar winget
echo [1/7] Verificando winget...
where winget >nul 2>&1
if %errorLevel% neq 0 (
    echo [AVISO] winget nao encontrado.
    echo Por favor, instale o winget manualmente:
    echo https://learn.microsoft.com/pt-br/windows/package-manager/winget/
    echo.
    echo Alternativa: use Chocolatey (https://chocolatey.org/install)
    pause
    exit /b 1
)
echo [OK] winget encontrado.
echo.

:: Instalar Visual Studio Build Tools
echo [2/7] Verificando Visual Studio Build Tools...
where cl >nul 2>&1
if %errorLevel% neq 0 (
    echo Instalando Visual Studio Build Tools...
    winget install --id Microsoft.VisualStudio.2022.BuildTools --silent --accept-package-agreements --accept-source-agreements
    if %errorLevel% neq 0 (
        echo [ERRO] Falha ao instalar Visual Studio Build Tools.
        echo Instale manualmente: https://visualstudio.microsoft.com/visual-cpp-build-tools/
        pause
        exit /b 1
    )
    echo [OK] Visual Studio Build Tools instalado.
    echo [IMPORTANTE] Reinicie o terminal para carregar as variaveis de ambiente.
) else (
    echo [OK] Visual Studio Build Tools ja instalado.
)
echo.

:: Instalar CMake
echo [3/7] Verificando CMake...
where cmake >nul 2>&1
if %errorLevel% neq 0 (
    echo Instalando CMake...
    winget install --id Kitware.CMake --silent --accept-package-agreements --accept-source-agreements
    if %errorLevel% neq 0 (
        echo [ERRO] Falha ao instalar CMake.
        echo Instale manualmente: https://cmake.org/download/
        pause
        exit /b 1
    )
    echo [OK] CMake instalado.
) else (
    echo [OK] CMake ja instalado.
)
echo.

:: Instalar Git
echo [4/7] Verificando Git...
where git >nul 2>&1
if %errorLevel% neq 0 (
    echo Instalando Git...
    winget install --id Git.Git --silent --accept-package-agreements --accept-source-agreements
    if %errorLevel% neq 0 (
        echo [ERRO] Falha ao instalar Git.
        echo Instale manualmente: https://git-scm.com/download/win
        pause
        exit /b 1
    )
    echo [OK] Git instalado.
) else (
    echo [OK] Git ja instalado.
)
echo.

:: Verificar driver NVIDIA
echo [5/7] Verificando driver NVIDIA...
where nvidia-smi >nul 2>&1
if %errorLevel% neq 0 (
    echo [ERRO] Driver NVIDIA nao encontrado.
    echo Instale o driver mais recente:
    echo https://www.nvidia.com/Download/index.aspx
    pause
    exit /b 1
)
echo [OK] Driver NVIDIA encontrado.
nvidia-smi --query-gpu=name,driver_version --format=csv,noheader
echo.

:: Instalar CUDA Toolkit
echo [6/7] Verificando CUDA Toolkit...
where nvcc >nul 2>&1
if %errorLevel% neq 0 (
    echo Instalando CUDA Toolkit...
    echo [INFO] Isso pode levar varios minutos...
    winget install --id NVIDIA.CUDA --silent --accept-package-agreements --accept-source-agreements
    if %errorLevel% neq 0 (
        echo [ERRO] Falha ao instalar CUDA Toolkit.
        echo Instale manualmente: https://developer.nvidia.com/cuda-downloads
        pause
        exit /b 1
    )
    echo [OK] CUDA Toolkit instalado.
    echo [IMPORTANTE] Reinicie o terminal para carregar as variaveis de ambiente.
) else (
    echo [OK] CUDA Toolkit ja instalado.
    nvcc --version
)
echo.

:: Instalar OpenCL
echo [7/7] Verificando OpenCL...
echo [INFO] O driver NVIDIA ja inclui OpenCL runtime.
echo [INFO] Para desenvolvimento, instalando OpenCL SDK via vcpkg...

:: Verificar vcpkg
where vcpkg >nul 2>&1
if %errorLevel% neq 0 (
    echo Instalando vcpkg...
    winget install --id Microsoft.Vcpkg --silent --accept-package-agreements --accept-source-agreements
    if %errorLevel% neq 0 (
        echo [AVISO] Falha ao instalar vcpkg.
        echo OpenCL headers podem ser obtidos do CUDA Toolkit.
        echo Alternativa: instale vcpkg manualmente:
        echo https://github.com/microsoft/vcpkg
    ) else (
        echo Instalando OpenCL via vcpkg...
        vcpkg install opencl:x64-windows
        echo [OK] OpenCL instalado via vcpkg.
    )
) else (
    echo Instalando OpenCL via vcpkg...
    vcpkg install opencl:x64-windows
    echo [OK] OpenCL instalado via vcpkg.
)
echo.

echo ============================================================
echo  Instalacao concluida!
echo ============================================================
echo.
echo Proximos passos:
echo 1. Reinicie o terminal/computador para carregar variaveis de ambiente.
echo 2. Abra o "x64 Native Tools Command Prompt for VS 2022".
echo 3. Navegue ate a pasta do projeto.
echo 4. Execute: setup_build.bat
echo.
echo Para verificar as instalacoes:
echo   nvidia-smi
echo   nvcc --version
echo   cmake --version
echo.
pause