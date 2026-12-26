--  gxAda
--  gxada: an Ada program into a program for Windows or another system
--
--    gxada [options] program.adb [file.c file.o -lname -Ldir ...] [-o program.exe]
--
--  It runs the tools in libexec\bin: gnatmake (compiles what changed), gnatbind, clang (the
--  program's C files), then clang and lld to link.  gnatlink is not used: it links for this
--  machine whatever the target is.  AESXCL's Ada units are always found; a program that uses them gets
--  AESXCL's library and fonts beside it.  Targets are the files targets\<name>.cfg (see Read_Target).

with Ada.Calendar;
with Ada.Command_Line;        use Ada.Command_Line;
with Ada.Containers.Indefinite_Vectors;
with Ada.Directories;
with Ada.Exceptions;
with Ada.Strings.Fixed;       use Ada.Strings.Fixed;
with Ada.Strings.Unbounded;   use Ada.Strings.Unbounded;
with Ada.Text_IO;             use Ada.Text_IO;
with GNAT.OS_Lib;

procedure Gxada is

   package Dirs renames Ada.Directories;
   package OS renames GNAT.OS_Lib;
   package String_Lists is new Ada.Containers.Indefinite_Vectors (Positive, String);
   subtype Vector is String_Lists.Vector;     --  no use clause: with its "&", calls would be ambiguous

   Usage_Error, Step_Failed : exception;

   function "+" (S : String) return Unbounded_String renames To_Unbounded_String;
   function "-" (S : Unbounded_String) return String renames To_String;

   --  The command line

   Prog, Out_File, Gen_Dir : Unbounded_String;
   Target                  : Unbounded_String := +"windows-x64";
   Subsystem               : Unbounded_String;      --  -mconsole or -mwindows
   Debug, Verbose          : Boolean := False;
   Force                   : Boolean := False;
   Opt                     : Unbounded_String := +"-O1";
   Includes                : Vector;                --  folders of Ada units and C headers
   Ada_Flags, C_Files      : Vector;
   Link_Args               : Vector;                --  objects, -l, -L, -Wl,...

   --  The target's file

   Triple, Sysroot, Exe_Suffix : Unbounded_String;
   Target_Link, Target_C       : Vector;
   Target_Aesxcl               : Vector;        --  the link's when the program uses AESXCL

   Home : Unbounded_String;     --  gxAda's own folder

   procedure Usage;
   function Starts (S, Prefix : String) return Boolean is
     (S'Length >= Prefix'Length
      and then S (S'First .. S'First + Prefix'Length - 1) = Prefix);
   function Ends (S, Suffix : String) return Boolean is
     (S'Length >= Suffix'Length
      and then S (S'Last - Suffix'Length + 1 .. S'Last) = Suffix);
   function Tool (Name : String) return String is
     (-Home & "/libexec/bin/" & Name & OS.Get_Executable_Suffix.all);
   procedure Read_Arguments;
   procedure Read_Target;
   procedure Run (Program : String; Args : Vector; Output : String := "");
   --  Raise Step_Failed when the program fails.  Its messages go to standard error, or with
   --  Output its standard output goes to that file.
   procedure Build;

   -----------
   -- Usage --
   -----------

   procedure Usage is
      procedure P (S : String) is
      begin
         Put_Line (Standard_Error, S);
      end P;
   begin
      P ("usage: gxada [options] program.adb [C files, objects, -l, -L] [-o program.exe]");
      P ("  -o file        the program (default: beside program.adb)");
      P ("  -T target      windows-x64 (default), linux-x64 ...: a file in targets");
      P ("  -I dir         more folders of Ada units (the program's own is searched anyway)");
      P ("  -g             debug information, no optimisation, assertions and contracts checked");
      P ("  -O0 .. -O3     optimisation (default -O1)");
      P ("  -console, -windows   the kind of Windows program (default -console, with AESXCL -windows)");
      P ("  -gnat...       GNAT's own options, as -gnata (assertions checked), -gnatwa (warnings)");
      P ("  -gen dir       where objects go (default: gen\<program>\<target> beside the program)");
      P ("  -f             compile everything again");
      P ("  -v             show the commands");
   end Usage;

   --------------------
   -- Read_Arguments --
   --------------------

   procedure Read_Arguments is
      I : Positive := 1;

      function Value return String;
      function Value return String is
      begin
         if I = Argument_Count then
            raise Usage_Error with Argument (I) & " needs a value";
         end if;
         I := I + 1;
         return Argument (I);
      end Value;

   begin
      while I <= Argument_Count loop
         declare
            A : constant String := Argument (I);
         begin
            if A = "-o" then
               Out_File := +Value;
            elsif A = "-T" then
               Target := +Value;
            elsif A = "-I" then
               Includes.Append (Dirs.Full_Name (Value));
            elsif A = "-gen" then
               Gen_Dir := +Value;
            elsif A = "-g" then
               Debug := True;
               Opt := +"-O0";
            elsif A in "-O0" | "-O1" | "-O2" | "-O3" | "-Os" then
               Opt := +A;
            elsif A = "-console" then
               Subsystem := +"-mconsole";
            elsif A = "-windows" then
               Subsystem := +"-mwindows";
            elsif A = "-f" then
               Force := True;
            elsif A = "-v" then
               Verbose := True;
            elsif Starts (A, "-gnat") then
               Ada_Flags.Append (A);
            elsif Starts (A, "-I") then
               Includes.Append (Dirs.Full_Name (A (A'First + 2 .. A'Last)));
            elsif Starts (A, "-L") and then A'Length > 2 then
               Link_Args.Append ("-L" & Dirs.Full_Name (A (A'First + 2 .. A'Last)));
            elsif Starts (A, "-l") or else Starts (A, "-Wl,") or else A = "-static" then
               Link_Args.Append (A);
            elsif Starts (A, "-") then
               raise Usage_Error with "unknown option " & A;
            elsif Ends (A, ".adb") then
               if Prog /= "" then
                  raise Usage_Error with "one program at a time: " & A;
               end if;
               Prog := +Dirs.Full_Name (A);
            elsif Ends (A, ".c") then
               C_Files.Append (Dirs.Full_Name (A));
            elsif Ends (A, ".o") or else Ends (A, ".a") then
               Link_Args.Append (Dirs.Full_Name (A));
            else
               raise Usage_Error with "what is " & A & "?";
            end if;
         end;
         I := I + 1;
      end loop;

      if Prog = "" then
         raise Usage_Error with "no program";
      elsif not Dirs.Exists (-Prog) then
         raise Usage_Error with "no file " & (-Prog);
      end if;
   end Read_Arguments;

   -----------------
   -- Read_Target --
   -----------------

   --  Lines of key = value; # starts a comment line; ${home} is gxAda's folder.
   --    triple   the target's triple        sysroot   its headers and libraries
   --    suffix   programs' (.exe)           link      one option for the link, each on its line
   --    c        one option for C files, each on its line
   --    aesxcl   as link, for programs that use AESXCL

   procedure Read_Target is
      Name : constant String := -Home & "/targets/" & (-Target) & ".cfg";
      F    : File_Type;

      function Expand (S : String) return String;
      function Expand (S : String) return String is
         Mark : constant String := "${home}";
         P    : constant Natural := Index (S, Mark);
      begin
         return (if P = 0 then S
                 else S (S'First .. P - 1) & (-Home)
                      & Expand (S (P + Mark'Length .. S'Last)));
      end Expand;

   begin
      if not Dirs.Exists (Name) then
         raise Usage_Error with "no target " & (-Target) & " (" & Name & ")";
      end if;
      Open (F, In_File, Name);
      while not End_Of_File (F) loop
         declare
            L  : constant String := Trim (Get_Line (F), Ada.Strings.Both);
            Eq : constant Natural := Index (L, "=");
         begin
            if L /= "" and then L (L'First) /= '#' then
               if Eq = 0 then
                  raise Usage_Error with Name & ": no '=' in: " & L;
               end if;
               declare
                  K : constant String := Trim (L (L'First .. Eq - 1), Ada.Strings.Both);
                  V : constant String :=
                    Expand (Trim (L (Eq + 1 .. L'Last), Ada.Strings.Both));
               begin
                  if K = "triple" then
                     Triple := +V;
                  elsif K = "sysroot" then
                     Sysroot := +V;
                  elsif K = "suffix" then
                     Exe_Suffix := +V;
                  elsif K = "link" then
                     Target_Link.Append (V);
                  elsif K = "c" then
                     Target_C.Append (V);
                  elsif K = "aesxcl" then
                     Target_Aesxcl.Append (V);
                  else
                     raise Usage_Error with Name & ": unknown key " & K;
                  end if;
               end;
            end if;
         end;
      end loop;
      Close (F);
   end Read_Target;

   ---------
   -- Run --
   ---------

   procedure Run (Program : String; Args : Vector; Output : String := "") is
      List : OS.Argument_List (1 .. Natural (Args.Length));
      Ok   : Boolean;
      Code : Integer := 0;
   begin
      if Verbose then
         Put (Standard_Error, Program);
         for A of Args loop
            Put (Standard_Error, " " & A);
         end loop;
         New_Line (Standard_Error);
      end if;
      for I in List'Range loop
         List (I) := new String'(Args (I));
      end loop;
      if not Dirs.Exists (Program) then
         raise Step_Failed with "missing " & Program;
      end if;
      if Output = "" then
         Code := OS.Spawn (Program, List);
      else
         OS.Spawn (Program, List, Output, Ok, Code, Err_To_Out => False);
         if not Ok then
            raise Step_Failed with "cannot write " & Output;
         end if;
      end if;
      for A of List loop
         OS.Free (A);
      end loop;
      if Code /= 0 then
         raise Step_Failed with "";     --  the program has said why
      end if;
   end Run;

   -----------
   -- Build --
   -----------

   procedure Build is
      Base  : constant String := Dirs.Base_Name (-Prog);
      Here  : constant String := Dirs.Containing_Directory (-Prog);
      Rts   : constant String := "--RTS=" & (-Home) & "/rts/" & (-Target);
      Tgt   : constant String := "--target=" & (-Triple);
      Ax    : constant String := -Home & "/aesxcl/";     --  AESXCL's units, libraries, run files
      Args  : Vector;
      Objs  : Vector;
      Libs  : Vector;
      Has_Aesxcl : Boolean := False;

      procedure Add_Includes (Dash : String);
      procedure Add_Includes (Dash : String) is
      begin
         Args.Append (Dash & Here);
         for D of Includes loop
            Args.Append (Dash & D);
         end loop;
         Args.Append (Dash & Ax & "ada");
         if Dirs.Exists (Ax & (-Target) & "/ada") then
            Args.Append (Dash & Ax & (-Target) & "/ada");
         end if;
      end Add_Includes;

      procedure Copy_Run_Files (From, To : String);
      --  What is in From, folders too, where To has it not or has another
      procedure Copy_Run_Files (From, To : String) is
         use type Ada.Calendar.Time, Dirs.File_Size, Dirs.File_Kind;
         S : Dirs.Search_Type;
         E : Dirs.Directory_Entry_Type;
      begin
         Dirs.Create_Path (To);
         Dirs.Start_Search (S, From, "");
         while Dirs.More_Entries (S) loop
            Dirs.Get_Next_Entry (S, E);
            declare
               Name : constant String := Dirs.Simple_Name (E);
               Src  : constant String := Dirs.Full_Name (E);
               Dst  : constant String := To & "/" & Name;
            begin
               if Name in "." | ".." then
                  null;
               elsif Dirs.Kind (E) = Dirs.Directory then
                  Copy_Run_Files (Src, Dst);
               elsif not Dirs.Exists (Dst)
                 or else Dirs.Size (Dst) /= Dirs.Size (Src)
                 or else Dirs.Modification_Time (Dst) < Dirs.Modification_Time (Src)
               then
                  if Verbose then
                     Put_Line (Standard_Error, "copy " & Src & " " & Dst);
                  end if;
                  Dirs.Copy_File (Src, Dst);
               end if;
            end;
         end loop;
         Dirs.End_Search (S);
      end Copy_Run_Files;

   begin
      if Gen_Dir = "" then
         Gen_Dir := +(Here & "/gen/" & Base & "/" & (-Target));
      end if;
      Gen_Dir := +Dirs.Full_Name (-Gen_Dir);
      Dirs.Create_Path (-Gen_Dir);
      if Out_File = "" then
         Out_File := +(Here & "/" & Base & (-Exe_Suffix));
      end if;
      Out_File := +Dirs.Full_Name (-Out_File);

      --  Compile what changed

      Args := ["-q", "-c", "-s", "-D", -Gen_Dir];
      if Force then
         Args.Append ("-f");
      end if;
      Args.Append ("-j0");
      Args.Append (Rts);
      Args.Append ("--GCC=llvm-gcc");     --  by name: gnatmake splits a path at its spaces
      Add_Includes ("-I");
      Args.Append (-Prog);
      Args.Append ("-cargs");
      Args.Append (Tgt);
      Args.Append (-Opt);
      Args.Append ("-gnat2022");
      Args.Append ("-gnatef");
      if Debug then
         Args.Append ("-g");
         Args.Append ("-gnata");
      end if;
      for F of Ada_Flags loop
         Args.Append (F);
      end loop;
      Run (Tool ("llvm-gnatmake"), Args);

      --  Bind: the main program's start-up code, and the list of objects

      declare
         Bound     : constant String := "b__" & Base;
         Obj_List  : constant String := -Gen_Dir & "/objects.txt";
         Lib_List  : constant String := -Gen_Dir & "/linker.txt";
         F         : File_Type;
      begin
         Args := [Rts];
         Add_Includes ("-I");
         Args.Append ("-aO" & (-Gen_Dir));
         Args.Append ("-x");
         Args.Append ("-O=" & Obj_List);
         Args.Append ("-K");
         Args.Append ("-o");
         Args.Append (Bound & ".adb");
         Args.Append (-Gen_Dir & "/" & Base & ".ali");
         Dirs.Set_Directory (-Gen_Dir);
         Run (Tool ("llvm-gnatbind"), Args, Lib_List);

         Args := ["-c", Tgt, Rts, "-gnatA", "-gnatWb", "-gnatiw", "-gnatws"];
         if Debug then
            Args.Append ("-g");
         end if;
         Args.Append (Bound & ".adb");
         Args.Append ("-o");
         Args.Append (Bound & ".o");
         Run (Tool ("llvm-gcc"), Args);

         Objs.Append (-Gen_Dir & "/" & Bound & ".o");
         Open (F, In_File, Obj_List);
         while not End_Of_File (F) loop
            declare
               L : constant String := Trim (Get_Line (F), Ada.Strings.Both);
            begin
               if L /= "" then
                  Objs.Append (L);
               end if;
            end;
         end loop;
         Close (F);

         --  Pragma Linker_Options' and the runtime's libraries

         Open (F, In_File, Lib_List);
         while not End_Of_File (F) loop
            declare
               L : constant String := Trim (Get_Line (F), Ada.Strings.Both);
            begin
               if L /= "" and then L /= "LINKER OPTION LIST" then
                  Libs.Append (L);      --  an option, or an object's or a library's file name
                  Has_Aesxcl := Has_Aesxcl or else L = "-laesxcl";
               end if;
            end;
         end loop;
         Close (F);
      end;

      --  The program's C files

      for C of C_Files loop
         declare
            Obj : constant String := -Gen_Dir & "/c_" & Dirs.Base_Name (C) & ".o";
         begin
            Args := ["-c", Tgt, "--sysroot=" & (-Sysroot), "-std=gnu11", -Opt];
            if Debug then
               Args.Append ("-g");
            end if;
            for O of Target_C loop
               Args.Append (O);
            end loop;
            Add_Includes ("-I");
            Args.Append (C);
            Args.Append ("-o");
            Args.Append (Obj);
            Run (Tool ("clang"), Args);
            Objs.Append (Obj);
         end;
      end loop;

      --  Link

      if Has_Aesxcl then
         if not Dirs.Exists (Ax & (-Target)) then
            raise Step_Failed with "AESXCL is not here for " & (-Target);
         elsif Subsystem = "" then
            Subsystem := +"-mwindows";
         end if;
      end if;
      Args := [Tgt, "--sysroot=" & (-Sysroot), "-fuse-ld=lld", "-o", -Out_File];
      if Debug then
         Args.Append ("-g");
      end if;
      if Subsystem /= "" and then Index (-Target, "windows") = 1 then
         Args.Append (-Subsystem);
      end if;
      for O of Objs loop
         Args.Append (O);
      end loop;
      for L of Link_Args loop
         Args.Append (L);
      end loop;
      if Has_Aesxcl then
         Args.Append ("-L" & Ax & (-Target) & "/lib");
         Args.Append ("-L" & Ax & (-Target) & "/run");
         for L of Target_Aesxcl loop
            Args.Append (L);
         end loop;
      end if;
      for L of Libs loop
         Args.Append (L);
      end loop;
      for L of Target_Link loop
         Args.Append (L);
      end loop;
      Run (Tool ("clang"), Args);
      if Has_Aesxcl and then Dirs.Exists (Ax & (-Target) & "/run") then     --  (GemX has AESXCL itself)
         Copy_Run_Files (Ax & (-Target) & "/run", Dirs.Containing_Directory (-Out_File));
      end if;
   end Build;

begin
   Home := +Dirs.Containing_Directory
     (Dirs.Containing_Directory
        (OS.Normalize_Pathname (OS.Locate_Exec_On_Path (Command_Name).all)));
   if Argument_Count = 0 then
      Usage;
      Set_Exit_Status (2);
      return;
   end if;
   Read_Arguments;
   Read_Target;

   --  The tools start each other (gnatmake llvm-gcc, clang lld): theirs come first

   OS.Setenv
     ("PATH", -Home & "/libexec/bin" & OS.Path_Separator & OS.Getenv ("PATH").all);
   Build;
exception
   when E : Usage_Error =>
      Put_Line (Standard_Error, "gxada: " & Ada.Exceptions.Exception_Message (E));
      Set_Exit_Status (2);
   when E : Step_Failed =>
      if Ada.Exceptions.Exception_Message (E) /= "" then
         Put_Line (Standard_Error, "gxada: " & Ada.Exceptions.Exception_Message (E));
      end if;
      Set_Exit_Status (1);
   when E : Ada.Directories.Name_Error | Ada.Directories.Use_Error
     | Ada.Text_IO.Name_Error | Ada.Text_IO.Use_Error =>
      Put_Line (Standard_Error, "gxada: " & Ada.Exceptions.Exception_Message (E));
      Set_Exit_Status (1);
end Gxada;
