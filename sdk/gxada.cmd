@echo off
rem gxada: a gxAda program (full Ada 2022, GNAT's front end on LLVM) into a program for Windows x64 or, with -T,
rem another system.
rem   gxada [options] program.adb [file.c file.o -lname -Ldir ...] [-o program.exe]
rem The options: gxada alone, or lang\doc\gxada.md.  Messages are file:line:col: error: ...
rem gxAda is a folder of its own (its LLVM is not the SDK's): AESXCL_GXADA, else the one the SDK was built with.
setlocal
if not defined AESXCL_GXADA set "AESXCL_GXADA=@GXADA@"
if not exist "%AESXCL_GXADA%\bin\gxada.exe" (
    echo gxada: no gxAda in "%AESXCL_GXADA%": set AESXCL_GXADA to its folder 1>&2
    exit /b 2
)
"%AESXCL_GXADA%\bin\gxada.exe" %*
exit /b %errorlevel%
