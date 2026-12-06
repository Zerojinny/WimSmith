@echo off
rem ============================================================
rem  WimSmith - build.bat (Windows)
rem  Compiles src\*.cpp into WimSmith.exe (x64) in this folder with
rem  the Visual C++ of Visual Studio (Community or Build Tools, the
rem  "Desktop development with C++" workload), found with vswhere.
rem  The C runtime is linked statically (/MT): the exe needs no
rem  runtime and runs on Windows 8.1 / 10 / 11 and in WinPE.
rem  The exe is linked in obj\ and replaces WimSmith.exe only when the
rem  build worked: a failed build keeps the last working exe.
rem  Usage: build.bat [nopause]
rem ============================================================
setlocal
cd /d "%~dp0"
set "OUT_EXE=%~dp0WimSmith.exe"
set "OBJ=%~dp0obj"
set "NEW_EXE=%OBJ%\WimSmith.new.exe"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [ERROR] vswhere.exe was not found: install Visual Studio with C++.
    goto :fail
)
set "VS="
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%I"
if not defined VS (
    echo [ERROR] No Visual Studio with the x64 C++ tools was found.
    goto :fail
)
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
    echo [ERROR] vcvars64.bat failed.
    goto :fail
)

if not exist "%OBJ%" mkdir "%OBJ%"
rem a running exe cannot be opened for writing: stop before compiling (nothing is changed)
if exist "%OUT_EXE%" (
    2>nul (>>"%OUT_EXE%" (call )) || (
        echo [ERROR] %OUT_EXE% is in use. Close it first.
        goto :fail
    )
)
if exist "%NEW_EXE%" del "%NEW_EXE%"

echo [INFO] Visual Studio: %VS%
echo [INFO] Output       : %OUT_EXE%
rem the language files, embedded as resources (type LANG, name = code)
if exist "%OBJ%\lang.rc" del "%OBJ%\lang.rc"
for %%F in ("%~dp0lang\*.ini") do echo %%~nF LANG "lang/%%~nxF">>"%OBJ%\lang.rc"
if not exist "%OBJ%\lang.rc" (
    echo [ERROR] No language file in lang\.
    goto :fail
)
rc /nologo /fo "%OBJ%\app.res" app.rc
if errorlevel 1 goto :fail
cl /nologo /std:c++17 /utf-8 /W4 /O2 /MT /EHsc /DUNICODE /D_UNICODE /DWINVER=0x0603 /D_WIN32_WINNT=0x0603 ^
    /Fo"%OBJ%\\" src\*.cpp "%OBJ%\app.res" /Fe"%NEW_EXE%" ^
    /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:"%~dp0app.manifest" ^
    kernel32.lib user32.lib gdi32.lib shell32.lib comctl32.lib uxtheme.lib dwmapi.lib ole32.lib oleaut32.lib winhttp.lib advapi32.lib mpr.lib shlwapi.lib setupapi.lib cfgmgr32.lib ws2_32.lib bcrypt.lib
if errorlevel 1 goto :fail
if not exist "%NEW_EXE%" goto :fail
move /y "%NEW_EXE%" "%OUT_EXE%" >nul
if errorlevel 1 (
    echo [ERROR] %OUT_EXE% could not be replaced ^(in use?^). The new exe is %NEW_EXE%.
    goto :fail
)
echo.
echo [DONE] Built %OUT_EXE%
if /i not "%~1"=="nopause" pause
exit /b 0

:fail
echo.
echo [FAILED] WimSmith.exe was not built.
if /i not "%~1"=="nopause" pause
exit /b 1
