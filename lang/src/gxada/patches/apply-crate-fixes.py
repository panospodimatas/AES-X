# Compiler faults found with the Alire crates (lang/doc/gxada.md). Run: py apply-crate-fixes.py SRC/gnat-llvm/llvm-interface
import sys
from pathlib import Path
R = Path(sys.argv[1])

def fix(name, old, new):
    p = R / name; b = p.read_bytes(); crlf = b'\r\n' in b; s = b.decode('latin-1').replace('\r\n', '\n')
    if new in s: print(name, 'already done'); return
    if s.count(old) != 1: sys.exit(f'{name}: the place to change is not there exactly once')
    s = s.replace(old, new); p.write_bytes((s.replace('\n', '\r\n') if crlf else s).encode('latin-1')); print(name, 'changed')

# 1. A bound written with an expanded name (procedure P (A : Arr) ... P.A'First): the prefix P is only a scope. It was noted
#    as an uplevel reference to P itself, which broke P's formals: the compiler crashed or never ended.
fix('gnat_src/exp_unst.adb', '''                              Callee => Enclosing_Subprogram (Entity (N)));
                        end if;

                     --  N_Function_Call is handled later
''', '''                              Callee => Enclosing_Subprogram (Entity (N)));
                        end if;

                        --  The prefix of an expanded name is only a scope

                        if Nkind (N) = N_Expanded_Name then
                           return Skip;
                        end if;

                     --  N_Function_Call is handled later
''')

# 2. -g with an array bound that has a constant outside 32 bits: Constraint_Error in the compiler
fix('gnatllvm-records-debug.adb', '''         Int_Val : constant Int := UI_To_Int (Val);

      begin
         if Int_Val < 0 then
            Expression.Append (DW_OP_consts);
         else
            Expression.Append (DW_OP_constu);
         end if;

         Expression.Append (uint64_t (Int_Val));
      end Const;
''', '''         Two_64 : constant Uint := Uint_2 ** Int (64);

      begin
         if Val >= Uint_0 and then Val < Two_64 then
            Expression.Append (DW_OP_constu);
            Expression.Append (uint64_t (UI_To_ULL (Val)));

         elsif Val < Uint_0 and then Val >= -(Uint_2 ** Int (63)) then
            Expression.Append (DW_OP_consts);
            Expression.Append (uint64_t (UI_To_ULL (Val + Two_64)));

         else
            Could_Not_Convert := True;
         end if;
      end Const;
''')

# 3. -Og (optimize, but keep debugging good), as clang has it: the same as -O1
fix('gnatllvm-codegen.adb', '''            when '1' =>
               Code_Gen_Level := Code_Gen_Level_Less;
''', '''            when '1' | 'g' =>
               Code_Gen_Level := Code_Gen_Level_Less;
''')

# 4. __gnat_malloc was said never to raise, so a handler of Storage_Error around "new" was passed over
fix('gnatllvm-builtins.adb', '''                 (if Emit_C then Void_Ptr_MD else Address_MD)),
              (if Emit_C then A_Char_GL_Type else Address_GL_Type));
      end if;

      return Default_Alloc_Fn;
''', '''                 (if Emit_C then Void_Ptr_MD else Address_MD)),
              (if Emit_C then A_Char_GL_Type else Address_GL_Type),
              Can_Throw => True);
      end if;

      return Default_Alloc_Fn;
''')

# 5. A case statement's "others" was made from the front end's list of its values, which GCC's back end does not use and
#    which is wrong in a generic instance (the whole type): the wrong branch was taken. "others" is always the last resort.
fix('gnatllvm-conditionals.adb', '''         --  If this alternative has an N_Others_Choice, there is a
         --  possibility it may not have any Others_Discrete_Choices (e.g.,
         --  if it was added by the front end). If so, it means we don't
         --  have the list of its choices, so it must remain the default.

         if Nkind (First (Discrete_Choices (Alt))) = N_Others_Choice
           and then No (Others_Discrete_Choices
                          (First (Discrete_Choices (Alt))))
         then
''', '''         --  If this alternative has an N_Others_Choice, it must remain the
         --  default: its Others_Discrete_Choices may be missing, and in a
         --  generic instance may even cover the whole type.

         if Nkind (First (Discrete_Choices (Alt))) = N_Others_Choice then
''')

# 6. A parameter whose type comes from a "limited with", used in a nested procedure, was refused: the compiler's own
#    'Address (exp_unst.adb) met the rule that is meant for the program's
fix('gnat_src/sem_attr.adb', '''         elsif Is_Entity_Name (P)
           and then Is_Formal (Entity (P))
           and then Is_Incomplete_Type (Etype (Etype (P)))
         then
            Error_Attr_P
''', '''         elsif Comes_From_Source (N)
           and then Is_Entity_Name (P)
           and then Is_Formal (Entity (P))
           and then Is_Incomplete_Type (Etype (Etype (P)))
         then
            Error_Attr_P
''')
