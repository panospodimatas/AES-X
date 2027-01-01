@echo off
rem gxpascal: a gxPascal program (Delphi's Object Pascal; Turbo Pascal's and Free Pascal's with -M) into a Windows
rem x64 program, its forms on AESXCL.
rem   gxpascal [options] program.dpr [file.c file.o -lname -Ldir ...] [-o program.exe]
rem Options:
rem   -o file.exe     the program (default: program.exe beside program.dpr)
rem   -D sym, -U sym  {$IFDEF} symbols defined, undefined (x64's: WINDOWS MSWINDOWS WIN64 CPUX64 CPU64 ...)
rem   -I dir          more folders of units (the program's own folder and the SDK's rtl are searched anyway)
rem   -F dir          Turbo Pascal's world (Objects, Free Vision: the SDK's pascal\fpc has them, -F is for others)
rem   -M mode         delphi (default), fpc, tp, purepascal, stpascal, personal
rem   -g              debug information (lldb, lldb-dap: .pas lines, Pascal's variables), no optimisation
rem   -console, -windows   the kind of program (default: -windows when it uses Forms, else -console)
rem   -gen dir        where its C goes (default: gen\<name> beside the program)
rem The rest goes to clang (C files of the program's, objects, libraries).  Messages are file:line:col: error: ...
rem A unit's form is its .xfm beside it ({$R *.xfm}).  A program with forms gets fonts\UNIFONT.OTF beside it.
rem The compiler: AESXCL_LLVM (llvm-mingw's folder), else the one the SDK was built with.
setlocal
set "SDK=%~dp0.."
if not defined AESXCL_LLVM set "AESXCL_LLVM=@LLVM@"
set "PROG="
set "OUTFILE="
set "GEN="
set "KIND="
set "PFLAGS="
set "CFLAGS="
set "OPT=-O1"
:args
if "%~1"=="" goto run
if "%~1"=="-o" goto a_out
if "%~1"=="-gen" goto a_gen
if "%~1"=="-g" goto a_debug
if "%~1"=="-console" goto a_console
if "%~1"=="-windows" goto a_windows
if "%~1"=="-D" goto a_pair
if "%~1"=="-U" goto a_pair
if "%~1"=="-I" goto a_pairdir
if "%~1"=="-F" goto a_pairdir
if "%~1"=="-M" goto a_pair
if /i "%~x1"==".dpr" goto a_prog
if /i "%~x1"==".pas" goto a_prog
if /i "%~x1"==".pp" goto a_prog
if /i "%~x1"==".lpr" goto a_prog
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
:a_pair
set PFLAGS=%PFLAGS% %1 %2
shift
shift
goto args
:a_pairdir
set PFLAGS=%PFLAGS% %1 "%~f2"
shift
shift
goto args
:a_prog
if defined PROG (
    echo gxpascal: one program at a time: %~1 1>&2
    exit /b 2
)
set "PROG=%~f1"
set "NAME=%~n1"
set "PDIR=%~dp1"
shift
goto args
:run
if not defined PROG (
    echo usage: gxpascal [-o program.exe] [-D sym] [-U sym] [-I dir] [-F dir] [-M mode] [-g] [-console^|-windows] [-gen dir] program.dpr [C files, objects, libraries] 1>&2
    exit /b 2
)
if not defined OUTFILE set "OUTFILE=%PDIR%%NAME%.exe"
if not defined GEN set "GEN=%PDIR%gen\%NAME%"
if not exist "%GEN%" mkdir "%GEN%"
del /q "%GEN%\*.c" "%GEN%\*.h" 2>nul
"%SDK%\bin\gxpascal.exe" -o "%GEN%" -T x64 -I "%SDK%\pascal\rtl" -F "%SDK%\pascal\fpc\objects" -F "%SDK%\pascal\fpc\fv" -I "%SDK%\pascal\fpc\rtl-console" %PFLAGS% "%PROG%"
if not "%errorlevel%"=="0" exit /b 1
if not defined KIND (
    if exist "%GEN%\Forms.np.c" (set "KIND=-mwindows") else (set "KIND=-mconsole")
)
set "CFILES="
for %%F in ("%GEN%\*.c") do call set CFILES=%%CFILES%% "%%~fF"
"%AESXCL_LLVM%\bin\clang.exe" --target=x86_64-w64-mingw32 -std=gnu11 %OPT% -fwrapv -fno-strict-aliasing -w %KIND% -I"%SDK%\include" -I"%GEN%" %CFILES% %CFLAGS% -o "%OUTFILE%" -L"%SDK%\lib" -lgxpgui -lgxbasic -lgx -lnprt -lgxrt -lbgi -laesxcl -llexilla -lscintilla -lc++ -static -limm32 -lole32 -loleaut32 -luuid -lmsimg32 -lpthread -lgdi32 -luser32 -lcomdlg32 -luxtheme -ldwmapi -lshell32 -lshlwapi -lcomctl32 -lwinmm
if errorlevel 1 exit /b 1
if not exist "%GEN%\Forms.np.c" exit /b 0
for %%F in ("%OUTFILE%") do set "OUTDIR=%%~dpF"
if not exist "%OUTDIR%fonts" mkdir "%OUTDIR%fonts"
copy /y "%SDK%\fonts\UNIFONT.OTF" "%OUTDIR%fonts\UNIFONT.OTF" >nul
exit /b 0
