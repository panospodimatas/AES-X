@echo off
rem gxbasic: a gxBasic program (VB6's language: modules .bas, forms .frm, classes .cls, user controls .ctl) into a Windows x64 program,
rem its forms on AESXCL.
rem   gxbasic [options] module.bas|form.frm|class.cls|control.ctl ... [file.c file.o -lname -Ldir ...] [-o program.exe]
rem Options:
rem   -o file.exe     the program (default: <first module's name>.exe beside it)
rem   -g              debug information (lldb, lldb-dap: .bas/.frm lines, Basic's variables), no optimisation
rem   -console, -windows   the kind of program (default: -windows when it has a form, else -console)
rem   -gen dir        where its C goes (default: gen\<name> beside the program)
rem The rest goes to clang (C files of the program's, objects, libraries).  Messages are file:line:col: error: ...
rem A form is name.frm (its code) with name.xfm (the form) beside it, a user control name.ctl with name.xfm.  A program with forms gets fonts\UNIFONT.OTF
rem beside it.  A VB6 project (.vbp): vbimport makes it gxBasic's first.
rem The compiler: AESXCL_LLVM (llvm-mingw's folder), else the one the SDK was built with.
setlocal
set "SDK=%~dp0.."
if not defined AESXCL_LLVM set "AESXCL_LLVM=@LLVM@"
set "SRCS="
set "NAME="
set "OUTFILE="
set "GEN="
set "KIND="
set "FORMS="
set "CFLAGS="
set "OPT=-O1"
:args
if "%~1"=="" goto run
if "%~1"=="-o" goto a_out
if "%~1"=="-gen" goto a_gen
if "%~1"=="-g" goto a_debug
if "%~1"=="-console" goto a_console
if "%~1"=="-windows" goto a_windows
if /i "%~x1"==".bas" goto a_src
if /i "%~x1"==".cls" goto a_src
if /i "%~x1"==".frm" goto a_form
if /i "%~x1"==".ctl" goto a_form
set CFLAGS=%CFLAGS% %1
shift
goto args
:a_out
set "OUTFILE=%~f2"
shift
shift
goto args
:a_gen
set "GEN=%~f2"
shift
shift
goto args
:a_debug
set "OPT=-g -O0"
shift
goto args
:a_console
set "KIND=-mconsole"
shift
goto args
:a_windows
set "KIND=-mwindows"
shift
goto args
:a_form
set "FORMS=1"
:a_src
set SRCS=%SRCS% "%~f1"
if not defined NAME (
    set "NAME=%~n1"
    set "PDIR=%~dp1"
)
shift
goto args
:run
if not defined SRCS (
    echo usage: gxbasic [-o program.exe] [-g] [-console^|-windows] [-gen dir] module.bas form.frm class.cls control.ctl ... [C files, objects, libraries] 1>&2
    exit /b 2
)
if not defined OUTFILE set "OUTFILE=%PDIR%%NAME%.exe"
if not defined GEN set "GEN=%PDIR%gen\%NAME%"
if not exist "%GEN%" mkdir "%GEN%"
del /q "%GEN%\*.c" "%GEN%\*.h" 2>nul
"%SDK%\bin\gxbasic.exe" -o "%GEN%" %SRCS%
if not "%errorlevel%"=="0" exit /b 1
if not defined KIND (
    if defined FORMS (set "KIND=-mwindows") else (set "KIND=-mconsole")
)
set "CFILES="
for %%F in ("%GEN%\*.c") do call set CFILES=%%CFILES%% "%%~fF"
"%AESXCL_LLVM%\bin\clang.exe" --target=x86_64-w64-mingw32 -std=gnu11 %OPT% -fno-strict-aliasing -w %KIND% -I"%SDK%\include" -I"%GEN%" %CFILES% %CFLAGS% -o "%OUTFILE%" -L"%SDK%\lib" -lgxbasic -lgx -lgxrt -laesxcl -llexilla -lscintilla -lc++ -static -limm32 -lole32 -loleaut32 -luuid -lmsimg32 -lpthread -lgdi32 -luser32 -lcomdlg32 -luxtheme -ldwmapi -lshell32 -lshlwapi -lcomctl32 -lwinmm
if errorlevel 1 exit /b 1
if not defined FORMS exit /b 0
for %%F in ("%OUTFILE%") do set "OUTDIR=%%~dpF"
if not exist "%OUTDIR%fonts" mkdir "%OUTDIR%fonts"
copy /y "%SDK%\fonts\UNIFONT.OTF" "%OUTDIR%fonts\UNIFONT.OTF" >nul
exit /b 0
