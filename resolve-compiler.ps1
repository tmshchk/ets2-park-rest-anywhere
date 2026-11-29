function Resolve-ProjectCompiler([string] $Name) {
    $command = Get-Command $Name -CommandType Application -ErrorAction SilentlyContinue
    if (!$command) { throw "Compiler not found: $Name. Put a Clang/MinGW-w64 C++ toolchain on PATH or pass -Compiler with its executable path." }
    return $command.Source
}
