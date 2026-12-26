# gxAda guide

gxAda is the Ada side of AES-X: full standard Ada (Ada 2022), not a subset. Its front end and runtime library are GNAT's,
its code comes from LLVM (AdaCore's GNAT-LLVM). SPARK's proof tools are not part of it.

Console programs and programs with windows (AESXCL) for Windows, Linux, FreeBSD, NetBSD and GemX, 26 targets in all
(below), made on Windows. AESBuilder's support comes next. There is no Atari target.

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
| `-T target` | `windows-x64` (default), `linux-arm64`...: a file in gxAda's `targets` folder ("Targets", below) |
| `-I dir` | More folders of Ada units; the program's own is searched anyway |
| `-g` | Debug information, no optimisation, assertions and contracts checked |
| `-O0` to `-O3` | Optimisation (default `-O1`) |
| `-console`, `-windows` | The kind of Windows program (default `-console`; with AESXCL `-windows`) |
| `-gnat...` | GNAT's own options: `-gnata` checks assertions, `-gnatwa` gives more warnings |
| `-gen dir` | Where objects go (default `gen\<program>\<target>` beside the program) |
| `-f`, `-v` | Compile everything again; show the commands |

C files are compiled with the program, for `pragma Import (C, ...)`. Errors are `file:line:col: error: ...`. The exit code is
0, 1 for an error in the program, 2 for a wrong command. Windows programs need no DLLs of ours or GNAT's.

## Targets

A target's name is its system and its CPU. **Tested** means that ACATS's executable tests and gxAda's own have run on that
system and CPU, with none failed ("Conformity", below).

| System | x64 | x32 (x86) | arm64 | arm32 | riscv64 | riscv32 |
| --- | --- | --- | --- | --- | --- | --- |
| `windows-` | tested | tested, as `windows-x86` | built only | | | |
| `linux-` | tested | tested | tested | tested | tested | tested |
| `freebsd-` | tested | tested | tested | tested | built only | |
| `netbsd-` | tested | tested | tested | tested | tested | built only |
| `gemx-` | tested | tested, no windows | tested, no windows | tested, no windows | tested, no windows | tested, no windows |

- **Built only**: the run-time library and the test programs compile and link, and nothing of it has run. There is no Windows
  ARM PC here to run them on, no FreeBSD riscv64 machine is set up, and NetBSD's riscv32 kernel does not start in QEMU.
- **No windows**: the tests ran on Debian with GemX's own C library and unwinder, not in GemX itself, and programs with
  windows were only built. GemX x64 was tested in GemX.
- Where the CPU is not x64 or x86 it was emulated (QEMU), not real hardware.
- At least: Windows 10; glibc as each `.cfg` file says; FreeBSD 14.5; NetBSD 11.1. Each needs its system's headers and
  libraries on this PC (`sysroot` in the file).
- On 32-bit targets `Tag` of a component holds 32 bits.
- FreeBSD's main stack may grow to 512 MB or more, and an exception from a stack overflow then passes every frame in it: with
  small frames that takes long. `ulimit -s 8192` gives it Linux's size.

## On Windows

- File names, arguments and environment variables are UTF-8 in Ada strings, Greek included, also for programs started with
  `GNAT.OS_Lib.Spawn`.
- A stack overflow is `Storage_Error`, every time and in tasks too, without `-fstack-check`.

## Windows: AESXCL

`with AESXCL...;` is all a program needs: gxada finds the units, links AESXCL and puts its library and fonts beside the
program (`aesxcl.dll` and `fonts` on Windows, `libaesxcl.so` and `fonts` on Linux and the BSDs; GemX has them itself). Those
go with the program when it is given to somebody. On Linux and the BSDs start it from its own folder: AESXCL looks for `fonts` in the current one.

| Unit | |
| --- | --- |
| `AESXCL` | What every component has: places, texts, fonts, colours, events, lists (`Items`) |
| `AESXCL.Controls` | 57 components: `Button`, `Edit`, `Memo`, `List_View`, `String_Grid`, `Timer`, `Image_List`... |
| `AESXCL.Menus`, `AESXCL.Dialogs` | Menus; the file, folder, colour, font and find dialogs, `Show_Message`, `Ask`, `Input_Query` |
| `AESXCL.Forms` | `Form`; form files (`.xfm`) read and written |
| `AESXCL.Application` | `Run`, unhandled exceptions, languages |
| `AESXCL.Canvases` | Drawing, bitmaps, the clipboard's text |
| `AESXCL.Posting` | How other tasks reach the windows |
| `AESXCL.Automation` | The running program described and operated, for tests |
| `AESXCL.Raw` | The whole C API as it is (`aesxcl.h`) |

```ada
with AESXCL.Application;
with Main_Form;
procedure Hello is
begin
   Main_Form.Form.Create ("Hello", 220, 60);
   Main_Form.Press.Create (Main_Form.Form, 10, 15, 200, 28, "Press me");
   Main_Form.Press.On_Click (Main_Form.Clicked'Access);
   AESXCL.Application.Run (Main_Form.Form);
end Hello;

with AESXCL.Controls; with AESXCL.Forms;
package Main_Form is
   Form  : AESXCL.Forms.Form;
   Press : AESXCL.Controls.Button;
   procedure Clicked (Sender : in out AESXCL.Component'Class);     --  its body: Press.Set_Caption ("Thank you");
end Main_Form;
```

`lang/examples/ada-greeter` has the same with a form file.

- A component is an object of the program's; `Create` makes its control. The control goes when the object does, and an
  object whose control has gone (its form was freed) says so with `AESXCL_Error` instead of using it.
- Names are Delphi's with Ada's underscores: `ItemIndex` is `Item_Index` and `Set_Item_Index`, `OnClick` is `On_Click`.
  Three differ: `Color` is `Ground`, a combo box's or dialog's own `Color` is `Chosen_Color`, a value list's `Values` is
  `Value_Of`. `Get_Text`, `Set_Member` and `Call` reach any member by its Delphi name.
- Handlers are library-level procedures. `Sender` is the program's own object, so a type derived from `Button` keeps its
  own fields.
- An exception that a handler does not handle never goes into C: `Application.On_Exception` gets it, or else a message box
  shows it, and the program goes on.
- `On_Key_Up` comes once the key has done its work: AESXCL is not told of a key's release. A form's `On_Activate` and
  `On_Deactivate` tell which of the program's own forms is on top. The three need AESXCL of 2026-12-24 or later. An older
  GemX has an older one: setting them there, or loading a form that names them, raises `AESXCL_Error` ("no event OnKeyUp").
- `Form.Load ("main.xfm", [Bind ("Edit1", Form.Edit_1), Bind ("Button1Click", Button_1_Click'Access)])` reads a form file.
  A name that is missing, of another class or with other parameters is an `AESXCL_Error` that lists them all. The file
  goes with the program.
- Only the task that runs the application may use components. Another one uses `AESXCL.Posting`: `Post` sends a message
  that the application's task handles, `Run_In_Application` waits until a procedure has run there.
- Texts are UTF-8 in `String`. Write sources in UTF-8 without `-gnatW8`, which would make a Greek letter one character.
- `TCodeEdit` has no Ada type yet, only `AESXCL.Raw.Code`, on Windows.

The units are in `lang/src/gxada/aesxcl`. `AESXCL.Raw` and the component units are written by `tools/make-raw.py` and
`tools/make-controls.py` from AESXCL's headers; after a change there, run both, then `tools/build-aesxcl.py` and
`tools/make-sdk.py`. `test.py` says when they are not up to date.

## Debugging

`-g` programs are for LLDB, the debugger of LLVM (AESBuilder uses it). Its script for Ada shows the text of an
`Unbounded_String` and of an `access String`, decimal and fixed point values, and 8-bit integers as numbers:

    lldb -o "command script import SDK/lldb/gxada_lldb.py" hello.exe

LLDB does not know Ada, so the compiler describes a program's data as C's, and LLDB reads it so:

- Names are in lower case, a record's component is `it.count`, and what you type to `p` is C (`p it.count + 1`).
- An array's elements count from 0, whatever its first index is. Range checks are not made in what you type.
- A variant record shows the components of all its variants; the discriminant tells which have a meaning.
- A tagged type's parent is `_parent`. An object of a class-wide parameter shows the components of the class's root type.
- An array that gets its length as the program runs is shown with it, except in a nested procedure when the length is a
  variable of the procedure around it.
- In a nested procedure, the variables of the one around it are shown in that one's own frame, up the stack.
- The `X` of `when X : others` is not shown. `Exception_Message (X)` in the program gives its text.
- With `-O1` and more, some variables are "optimized out", and strings that get their length as the program runs are not shown.
- Names with capitals (`AREC2F`, `S18b`) and `NAME__length0` are the compiler's own. AESBuilder leaves them out.

AESBuilder makes, builds and debugs Ada projects with gxAda (its `doc/plan.md`, B15).

GDB is not tried. It knows Ada, but these programs no longer say that they are Ada.

## Code help in an editor

AdaCore's [Ada Language Server](https://github.com/AdaCore/ada_language_server) (tried: 2027.0.202610121, the ready Windows build)
works with gxAda's run-time library and AESXCL's units: errors as typed, completion, parameters, declarations, formatting.
`make-sdk.py` puts it in `SDK/lsp` when its release is unpacked in `dl/als`. It is a separate program under the GPL-3.0, and
not in this repository.

It needs to be told about gxAda with a project file that names the source folders, and a configuration file
(`gprConfigurationFile` in its settings) with `Runtime_Dir` set to `SDK/rts/TARGET`. AESBuilder writes both (`src/intel.c`,
`start_ada`). A path with other than English letters does not work, in its `--config` or for a project.

## Conformity

ACATS is Ada's public conformity test suite. These are its executable tests (ACATS 4.2 as the GCC sources carry it: classes
A, C, D, E and L), with `-O2`, 2026-12-24. **On each of the 23 tested targets above the outcome is the same**, and the same
as that of GCC's GNAT 16.1 on Windows x64:

| Tests | Passed | Not applicable | Checked by eye | Failed |
| --- | --- | --- | --- | --- |
| 2578 | 2537 | 31 | 10 | 0 |

Built for the debugger (`-g -O0`), the result on Windows x64 is the same (2026-12-26).

Ten tests ask a person to compare their output, or a compiler listing, with a description: gxAda's was read, on Windows x64
and Linux x64, and is right. `cz1101a` and `cz1103a` fail on purpose, in a way they describe, and count as passed when they
do exactly that. On Windows `ImpDef.Equivalent_File_Names` ignores case, as its comments ask.

- **Waiting times.** Some tests give another task one millisecond, which GCC's copy of `ImpDef` says "may be too small"
  (ACATS's own values are longer). On emulated CPUs `c974013` and `c394001` failed now and then for it: with the processor
  kept busy `c394001` passed 38 times of 60 with 1 ms, and 60 of 60 with 100 ms. `acats.py` now sets 100 ms for ARM and
  RISC-V. The runs of ARM, of NetBSD riscv64 and of both riscv32 targets were made before that, with 1 ms; the tests that
  failed in them (`c974013` on FreeBSD arm64 and arm32 and on GemX arm32) passed when repeated alone.
- On FreeBSD the tests run with `ulimit -s 8192` (see "Targets").
- Windows arm64: all 2578 were built, none run.

### Class B: programs that must be rejected

GCC's copy leaves these out, so they come from the ACAA's own ACATS 4.2 (ada-auth.org), graded with its own tool `GRADE`, by
line numbers. gxAda for Windows x64, 2026-12-26; the rules are checked by the same front end for every target.

| Tests | Passed by `GRADE` | Passed by hand | Differ |
| --- | --- | --- | --- |
| 1484 | 1386 | 93 | 5 |

By hand means that every marked error is reported, but on another line of the same construct, or only once the test is split
because the compiler stops at the first group of errors, or together with errors that follow from it. Each of the 93 is in
`class-b-manual.txt` with its reason. The five that differ:

| Test | What happens |
| --- | --- |
| `b35a001` | Aspect `Small` names a constant that a later declaration hides after the type is frozen: not reported |
| `ba16001` | A library generic without its body is instantiated or renamed: rejected until the body is there |
| `bd11001` | An unknown aspect gets a warning, and an error with `pragma Restrictions (No_Unrecognized_Aspects)` |
| `bdc1002` | `Alignment => 1` for an `Integer` object: legal, but rejected; the compiler wants at least 4 |
| `b416001` | An unfit indexing function beside a fit one gets a warning: the front end follows AI22-0154, newer than the test |

GCC's GNAT 16.1 differs in the same tests but the last, and in two more that are fixed here (`apply-class-b.py`), where it
rejects legal programs: `Post'Class => Obj'Old.I` with `Obj` an access parameter (`b611011`), and an abstract type, completed
in a private part, that inherits one operation with two different `Pre'Class` (`b611018`). A type that names an interface its
parent has already was refused in the same way, and is not now. `t23_contracts` tests them, and what must still be refused.
This is not a formal conformity assessment.

To repeat it: `acats.py windows-x64`, or `acats.py linux-x64` and then `acats-vm.py linux-x64` (`lang/tests/gxada/acats`).
Class B: `acats_b.py gxada`, then `acats_b.py gxada grade`.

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
2. Apply the patches (below; `apply-llvm.py` before LLVM is built), `setup`, `build-opt`, then `quicklib`: `build-gnat-llvm.sh`.
3. The other targets' run-time libraries: `build-rts.py TARGET -src` for each, and AESXCL: `build-aesxcl.py`.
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
| `apply-class-b.py` | Two legal programs that were rejected, found with ACATS's class B tests; paths as above |
| `apply-debug-lldb.py` | Debug information that LLDB can show (see "Debugging"); paths as above |

For the targets other than Windows x64 and Linux x64, after those (`apply-stage3.sh` runs all but the first two):

| Patch | Why |
| --- | --- |
| `apply-llvm.py` | LLVM itself: ARM's nested procedures and exception tables, RISC-V's and ARMv6's CPU, trampolines, the BSDs' unwinders, NetBSD's stack alignment |
| `apply-libunwind-win32.py` | 32-bit Windows (`build-rts.py` applies it): the unwinder did not find a function's first instruction, so that a stack overflow there passed its handler (`t22_overflow`); and it asked Windows for all modules at every frame, which was slow |
| `apply-seh-x86.py` | 32-bit Windows: access violations and stack overflow as exceptions |
| `apply-win-arm64.py`, `apply-objrea-arm64.py` | Windows on ARM: the run-time library, tracebacks |
| `apply-bsd.py` | NetBSD, which GNAT does not have, and FreeBSD on ARM and RISC-V |
| `apply-linux.py` | Linux on ARM and RISC-V: stack overflow, atomic counters; musl |
| `apply-unwind-pe-arm.py` | 32-bit ARM's exception tables |
| `sigentry.c` | The unwinder's way out of a signal handler, where the system does not describe it |
| `trampexec.c`, `musl-compat.c` | Callbacks from nested procedures; names of glibc's that musl lacks |

Tests: `lang/tests/gxada/test.py [linux] [vm] [target ...]`, and `lang/tests/gxada/acats`. `boxes.py` clicks a message box
again when Windows lost the test aid's click, which happens on a busy PC. `vms.py` there says which virtual
machine runs which target.

## Licences

gxAda's command, scripts and tests are AES-X's (GPL-2.0-or-later). The patches change GCC's and GNAT-LLVM's files and are
under those files' licence, GPL-3.0-or-later, with GCC's Runtime Library Exception where the file has it. That exception
covers the runtime library linked into every program, so it puts no licence of its own on them. ACATS is not in this
repository; it is taken from the GCC sources.
