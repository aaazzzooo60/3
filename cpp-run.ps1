param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Source,
    # -NoRun: compile only. Used as the F5 preLaunchTask, so the debugger
    # launches the exe itself instead of the script running it first.
    [switch]$NoRun
)

$ErrorActionPreference = 'Stop'

# ------------------------------------------------------------
#  Purpose of this script (plain ASCII on purpose, so Windows
#  PowerShell 5.1 reads it correctly without a BOM):
#  * file includes opencv2/...  -> cl.exe (MSVC) + OpenCV 5.0.0 x64/vc16
#  * plain C++ file             -> MinGW g++ with the same flags as before
#
#  OpenCV here is built with MSVC (x64\vc16\lib\opencv_world500.lib).
#  MinGW g++ cannot link it: different C++ ABI (std::__cxx11 vs MSVC
#  std::string), which is exactly the "undefined reference to
#  cv::imread(std::__cxx11::basic_string...)" you get with g++.
# ------------------------------------------------------------

$src  = (Resolve-Path -LiteralPath $Source).Path
$dir  = Split-Path -Parent $src
$name = [System.IO.Path]::GetFileNameWithoutExtension($src)
$exe  = Join-Path $dir ($name + '.exe')

$code      = [System.IO.File]::ReadAllText($src)
$usesOpenCv = ($code -match '#include\s*[<"]opencv')

$cvRoot = 'D:\OpenCV\5.0.0\opencv\build'
$vcvars = 'D:\CodeTools\VC\Auxiliary\Build\vcvars64.bat'

if ($usesOpenCv) {
    if (-not (Test-Path -LiteralPath $vcvars)) { throw "vcvars64.bat not found: $vcvars" }
    if (-not (Test-Path -LiteralPath (Join-Path $cvRoot 'x64\vc16\lib\opencv_world500.lib'))) {
        throw "OpenCV not found under $cvRoot"
    }

    Write-Host "[MSVC] compiling $name.cpp with OpenCV 5.0.0 (vc16 x64)" -ForegroundColor Cyan

    # Import the vcvars64 environment (INCLUDE / LIB / PATH) into this
    # process so cl.exe finds the Windows SDK and the C runtime without
    # any command-line quote juggling.
    $envLines = & cmd.exe /c "call `"$vcvars`" >nul && set"
    foreach ($line in $envLines) {
        if ($line -match '^([^=]+)=(.*)$') {
            [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process')
        }
    }

    $clArgs = @(
        '/nologo', '/std:c++17', '/EHsc', '/MD',
        '/source-charset:utf-8', '/execution-charset:gbk',
        "/I$cvRoot\include",
        $src,
        "/Fe:$exe",
        '/link',
        "/LIBPATH:$cvRoot\x64\vc16\lib",
        'opencv_world500.lib'
    )

    $cl = Get-Command cl.exe -ErrorAction SilentlyContinue
    if (-not $cl) { throw "cl.exe not on PATH after vcvars64" }

    & $cl.Source @clArgs
    if ($LASTEXITCODE -ne 0) {
        Write-Host '[error] compile/link failed' -ForegroundColor Red
        exit $LASTEXITCODE
    }
}
else {
    Write-Host "[g++] compiling $name.cpp" -ForegroundColor Cyan
    & g++ '-fexec-charset=GBK' $src -o $exe
    if ($LASTEXITCODE -ne 0) {
        Write-Host '[error] compile failed' -ForegroundColor Red
        exit $LASTEXITCODE
    }
}

if ($NoRun) {
    Write-Host "[ok] $name.exe built, not running (-NoRun)" -ForegroundColor Green
    exit 0
}

# Runtime DLLs live in <cvRoot>\x64\vc16\bin, which is already on the
# machine PATH; append it anyway in case PATH gets trimmed.
$cvBin = Join-Path $cvRoot 'x64\vc16\bin'
if ((Test-Path -LiteralPath $cvBin) -and ($env:Path -notlike "*$cvBin*")) {
    $env:Path = "$cvBin;$env:Path"
}

Write-Host "[run] $name.exe" -ForegroundColor Green
Push-Location $dir
try {
    & $exe
    $rc = $LASTEXITCODE
}
finally {
    Pop-Location
}
exit $rc
