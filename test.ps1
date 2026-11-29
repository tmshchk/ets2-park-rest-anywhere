param([string] $Compiler = 'clang++', [string] $SdkInclude = (Join-Path $PSScriptRoot 'vendor/scs-sdk/include'), [string] $Exe16233, [string] $Exe16232)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'resolve-compiler.ps1')
$compiler = Resolve-ProjectCompiler $Compiler
$sdkHeaders = $SdkInclude
$testExe = Join-Path $PSScriptRoot 'dist\selftest.exe'
& (Join-Path $PSScriptRoot 'build-vendor.ps1') -Compiler $compiler
$vendorObjects = @(Get-ChildItem (Join-Path $PSScriptRoot 'dist\objects') -Filter '*.o' | ForEach-Object FullName)
& $compiler --target=x86_64-w64-windows-gnu -std=c++17 -O0 -g -DPARK_REST_ANYWHERE_TEST -Wall -Wextra -Werror -static-libgcc -static-libstdc++ "-I$sdkHeaders" (Join-Path $PSScriptRoot 'selftest.cpp') @vendorObjects -luser32 -lgdi32 -lbcrypt -ld3d11 -ldxgi -ld3dcompiler -ldxguid -o $testExe
if ($LASTEXITCODE -ne 0) { throw 'Test compilation failed' }
$fixtureArgs = @()
if ($Exe16233 -or $Exe16232) {
    if (!$Exe16233 -or !$Exe16232) { throw 'Pass both -Exe16233 and -Exe16232, or omit both.' }
    foreach ($exePath in @($Exe16233, $Exe16232)) { $fixtureArgs += (Resolve-Path -LiteralPath $exePath -ErrorAction Stop).Path }
}
Push-Location (Join-Path $PSScriptRoot 'dist')
try { & $testExe @fixtureArgs; if ($LASTEXITCODE -ne 0) { throw 'Self-test failed' } } finally { Pop-Location }
