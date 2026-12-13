@echo off
rem aesxcl-purec: clang for Atari Pure C programs on Windows (AES-X's Pure C track, doc\sdk.md "Pure C programs").
rem   aesxcl-purec [clang's options] file.c ... [-x none obj.o lib.a ...] -o program.exe
rem The Pure C profile: <compat/purec.h> ahead of every source (__PUREC__, __TOS__, cdecl and pascal away), the AES's
rem and VDI's int bindings (compat\purec\aes.h, vdi.h), Pure C's <tos.h>, <ext.h>, <portab.h> over libtos, gnu89 with
rem Pure C's habits allowed.  The sources are C whatever their case (FOO.C is not C++ here): objects and libraries
rem given after "-x none".  -lflydial links FlyDials.  The rest is aesxcl-cc's: the SDK's folders, a static link, a
rem Windows program (-mwindows; -mconsole after it for a console one), fonts\UNIFONT.OTF beside it.
rem Check a source first with purecheck: it lists what needs a look before it builds here.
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
"%AESXCL_LLVM%\bin\clang.exe" --target=x86_64-w64-mingw32 -std=gnu89 -Wno-implicit-int -Wno-implicit-function-declaration -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-return-type -Wno-pointer-sign -Wno-macro-redefined -fno-strict-aliasing -Wno-unused-command-line-argument -mwindows -I"%SDK%\include\compat\purec" -include compat/purec.h -I"%SDK%\include" -x c %ARGS% -x none -L"%SDK%\lib" -ltos -laesxcl -llexilla -lscintilla -lc++ -static -limm32 -lole32 -loleaut32 -luuid -lmsimg32 -lpthread -lgdi32 -luser32 -lcomdlg32 -luxtheme -ldwmapi -lshell32
if errorlevel 1 exit /b 1
for %%F in ("%OUTFILE%") do set "OUTDIR=%%~dpF"
if not exist "%OUTDIR%fonts" mkdir "%OUTDIR%fonts"
copy /y "%SDK%\fonts\UNIFONT.OTF" "%OUTDIR%fonts\UNIFONT.OTF" >nul
exit /b 0
