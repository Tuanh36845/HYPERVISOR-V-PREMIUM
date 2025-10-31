@echo off
setlocal

echo ==================================================================
echo.
echo      HYPERVISOR-V BUILD SCRIPT (UNIFIED DRIVER, v3)
echo.
echo ==================================================================
echo.

set "HYPERVISOR_PROJ=Hypervisor\Hypervisor.vcxproj"
set "MANAGER_PROJ=SpooferManager\SpooferManager.csproj"
set "OUTPUT_DIR=PhatHanh"
set "HYPERVISOR_OUTPUT_NAME=Hypervisor.sys"

rem --- Dynamically Find MSBuild ---
echo [INFO] Searching for MSBuild.exe...
set "VSWHERE_PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "MSBUILD_PATH="
set "TEMP_FILE=%TEMP%\msbuild_path.tmp"

if exist "%TEMP_FILE%" del "%TEMP_FILE%"

if not exist "%VSWHERE_PATH%" (
    echo [ERROR] vswhere.exe not found. Cannot locate Visual Studio.
    echo Please ensure Visual Studio 2017 or newer is installed.
    pause & exit /b 1
)

rem Get the path and redirect it to a temporary file
"%VSWHERE_PATH%" -latest -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" > "%TEMP_FILE%"

rem Read the path from the temporary file into the variable
set /p MSBUILD_PATH=<"%TEMP_FILE%"

rem Clean up the temporary file
if exist "%TEMP_FILE%" del "%TEMP_FILE%"

if not exist "%MSBUILD_PATH%" (
    echo [ERROR] MSBuild.exe could not be found via vswhere.
    echo Please ensure the Visual Studio "Build Tools" workload is installed.
    pause & exit /b 1
)
echo [OK] Found MSBuild at: "%MSBUILD_PATH%"
echo.

rem --- Clean up ---
echo [INFO] Cleaning up previous build artifacts...
if exist "%OUTPUT_DIR%" (
    rmdir /s /q "%OUTPUT_DIR%"
)
mkdir "%OUTPUT_DIR%"
echo.

rem --- Build a single Unified Driver ---
echo [INFO] Building the Unified Hypervisor Driver...
"%MSBUILD_PATH%" "%HYPERVISOR_PROJ%" /p:Configuration=Release /p:Platform=x64 /p:SpectreMitigation=Disabled
if %errorlevel% neq 0 (
    echo [ERROR] Hypervisor driver build failed.
    pause & exit /b 1
)
echo [OK] Hypervisor driver built successfully!
echo.

rem --- Copy driver to output directory ---
echo [INFO] Copying driver to output directory...
copy "x64\Release\%HYPERVISOR_OUTPUT_NAME%" "%OUTPUT_DIR%"
if %errorlevel% neq 0 (
    echo [ERROR] Failed to copy the driver.
    pause & exit /b 1
)
echo [OK] Driver copied successfully!
echo.


rem --- Build The Manager Application ---
echo [INFO] Building the manager application...
dotnet publish "%MANAGER_PROJ%" -c Release -r win-x64 --self-contained true /p:PublishSingleFile=true -o "%OUTPUT_DIR%"
if %errorlevel% neq 0 (
    echo [ERROR] Manager application build failed.
    pause & exit /b 1
)
echo [OK] Manager application built successfully!
echo.

echo ==================================================================
echo.
echo           BUILD COMPLETE - ARTIFACTS ARE IN THE 'PhatHanh' FOLDER
echo.
echo ==================================================================
echo.
pause
endlocal
