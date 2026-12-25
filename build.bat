@echo off
setlocal
if not exist build mkdir build
if not exist release mkdir release

where cl >nul 2>nul
if %errorlevel%==0 (
    echo Building with MSVC...
    lib /nologo /def:sdk\ViceHook.def /machine:x64 /out:build\ViceHook.lib
    cl /nologo /O2 /std:c++20 /EHsc /MT /LD src\CarryDismemberedPed.cpp build\ViceHook.lib /Fe:release\CarryDismemberedPed.asi /Fo:build\ /link /IMPLIB:build\CarryDismemberedPed.lib
    goto :done
)

where x86_64-w64-mingw32-g++ >nul 2>nul
if %errorlevel%==0 (
    echo Building with MinGW-w64...
    x86_64-w64-mingw32-dlltool -d sdk\ViceHook.def -l build\libViceHook.a
    x86_64-w64-mingw32-g++ -O2 -std=c++20 -Wall -Wextra -static -shared src\CarryDismemberedPed.cpp build\libViceHook.a -o release\CarryDismemberedPed.asi
    goto :done
)

echo ERROR: Neither MSVC (cl.exe) nor MinGW-w64 (x86_64-w64-mingw32-g++) was found in PATH.
exit /b 1

:done
echo Done: release\CarryDismemberedPed.asi
