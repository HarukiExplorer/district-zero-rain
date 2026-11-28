@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :missing
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT goto :missing
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 -no_logo
if errorlevel 1 exit /b 1
rem Keep the MSVC include trace in the same encoding for CMake and Ninja.
for /f "tokens=2 delims=:" %%i in ('chcp') do set "PREVIOUS_CP=%%i"
chcp 65001 >nul
cmake --preset windows-debug
if errorlevel 1 goto :done
cmake --build --preset windows-debug --parallel 16 %*
:done
set "BUILD_RESULT=%errorlevel%"
if defined PREVIOUS_CP chcp %PREVIOUS_CP% >nul
exit /b %BUILD_RESULT%

:missing
echo Install Visual Studio with Desktop development with C++ and C++ CMake tools for Windows.
exit /b 1
