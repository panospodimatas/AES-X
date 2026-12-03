@echo off
rem aesxcl-c++: clang++ for AESXCL's C++ programs (aesxcl.hpp, vcl.h: C++Builder's classes) on Windows.
rem   aesxcl-c++ [clang's options] file.cpp ... -o program.exe
rem C++17 and __declspec(property) (-fdeclspec); the SDK's include and lib folders, the system libraries and a static
rem link; a Windows program (-mwindows; -mconsole after it for a console one).  Its form files (.dfm, .xfm) go beside it
rem (copy them), its fonts\UNIFONT.OTF is put there.
setlocal
set "SDK=%~dp0.."
if not defined AESXCL_LLVM set "AESXCL_LLVM=@LLVM@"
set "ARGS=%*"
set "OUTFILE=a.exe"
:args
if "%~1"=="" goto build
if "%~1"=="-o" set "OUTFILE=%~2"
shift
goto args
:build
"%AESXCL_LLVM%\bin\clang++.exe" --target=x86_64-w64-mingw32 -std=c++17 -fdeclspec -Wno-unknown-pragmas -mwindows -I"%SDK%\include" %ARGS% -L"%SDK%\lib" -laesxcl -llexilla -lscintilla -lc++ -static -limm32 -lole32 -loleaut32 -luuid -lmsimg32 -lpthread -lgdi32 -luser32 -lcomdlg32 -luxtheme -ldwmapi -lshell32
if errorlevel 1 exit /b 1
for %%F in ("%OUTFILE%") do set "OUTDIR=%%~dpF"
if not exist "%OUTDIR%fonts" mkdir "%OUTDIR%fonts"
copy /y "%SDK%\fonts\UNIFONT.OTF" "%OUTDIR%fonts\UNIFONT.OTF" >nul
exit /b 0