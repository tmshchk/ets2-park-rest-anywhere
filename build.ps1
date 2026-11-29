param([string] $Compiler = 'clang++', [string] $SdkInclude = (Join-Path $PSScriptRoot 'vendor/scs-sdk/include'))
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'resolve-compiler.ps1')
$compiler = Resolve-ProjectCompiler $Compiler
$projectRoot = $PSScriptRoot
$sdkHeaders = $SdkInclude
$outputDir = Join-Path $projectRoot 'dist'
New-Item -ItemType Directory -Path $outputDir -Force | Out-Null
& (Join-Path $projectRoot 'build-vendor.ps1') -Compiler $compiler
$vendorObjects = @(Get-ChildItem (Join-Path $outputDir 'objects') -Filter '*.o' | ForEach-Object FullName)
& $compiler --target=x86_64-w64-windows-gnu -std=c++17 -O2 -Wall -Wextra -Werror -shared -static-libgcc -static-libstdc++ "-I$sdkHeaders" (Join-Path $projectRoot 'plugin.cpp') (Join-Path $projectRoot 'exports.def') @vendorObjects -luser32 -lgdi32 -lbcrypt -ld3d11 -ldxgi -ld3dcompiler -ldxguid -o (Join-Path $outputDir 'park_rest_anywhere.dll')
if ($LASTEXITCODE -ne 0) { throw 'DLL compilation failed' }
Copy-Item -LiteralPath (Join-Path $projectRoot 'park_rest_anywhere.ini') -Destination $outputDir -Force
