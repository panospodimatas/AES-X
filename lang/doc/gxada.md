# gxAda guide

gxAda is the Ada side of AES-X: full standard Ada (Ada 2022), not a subset. Its front end and runtime library are GNAT's,
its code comes from LLVM (AdaCore's GNAT-LLVM). SPARK's proof tools are not part of it.

Today: console programs for Windows x64 and Linux x64, made on Windows. Forms on AESXCL, the other systems and AESBuilder's
support come next. There is no Atari target.

## A first program

```ada
with Ada.Text_IO;
procedure Hello is
begin
   Ada.Text_IO.Put_Line ("Hello");
end Hello;
```

    gxada hello.adb
    gxada -T linux-x64 hello.adb

The first makes `hello.exe`, the second a Linux program, `hello`. The units a program uses are found and compiled by
themselves, and only when they changed. File names follow GNAT: `Shapes.Round` is in `shapes-round.ads` and
`shapes-round.adb`.

## The command

    gxada [options] program.adb [file.c file.o -lname -Ldir ...] [-o program.exe]

| Option | |
| --- | --- |
| `-o file` | The program (default: beside `program.adb`) |
| `-T target` | `windows-x64` (default), `linux-x64`: a file in gxAda's `targets` folder |
| `-I dir` | More folders of Ada units; the program's own is searched anyway |
| `-g` | Debug information, no optimisation, assertions and contracts checked |
| `-O0` to `-O3` | Optimisation (default `-O1`) |
| `-console`, `-windows` | The kind of Windows program (default `-console`) |
| `-gnat...` | GNAT's own options: `-gnata` checks assertions, `-gnatwa` gives more warnings |
| `-gen dir` | Where objects go (default `gen\<program>\<target>` beside the program) |
| `-f`, `-v` | Compile everything again; show the commands |

C files are compiled with the program, for `pragma Import (C, ...)`. Errors are `file:line:col: error: ...`. The exit code is
0, 1 for an error in the program, 2 for a wrong command. Windows programs need no DLLs of ours or GNAT's.

## On Windows

- File names, arguments and environment variables are UTF-8 in Ada strings, Greek included, also for programs started with
  `GNAT.OS_Lib.Spawn`.
- A stack overflow is `Storage_Error`, every time and in tasks too, without `-fstack-check`.

## Conformity

ACATS is Ada's public conformity test suite. Its executable tests (ACATS 4.2 as the GCC sources carry it: classes A, C, D, E
and L), 2026-12-23, with `-O2`:

| | Tests | Passed | Not applicable | Checked by eye | Failed |
| --- | --- | --- | --- | --- | --- |
| gxAda, Windows x64 | 2578 | 2537 | 31 | 10 | 0 |
| gxAda, Linux x64 (Debian 12) | 2578 | 2537 | 31 | 10 | 0 |
| GCC's GNAT 16.1, Windows x64 | 2578 | 2537 | 31 | 10 | 0 |

The three agree on every test. Ten tests ask a person to compare their output, or a compiler listing, with a description:
gxAda's was read and is right. `cz1101a` and `cz1103a` fail on purpose, in a way they describe, and count as passed when
they do exactly that. On Windows `ImpDef.Equivalent_File_Names` ignores case, as its comments ask.

**Not yet run: the class B tests**, programs a compiler must reject; GCC's copy leaves them out. So this is not a claim of
full conformity.

To repeat it: `acats.py windows-x64`, or `acats.py linux-x64` and then `acats-vm.py` (`lang/tests/gxada/acats`).

## Real programs: 18 Alire crates

2026-12-23: 18 crates from [Alire](https://alire.ada.dev/) (compilers, compression, pictures, PDF, XML, cryptography, numerics)
compiled with gxAda and with GNAT 16.1 on Windows x64, their tests run with both, and every output and file compared.
15 of the 18 build as they are, and `json` with one line of its settings left out. Of 234 test runs none is wrong: 210 give the
same output and files as GNAT 16.1's to the byte, and in the other 24 only times, random numbers and the wording of
tracebacks differ, but for `zipada`'s picture (below). `mathpaqs`' `test_float_poly` did not end within 9 minutes with either compiler.
Not run: `vss_text`'s 28, `yeison`'s demo, and the XML conformance suites, which are not in `xmlada`'s archive.

They found six faults in the compiler, all fixed, each with a test in `lang/tests/gxada`:

| Fault | Test |
| --- | --- |
| **Wrong branch of a `case` with `others`**, in a generic instance, beside a wide range of values | `t12_cases` |
| `Storage_Error` from a plain `new` passed over a handler in the same procedure | `t12_cases` |
| Compiler never ended: a bound such as `Rec.Part'Range` in a nested procedure | `t11_bounds` |
| Compiler crashed with `-g`: array bounds beyond 32 bits | `t11_bounds` |
| A parameter whose type comes from a `limited with`, used in a nested procedure, was refused | `t14_limwith` |
| `-Og` was refused; it is now `-O1` | |

Not faults of gxAda:

- `json`, `yeison`, and two test programs of `hac`: GNAT 16.1 refuses the same lines. Without its `No_Implementation_Extensions` line, `json` builds and passes.
- `vss_text`: refused by both. One refusal is common to both. The other is only GNAT's newer front end's (GCC 17): a deferred
  constant returned by an expression function "is frozen before completion". Not settled whether Ada's rules ask for that.
- `zipada`'s LZMA encoder, with `-O2`: one of the test pictures comes back with 12 wrong bytes, and right with `-O1` or with GNAT 16.1.
  The encoder changes a record by its own name while the same record is also an `in out` parameter. RM 6.2 calls that a bounded
  error, and the old value may be read. Where Ada promises the new value (`aliased` parameters, tagged, limited and atomic types)
  gxAda gives it: `t13_alias`.

GPRbuild works with gxAda, through a configuration file (`--config=`). The scripts are in `lang/tests/gxada/crates`; the crates
themselves are not in this repository.

## Building it

Everything is built on Windows; a VM only runs finished Linux programs. No MSYS2. The scripts are in `lang/src/gxada/tools`
and work in `D:\claudelocal\gxada`:

| Part | Version |
| --- | --- |
| GNAT and GCC, to build with | 16.1.0 (alire-project/GNAT-FSF-builds) |
| LLVM, Clang, LLD | 21.1.8, from source, with that GCC |
| GNAT's front end and library | GCC 17 snapshot 20261220 |
| GNAT-LLVM | commit b471f14743e7 |
| llvm-bindings | commit 1d30e6a8575f |

1. Unpack them, and give GNAT-LLVM's files Unix line endings: `fix-eol.py`.
2. Apply the patches (below), `setup`, `build-opt`, then `quicklib`: `build-gnat-llvm.sh`.
3. The Linux runtime: `build-rts-linux-x64.sh`, then `build-rts-linux-x64.py`.
4. The tools again, by gxAda itself: `build-tools.py`. Then its folder, ready to use: `make-sdk.py`.

The patches (`lang/src/gxada/patches`), for `gnat_src` unless said otherwise:

| Patch | Why |
| --- | --- |
| `revert-e7ed3c6abd-return-slots.patch` | A commit of GNAT-LLVM, undone (`git apply -R`): it needs a function not yet in public GCC |
| `makefile-windows-path.patch` | GNAT-LLVM's makefile: `;` in PATH on Windows |
| `gnatlink-ftell-long.patch` | Lets GNAT 16.1's library build GCC 17's source |
| `apply-raise-gcc.py` | A declaration that Clang's `unwind.h` lacks |
| `apply-adaint-spawn.py`, `apply-env-utf8.py` | Arguments and the environment in UTF-16 on Windows; they were ANSI |
| `apply-stack-guard.py` | Stack overflow on Windows (after `apply-raise-gcc.py`) |
| `apply-crate-fixes.py` | Six compiler faults the Alire crates found (above); its paths start at `llvm-interface` |

Tests: `lang/tests/gxada/test.py [linux]`, and `lang/tests/gxada/acats`.

## Licences

gxAda's command, scripts and tests are AES-X's (GPL-2.0-or-later). The patches change GCC's and GNAT-LLVM's files and are
under those files' licence, GPL-3.0-or-later, with GCC's Runtime Library Exception where the file has it. That exception
covers the runtime library linked into every program, so it puts no licence of its own on them. ACATS is not in this
repository; it is taken from the GCC sources.
