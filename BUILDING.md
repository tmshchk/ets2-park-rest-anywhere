# Building Park & Rest Anywhere 1.1.0

## Requirements

- Windows x64 and PowerShell.
- A Clang toolchain targeting x86_64-w64-windows-gnu, including MinGW-w64 headers/libraries, C++ standard library and Windows DirectX headers/import libraries. Plain clang-cl or LLVM without MinGW-w64 is not sufficient for the PowerShell scripts.
- The SDK headers and MinHook sources are bundled under vendor; no neighbouring folders or game installation are needed to build the DLL.

The scripts use clang++ from PATH by default. An explicit compiler executable is accepted with -Compiler. The development build used Clang 20.1.3 with a MinGW-w64 toolchain.

```powershell
./build.ps1
./test.ps1
```

For a compiler outside PATH:

```powershell
./build.ps1 -Compiler 'path/to/clang++.exe'
./test.ps1 -Compiler 'path/to/clang++.exe'
```

The build produces dist/park_rest_anywhere.dll and a default INI. Tests use a hidden DX11 WARP device; they do not launch the game or change an installed plugin. Test output and generated images/logs stay in dist. Existing user INI files should be retained when installing an update.

## Optional real-executable checks

The ordinary test run explicitly skips the checks that require game executables. To enable them, provide your own exact Steam Windows builds:

```powershell
./test.ps1 -Exe16233 'fixtures/1.62.3.3/eurotrucks2.exe' -Exe16232 'fixtures/1.62.3.2/eurotrucks2.exe'
```

Both files are mapped as non-executable images to check the native address profiles. They are never executed. Game executables are not included in this repository and must not be committed. These checks do not replace an in-game rest test.

## CMake alternative

CMakeLists.txt uses the same bundled SDK directory. Use a Windows x64 toolchain and configure CMAKE_C_COMPILER / CMAKE_CXX_COMPILER as needed. SCS_SDK_INCLUDE can override the bundled headers. The PowerShell workflow is the verified build path; the CMake configuration has not been separately tested in this package.

## Source map

- plugin.cpp: SDK callbacks, telemetry, configuration and rest sequence.
- native.hpp: exact-build checks, address profiles, pause, schedule and time skip.
- overlay.hpp, renderer.hpp, input_guard.hpp: in-game DX11 menu and input handling.
- planning.hpp, i18n.hpp: delivery estimates and Russian/English text.
- selftest.cpp, gpu_test.hpp: logic, profile and rendering checks.
- vendor: SCS SDK 1.17 headers and MinHook 1.3.4 source with original licenses.

## Licensing

A license for the original plugin code has not yet been selected. The bundled SCS SDK and MinHook licenses cover their respective components; they do not license the whole plugin. Select a project license before describing the project as open source.
