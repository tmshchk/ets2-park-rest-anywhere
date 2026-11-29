param([string] $Compiler = 'clang++')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'resolve-compiler.ps1')
$compiler = Resolve-ProjectCompiler $Compiler
$outputDir = Join-Path $PSScriptRoot 'dist\objects'
New-Item -ItemType Directory -Path $outputDir -Force | Out-Null
foreach ($source in @('buffer.c','hook.c','trampoline.c','hde\hde64.c')) {
    $sourcePath = Join-Path $PSScriptRoot "vendor\minhook\src\$source"
    $objectPath = Join-Path $outputDir ([IO.Path]::GetFileNameWithoutExtension($source) + '.o')
    & $compiler --target=x86_64-w64-windows-gnu -x c -std=c11 -O2 -c $sourcePath -o $objectPath
    if ($LASTEXITCODE -ne 0) { throw "MinHook compilation failed: $source" }
}
