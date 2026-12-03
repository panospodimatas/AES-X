# nform2xfm: NappBuilder's .nform forms as .xfm (AESBuilder's and AESXCL's form files), once -- each form made as gx
# made it from nformc -ax's tables (its grids laid out), then written by AESXCL's ax_form_save_xfm: its controls
# where the grids put them, their design properties, pictures in the form.  nformc is NappBuilder's (its aesxcl
# branch); spike\build.ps1 and gx\build.ps1 first.
#   .\nform2xfm.ps1 <form.nform>[,<form.nform>...] [-Out <dir>]          (default: beside each, <name>.xfm)
param(
    [Parameter(Mandatory, Position = 0)] [string[]]$Forms,
    [string]$Out = '',
    [string]$NappBuilder = 'D:\claudelocal\wt\NappBuilder-ax',
    [string]$Llvm = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64'
)
$ErrorActionPreference = 'Continue'
$repo = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path))
$sdk = "$repo\spike\out\sdk"
$gx = "$repo\spike\out\gx"
$nformc = "$NappBuilder\out\mingw\x64\Release\bin\nformc.exe"
$clang = "$Llvm\bin\clang.exe"
$work = "$gx\nform2xfm"
New-Item -ItemType Directory -Force $work | Out-Null
$libs = @("-L$gx", '-lgx', "-L$sdk\lib", '-laesxcl', '-llexilla', '-lscintilla', '-lc++', '-static', '-limm32', '-lole32', '-loleaut32',
          '-luuid', '-lmsimg32', '-lpthread', '-lgdi32', '-luser32', '-lcomdlg32', '-luxtheme', '-ldwmapi', '-lshell32')
$fails = 0
foreach ($form in $Forms) {
    $src = (Resolve-Path $form).Path
    $dir = "$work\$([IO.Path]::GetFileNameWithoutExtension($src))"
    Remove-Item -Recurse -Force $dir -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $dir | Out-Null
    $r = & $nformc -ax -o $dir $src 2>&1
    if ($LASTEXITCODE) { "nform2xfm: $form`: nformc failed"; $r; $fails++; continue }
    $h = Get-ChildItem "$dir\*.h" | Select-Object -First 1
    $text = Get-Content -Raw $h.FullName
    $type = [regex]::Match($text, 'typedef struct \w+ (\w+);').Groups[1].Value
    $func = [regex]::Match($text, 'void \*(\w+)_layout\(').Groups[1].Value
    $main = @"
#include <stdio.h>
#include "aesxcl.h"
#include <gx/gxform.h>
#include "$($h.Name)"
const NComp *gx_comp_of(AxControl *c);
static const char *cls(AxControl *c)
{
    const NComp *k = gx_comp_of(c);
    return k && k->name ? k->name : NULL;
}
int main(int argc, char **argv)
{
    static $type f;
    if (argc < 2 || ax_init(argc, argv))
        return 2;
    AxControl *form = gx_form_of_layout($($func)_layout(&f));
    int ok = form && ax_form_save_xfm(form, argv[1], cls);
    ax_done();
    return ok ? 0 : 1;
}
"@
    Set-Content -Encoding ascii "$dir\main.c" $main
    $c = @(Get-ChildItem "$dir\*.c" | ForEach-Object FullName) + @("$repo\gx\tools\gxform.c")    # (the .nform tables' form maker)
    $r = & $clang --target=x86_64-w64-mingw32 -std=gnu11 -O1 -w "-I$gx\include" "-I$sdk\include" "-I$dir" @c @libs -mconsole -o "$dir\convert.exe" 2>&1
    if ($LASTEXITCODE) { "nform2xfm: $form`: not built"; $r | Select-Object -First 10; $fails++; continue }
    $dest = if ($Out) { "$Out\$([IO.Path]::GetFileNameWithoutExtension($src)).xfm" } else { [IO.Path]::ChangeExtension($src, '.xfm') }
    Push-Location (Split-Path $src)
    & "$dir\convert.exe" $dest 2>$null
    $code = $LASTEXITCODE
    Pop-Location
    if ($code) { "nform2xfm: $form`: not written ($code)"; $fails++ } else { "nform2xfm: $dest" }
}
exit $fails
