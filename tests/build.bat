@echo off
rem Builds and runs the [Video] test (src\VideoOptions.h on a temp ConvictionUserPC.ini).
setlocal
for %%I in ("%~dp0..\..\..") do set "ROOT=%%~fI"
call "%ROOT%\common\msvc.bat"
if errorlevel 1 exit /b 1
set "OBJ=%ROOT%\out\obj\MaxQuality-tests"
if not exist "%OBJ%" mkdir "%OBJ%"
cl /nologo /std:c++17 /O1 /MT /W4 /EHs-c- /GR- /D_CRT_SECURE_NO_WARNINGS "%~dp0test_video.cpp" ^
   /Fo"%OBJ%\\" /Fe"%OBJ%\test_video.exe" /link /MACHINE:X86 /INCREMENTAL:NO kernel32.lib user32.lib
if errorlevel 1 exit /b 1
"%OBJ%\test_video.exe"
