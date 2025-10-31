# PowerShell Script to Diagnose Build Environment
# Script nay se tim kiem va hien thi duong dan den cac cong cu build can thiet.

# --- Functions ---
function Get-VSWherePath {
    $vswherePaths = @(
        (Join-Path $env:ProgramFiles "(x86)\Microsoft Visual Studio\Installer\vswhere.exe"),
        (Join-Path $env:ProgramFiles "\Microsoft Visual Studio\Installer\vswhere.exe")
    )

    foreach ($path in $vswherePaths) {
        if (Test-Path $path) {
            return $path
        }
    }
    return $null
}

function Write-Header($Title) {
    Write-Host "================================================================" -ForegroundColor Green
    Write-Host "  $Title" -ForegroundColor Green
    Write-Host "================================================================" -ForegroundColor Green
}

function Write-Result($Name, $Path) {
    Write-Host "  $Name`: " -NoNewline
    if ($Path) {
        Write-Host $Path -ForegroundColor Cyan
    } else {
        Write-Host "KHONG TIM THAY" -ForegroundColor Red
    }
}

# --- Main Script ---
Clear-Host
Write-Header "KIEM TRA MOI TRUONG BUILD DRIVER"
Write-Host "Vui long copy TOAN BO ket qua ben duoi va gui lai cho toi."
Write-Host ""

# 1. Tim Visual Studio
$vswhere = Get-VSWherePath
$vsPath = $null
if ($vswhere) {
    try {
        $vsPath = & $vswhere -latest -property installationPath -requires Microsoft.VisualStudio.Workload.NativeDesktop -errorAction Stop
    } catch {
        # Catch error if workload is not found
    }
}
Write-Result "Duong dan Visual Studio (voi C++ workload)" $vsPath

# 2. Tim MSBuild.exe
$msbuildPath = $null
if ($vswhere) {
    try {
        $msbuildPath = & $vswhere -latest -property 'catalog_productLineVersion' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' -errorAction Stop | Select-Object -First 1
    } catch {}
}
Write-Result "Duong dan MSBuild" $msbuildPath


# 3. Tim Windows Driver Kit (WDK)
$wdkPath = $null
# Primary method: Registry
try {
    $wdkPath = (Get-ItemProperty -Path "HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots" -Name "KitsRoot10" -ErrorAction Stop).KitsRoot10
} catch {
    # Fallback method: Check common directories
    $commonWdkPaths = @(
        "C:\Program Files (x86)\Windows Kits\10",
        "D:\Program Files (x86)\Windows Kits\10"
    )
    foreach ($path in $commonWdkPaths) {
        if (Test-Path (Join-Path $path "Include\10.0.*")) {
            $wdkPath = $path
            break
        }
    }
}
Write-Result "Duong dan Windows Driver Kit (WDK)" $wdkPath
Write-Host ""
Write-Host "--- KET THUC KIEM TRA ---" -ForegroundColor Green
Write-Host "Hay copy tat ca noi dung o tren (tu dong 'KIEM TRA...' dau tien)."