@echo off
rem aesxcl-cc: clang for AESXCL programs (and plain AES programs) on Windows.
rem   aesxcl-cc [clang's options] file.c ... -o program.exe
rem The SDK's include and lib folders, the system libraries and a static link are added; the program needs
rem only Windows's DLLs.  It is a Windows program (-mwindows: no console window opens with it); -mconsole after
rem it makes a console program.  Scintilla and Lexilla (TCodeEdit, axcode.h) are linked only into a program that has one.  Its fonts\UNIFONT.OTF (the AES's glyph font) is put beside it.
rem The compiler: AESXCL_LLVM (llvm-mingw's folder), else the one the SDK was built with.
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
"%AESXCL_LLVM%\bin\clang.exe" --target=x86_64-w64-mingw32 -std=gnu11 -mwindows -I"%SDK%\include" %ARGS% -L"%SDK%\lib" -laesxcl -llexilla -lscintilla -lc++ -static -limm32 -lole32 -loleaut32 -luuid -lmsimg32 -lpthread -lgdi32 -luser32 -lcomdlg32 -luxtheme -ldwmapi -lshell32
if errorlevel 1 exit /b 1
for %%F in ("%OUTFILE%") do set "OUTDIR=%%~dpF"
if not exist "%OUTDIR%fonts" mkdir "%OUTDIR%fonts"
copy /y "%SDK%\fonts\UNIFONT.OTF" "%OUTDIR%fonts\UNIFONT.OTF" >nul
exit /b 0
