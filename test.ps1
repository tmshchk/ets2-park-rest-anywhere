param([string] $Compiler = 'clang++', [string] $SdkInclude = (Join-Path $PSScriptRoot 'vendor/scs-sdk/include'), [string] $AtsExe, [string] $EtsExe, [string] $Exe16233, [string] $Exe16232)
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
foreach ($file in @($AtsExe,$EtsExe,$Exe16233,$Exe16232)) {
    if (!$file) { continue }
    $gameId = if ($file -eq $AtsExe) { 'ats' } else { 'eut2' }
    $exePath = (Resolve-Path -LiteralPath $file -ErrorAction Stop).Path
    $fixtureArgs += @($gameId, $exePath, (Get-FileHash -LiteralPath $exePath).Hash.ToLowerInvariant())
}
Push-Location (Join-Path $PSScriptRoot 'dist')
try { & $testExe @fixtureArgs; if ($LASTEXITCODE -ne 0) { throw 'Self-test failed' } } finally { Pop-Location }
