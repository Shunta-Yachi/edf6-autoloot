$ErrorActionPreference = "Stop"

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vsPath = & $vswhere -latest -property installationPath
if (-not $vsPath) { throw "Visual Studio not found" }

$vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"
$root = $PSScriptRoot
$outDir = Join-Path $root "build"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$cmd = @"
call "$vcvars" >nul
cl /nologo /std:c++17 /O2 /W4 /EHsc /MT /LD "$root\src\EDF6AutoLoot.cpp" /Fo:"$outDir\EDF6AutoLoot.obj" /Fe:"$outDir\EDF6AutoLoot.dll" /link /DLL /IMPLIB:"$outDir\EDF6AutoLoot.lib"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /std:c++17 /O2 /W4 /EHsc /MT "$root\test\test_codecave.cpp" /Fo:"$outDir\test_codecave.obj" /Fe:"$outDir\test_codecave.exe"
if errorlevel 1 exit /b %errorlevel%
"@

$batPath = Join-Path $outDir "do_build.bat"
Set-Content -Path $batPath -Value $cmd -Encoding ASCII
& cmd.exe /c $batPath
if ($LASTEXITCODE -ne 0) { throw "Build failed with exit code $LASTEXITCODE" }

Write-Output "=== Build succeeded ==="
Write-Output "DLL: $outDir\EDF6AutoLoot.dll"
Write-Output "=== Running Unit Tests ==="
& "$outDir\test_codecave.exe"
if ($LASTEXITCODE -ne 0) { throw "Unit tests failed" }

Write-Output "=== Verifying DLL Exports ==="
$dumpbin = Get-ChildItem (Join-Path $vsPath "VC\Tools\MSVC") -Filter dumpbin.exe -Recurse | Where-Object { $_.FullName -match "Hostx64\\x64" } | Select-Object -First 1 -ExpandProperty FullName
& $dumpbin /EXPORTS "$outDir\EDF6AutoLoot.dll"
