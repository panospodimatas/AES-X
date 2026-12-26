# Debug information that LLDB shows (lang/doc/gxada.md). Run: py apply-debug-lldb.py SRC/gnat-llvm/llvm-interface
import sys
from pathlib import Path
R = Path(sys.argv[1])

def fix(name, old, new):
    p = R / name; b = p.read_bytes(); crlf = b'\r\n' in b; s = b.decode('latin-1').replace('\r\n', '\n')
    if new in s if new else old not in s: print(name, 'already done'); return
    if s.count(old) != 1: sys.exit(f'{name}: the place to change is not there exactly once: {old[:60]!r}')
    s = s.replace(old, new); p.write_bytes((s.replace('\n', '\r\n') if crlf else s).encode('latin-1')); print(name, 'changed')

D = 'gnatllvm-debuginfo.adb'

# 1. The language. LLDB has no type system for Ada: with DW_LANG_Ada95 it shows no variable at all. The debug
#    information's types are C's (records, enumerations, arrays, pointers), so it is marked as C.
fix(D, '''           ((if   Ada_Version = Ada_83 then DWARF_Source_Language_Ada_83
             else DWARF_Source_Language_Ada_95),
''', '''           (DWARF_Source_Language_C99,
            --  (LLDB shows no variables of a language it does not know)
''')

fix(D, 'with Opt;        use Opt;\nwith Sem_Aux;    use Sem_Aux;\n', 'with Nlists;     use Nlists;\nwith Sem_Aux;    use Sem_Aux;\nwith Sem_Eval;   use Sem_Eval;\n')

# 2. A range type or subtype (Natural, "type Percent is range 0 .. 100") was a DW_TAG_subrange_type, which LLDB does
#    not read outside an array: now a name for its base type, or an integer when it is stored in another size.
fix(D, '''                        Result := Create_Subrange_Type
                          (DI_Builder, Get_Scope_For (TE),
                           Get_Possibly_Local_Name (TE),
                           Get_Debug_File_Node (Get_Source_File_Index (S)),
                           Get_Logical_Line_Number (S), Size, Align,
                           DI_Flag_Zero, Is_Unsigned_Type (TE),
                           Base_Type_Data, Low_Cst, High_Cst,
                           No_Metadata_T,
                           (if Has_Biased_Representation (TE)
                            then Low_Cst
                            else No_Metadata_T));
''', '''                        if not Is_Modular_Integer_Type (TE)
                          and then Type_Is_Sized
                                     (+Type_Of (Primitive_GL_Type (Full_BT)))
                          and then Get_Type_Size
                                     (Type_T'(+Type_Of
                                        (Primitive_GL_Type (Full_BT)))) /= Size
                        then
                           Result :=
                             Create_Basic_Type
                               (DI_Builder, Name, Name,
                                Get_Debug_File_Node
                                  (Get_Source_File_Index (S)),
                                Get_Physical_Line_Number (S),
                                Get_Scope_For (TE), Size,
                                (if Is_Unsigned_Type (TE) then DW_ATE_Unsigned
                                 elsif Size = 8 then DW_ATE_Signed_Char
                                 else DW_ATE_Signed),
                                DI_Flag_Zero);
                        elsif Get_Possibly_Local_Name (TE) = "" then
                           Result := Base_Type_Data;
                        else
                           Result :=
                             DI_Builder_Create_Typedef
                               (Base_Type_Data,
                                Get_Possibly_Local_Name (TE),
                                Get_Debug_File_Node
                                  (Get_Source_File_Index (S)),
                                Get_Physical_Line_Number (S),
                                Get_Scope_For (TE), Align);
                        end if;
''')
fix(D, '''                     Low_Cst : constant Metadata_T :=
                        (if Present (Low)
                         then Const_64_As_Metadata (Low)
                         else No_Metadata_T);
''', '')
fix(D, '''                     High_Cst : constant Metadata_T :=
                        (if Present (High)
                         then Const_64_As_Metadata (High)
                         else No_Metadata_T);
''', '')

# 3. A pointer to an unconstrained array (access String) gets GNAT's name for it, STRING___XUP, so that a debugger's
#    script can show its text (gxada_lldb.py)
fix(D, '''      return DI_Create_Struct_Type
        (No_Metadata_T, "",
         Get_Debug_File_Node (Get_Source_File_Index (S)),
         Get_Physical_Line_Number (S), Offset, Align, DI_Flag_Zero,
         No_Metadata_T, Field_MDs, 0, No_Metadata_T, "");

   end Create_Fat_Pointer_Type_Data_From_Array;
''', '''      return DI_Create_Struct_Type
        (No_Metadata_T, Get_Name (Full_Etype (GT)) & "___XUP",
         Get_Debug_File_Node (Get_Source_File_Index (S)),
         Get_Physical_Line_Number (S), Offset, Align, DI_Flag_Zero,
         No_Metadata_T, Field_MDs, 0, No_Metadata_T, "");

   end Create_Fat_Pointer_Type_Data_From_Array;
''')

# 4. Without optimization a parameter, a constant and a loop's variable were described by the register they came in,
#    which is soon used for something else: they are now kept in memory for the debugger, and so is the address of
#    what is passed by reference. A String or another array whose length is known only when it runs is described as an
#    array of that length: LLDB shows its text.
fix(D, '''   procedure Create_Local_Variable_Debug_Data
     (E : Entity_Id; V : GL_Value; Arg_Num : Nat := 0)
   is
      GT        : constant GL_Type    := Related_Type (V);
      Type_Data : constant Metadata_T := Create_Type_Data (V);
      Name      : constant String     := Get_Unqualified_Name (E);
      Var_Data  : Metadata_T          := Get_Debug_Metadata (E);
      Flags     : constant DI_Flags_T :=
         (if Comes_From_Source (E)
          then DI_Flag_Zero
          else DI_Flag_Artificial);

   begin
      if Emit_Full_Debug_Info and then Present (Type_Data)
''', '''   procedure Create_Local_Variable_Debug_Data
     (E : Entity_Id; V : GL_Value; Arg_Num : Nat := 0)
   is
      GT        : constant GL_Type    := Related_Type (V);
      Type_Data : Metadata_T          := Create_Type_Data (V);
      Name      : constant String     := Get_Unqualified_Name (E);
      Var_Data  : Metadata_T          := Get_Debug_Metadata (E);
      Flags     : constant DI_Flags_T :=
         (if Comes_From_Source (E)
          then DI_Flag_Zero
          else DI_Flag_Artificial);
      In_Memory : constant Boolean    :=
        Emit_Full_Debug_Info and then not Emit_C and then Code_Opt_Level = 0;
      Data      : GL_Value            := V;

      procedure Insert_Spilled_Declare
        (Builder : DI_Builder_T; Val : Value_T; Var, Loc : Metadata_T;
         Block   : Basic_Block_T; Deref : LLVM_Bool)
        with Import, Convention => C,
             External_Name => "Insert_Spilled_Declare";
      function Create_Counted_Subrange
        (Builder : DI_Builder_T; Count : Metadata_T) return Metadata_T
        with Import, Convention => C,
             External_Name => "Create_Counted_Subrange";

      function Is_In_Function
        (Val : Value_T; Block : Basic_Block_T) return LLVM_Bool
        with Import, Convention => C, External_Name => "Is_In_Function";

      function At_Hand (N : Node_Id) return Boolean;
      --  True if bound N can be computed here. The bounds of a parameter's
      --  type may be variables of a subprogram around this one.

      function Bounds_At_Hand (TE : Array_Kind_Id) return Boolean;
      --  Likewise for all the bounds of constrained type TE

      function At_Hand (N : Node_Id) return Boolean is
      begin
         if Nkind (N) in N_Subexpr and then Compile_Time_Known_Value (N) then
            return True;
         end if;

         case Nkind (N) is
            when N_Identifier | N_Expanded_Name =>
               if Ekind (Entity (N)) not in E_Constant | E_Variable
                                          | Formal_Kind
               then
                  return False;
               end if;

               declare
                  Val : constant GL_Value := Get_Value (Entity (N));
               begin
                  return Present (Val)
                    and then Is_In_Function (+Val, Get_Insert_Block) /= 0;
               end;

            when N_Binary_Op =>
               return At_Hand (Left_Opnd (N))
                 and then At_Hand (Right_Opnd (N));

            when N_Unary_Op =>
               return At_Hand (Right_Opnd (N));

            when N_Type_Conversion | N_Unchecked_Type_Conversion
              | N_Qualified_Expression
            =>
               return At_Hand (Expression (N));

            when N_Attribute_Reference =>
               return Attribute_Name (N) in
                        Name_First | Name_Last | Name_Length
                 and then not Is_Non_Empty_List (Expressions (N))
                 and then At_Hand (Prefix (N));

            when others =>
               return False;
         end case;
      end At_Hand;

      function Bounds_At_Hand (TE : Array_Kind_Id) return Boolean is
         Index  : Opt_N_Is_Index_Id := First_Index (TE);
         Limits : Node_Id;

      begin
         while Present (Index) loop
            Limits := Simplify_Range (Index);
            if not At_Hand (Low_Bound (Limits))
              or else not At_Hand (High_Bound (Limits))
            then
               return False;
            end if;

            Next_Index (Index);
         end loop;

         return True;
      end Bounds_At_Hand;

      function Counted_Array_Type return Metadata_T;
      --  The type of V, an array whose length is known only when it runs:
      --  an array with a variable of ours for each dimension's length

      function Counted_Array_Type return Metadata_T is
         TE      : constant Array_Kind_Id := Full_Etype (GT);
         Comp_GT : constant GL_Type       := Full_Component_GL_Type (GT);
         Comp_MD : constant Metadata_T    := Create_Type_Data (Comp_GT);
         Ranges  : Metadata_Array (0 .. Number_Dimensions (TE) - 1);
         Size_MD : constant Metadata_T    :=
           DI_Create_Basic_Type ("__gxada_length", 64, DW_ATE_Signed,
                                 DI_Flag_Zero);
         Length  : GL_Value;
         Var     : Metadata_T;

      begin
         for J in Ranges'Range loop
            Length := Get_Array_Length (TE, J, V);
            Var    :=
              DI_Create_Auto_Variable
                (Current_Debug_Scope, Name & "__length" & To_String (J),
                 Get_Debug_File_Node (Get_Source_File_Index (Sloc (E))),
                 Get_Physical_Line_Number (Sloc (E)), Size_MD, True,
                 DI_Flag_Artificial, 0);
            Insert_Spilled_Declare
              (DI_Builder, +Length, Var, Create_Location (E),
               Get_Insert_Block, 0);
            Ranges (J) := Create_Counted_Subrange (DI_Builder, Var);
         end loop;

         return Create_Array_Type_With_Name
           (DI_Builder, No_Metadata_T, "", No_Metadata_T, 0, 0, 0, Comp_MD,
            No_Metadata_T, Ranges);
      end Counted_Array_Type;

   begin
      if In_Memory and then Comes_From_Source (E) and then No (Var_Data)
        and then not Is_Data (V) and then not Is_A_Global_Variable (V)
        and then Is_Array_Type (Full_Etype (GT))
        and then not Is_Packed_Array_Impl_Type (Full_Etype (GT))
        and then (Is_Unconstrained_Array (GT) or else Is_Nonnative_Type (GT))
        and then not Is_Nonnative_Type (Full_Component_GL_Type (GT))
        and then (if Is_Constrained (Full_Etype (GT))
                  then Bounds_At_Hand (Full_Etype (GT))
                  else Relationship (V) in Fat_Pointer | Thin_Pointer
                                         | Reference_To_Bounds_And_Data)
      then
         Type_Data := Counted_Array_Type;
         Data      := Get (V, Reference);
      end if;

      if Emit_Full_Debug_Info and then Present (Type_Data)
''')
fix(D, '''         if Is_Data (V) then
            if Get_Type_Size (V) /= Nat (0) then
''', '''         if In_Memory and then Comes_From_Source (E) then
            if not Is_Data (Data) or else Get_Type_Size (Data) /= Nat (0) then
               Insert_Spilled_Declare
                 (DI_Builder, +Data, Var_Data, Create_Location (E),
                  Get_Insert_Block,
                  (if Is_Data (Data)
                     or else Relationship (Data) = Fat_Pointer
                   then 0 else 1));
            end if;
         elsif Is_Data (V) then
            if Get_Type_Size (V) /= Nat (0) then
''')
fix('llvm_wrapper.cc', '''extern "C" MDNode *Create_Array_Type_With_Name(
''', '''/* gxAda: a variable's value (or, Deref, its address) kept in memory of the function, for the debugger; an object that
   has its place in the function already is declared where it is */
extern "C" void Insert_Spilled_Declare(LLVMDIBuilderRef Builder,
                                       LLVMValueRef Val, LLVMMetadataRef Var,
                                       LLVMMetadataRef Loc,
                                       LLVMBasicBlockRef Block,
                                       LLVMBool Deref) {
  Value *V = unwrap(Val);
  BasicBlock *BB = unwrap(Block);
  DIBuilder *DIB = unwrap(Builder);
  DILocation *DL = unwrap<DILocation>(Loc);
  auto *AI = dyn_cast<AllocaInst>(V);
  if (!(Deref && AI && AI->isStaticAlloca())) {
    BasicBlock &Entry = BB->getParent()->getEntryBlock();
    IRBuilder<> EB(&Entry, Entry.begin());
    EB.SetCurrentDebugLocation(DL);  // GNAT's builder takes it from here
    AI = EB.CreateAlloca(V->getType());
    IRBuilder<> SB(BB);
    SB.SetCurrentDebugLocation(DL);
    SB.CreateStore(V, AI);
  } else {
    Deref = false;
  }
  DIExpression *Expr = Deref ? DIB->createExpression({dwarf::DW_OP_deref})
                             : DIB->createExpression();
  DIB->insertDeclare(AI, unwrap<DILocalVariable>(Var), Expr, DL, BB);
}

/* gxAda: V is a constant, or of the function that Block is in */
extern "C" LLVMBool Is_In_Function(LLVMValueRef V, LLVMBasicBlockRef Block) {
  Function *F = unwrap(Block)->getParent();
  if (auto *I = dyn_cast<Instruction>(unwrap(V)))
    return I->getFunction() == F;
  if (auto *A = dyn_cast<Argument>(unwrap(V)))
    return A->getParent() == F;
  return true;
}

extern "C" MDNode *Create_Counted_Subrange(LLVMDIBuilderRef Builder,
                                           LLVMMetadataRef Count) {
  return unwrap(Builder)->getOrCreateSubrange(unwrap(Count), nullptr, nullptr,
                                              nullptr);
}

extern "C" MDNode *Create_Array_Type_With_Name(
''')

# 5. Fixed point types are integers in a unit of their own: the unit is in a name between (XF_1_100: hundredths), from which
#    gxada_lldb.py shows the value; LLDB does not know DWARF's fixed point types
fix(D, '''         when Fixed_Point_Kind => Fixed_Point : declare
            Small : constant Ureal := Small_Value (TE);
            Base : constant Int := Rbase (Small);
            Numer : constant Uint := Numerator (Small);
            Denom : constant Uint := Denominator (Small);
         begin
            if Numer = 1 and then (Base = 2 or Base = 10) then
               begin
                  if Base = 2 then
                     Result := Create_Binary_Fixed_Point_Type
                       (DI_Builder, Get_Possibly_Local_Name (TE), Name,
                        Get_Debug_File_Node (Get_Source_File_Index (S)),
                        Get_Physical_Line_Number (S), Get_Scope_For (TE),
                        Size, Align, Is_Unsigned_Type (TE), -(+Denom));
                  else
                     Result := Create_Decimal_Fixed_Point_Type
                       (DI_Builder, Get_Possibly_Local_Name (TE), Name,
                        Get_Debug_File_Node (Get_Source_File_Index (S)),
                        Get_Physical_Line_Number (S), Get_Scope_For (TE),
                        Size, Align, Is_Unsigned_Type (TE), -(+Denom));
                  end if;
               end;
            else
               Result := Create_Rational_Fixed_Point_Type (
                 DI_Builder, Get_Possibly_Local_Name (TE), Name,
                 Get_Debug_File_Node (Get_Source_File_Index (S)),
                 Get_Physical_Line_Number (S), Get_Scope_For (TE),
                 Size, Align, Is_Unsigned_Type (TE),
                 Constant_As_Metadata (Norm_Num (Small)),
                 Constant_As_Metadata (Norm_Den (Small)));
            end if;
         end Fixed_Point;
''', '''         when Fixed_Point_Kind => Fixed_Point : declare
            Small  : constant Ureal      := Small_Value (TE);
            Stored : constant Metadata_T :=
              DI_Builder_Create_Typedef
                (Create_Basic_Type
                   (DI_Builder, Name, Name,
                    Get_Debug_File_Node (Get_Source_File_Index (S)),
                    Get_Physical_Line_Number (S), Get_Scope_For (TE),
                    Size, DW_ATE_Signed, DI_Flag_Zero),
                 "XF_" & UI_Image (Norm_Num (Small), Decimal) & "_"
                   & UI_Image (Norm_Den (Small), Decimal),
                 Get_Debug_File_Node (Get_Source_File_Index (S)),
                 Get_Physical_Line_Number (S), Get_Scope_For (TE), Align);
            Own    : constant String     := Get_Possibly_Local_Name (TE);
         begin
            Result :=
              (if Own = "" then Stored
               else DI_Builder_Create_Typedef
                      (Stored, Own,
                       Get_Debug_File_Node (Get_Source_File_Index (S)),
                       Get_Physical_Line_Number (S), Get_Scope_For (TE),
                       Align));
         end Fixed_Point;
''')

# 6. Characters were DW_ATE_unsigned_char, as an 8-bit integer is for LLDB: Character is now C's char (an array of them is a
#    text, and an 8-bit integer can be shown as a number), Wide_ and Wide_Wide_Character are DW_ATE_UTF of their size
fix(D, '''                  Result := Create_Basic_Type
                    (DI_Builder, Get_Possibly_Local_Name (TE), Name,
                     Get_Debug_File_Node (Get_Source_File_Index (S)),
                     Get_Physical_Line_Number (S), Get_Scope_For (TE),
                     Size, DW_ATE_Unsigned_Char, DI_Flag_Zero);
''', '''                  if Size = 8 then
                     Result :=
                       DI_Create_Basic_Type
                         ("char", Size, DW_ATE_Signed_Char, DI_Flag_Zero);
                     if Get_Possibly_Local_Name (TE) /= "" then
                        Result :=
                          DI_Builder_Create_Typedef
                            (Result, Get_Possibly_Local_Name (TE),
                             Get_Debug_File_Node (Get_Source_File_Index (S)),
                             Get_Physical_Line_Number (S), Get_Scope_For (TE),
                             Align);
                     end if;
                  else
                     Result := DI_Create_Basic_Type
                       (Name, Size, DWARF_Type_Encoding_T'(16#10#),
                        DI_Flag_Zero);
                  end if;
''')

# 7. The parts of a variant record: they are in a DW_TAG_variant_part, which LLDB leaves out. Each variant's
#    components are now the record's own, at their places; the discriminant tells which have a meaning.
fix('gnatllvm-records-debug.adb', '''               end if;
            end if;
         end;
      end if;

      declare
         Members : Metadata_Array (Members_To_Update.First_Index
''', '''               end if;
            end if;
         end;
      elsif RI.Variants /= null then
         for First of
           Record_Info_Id_Array'(RI.Variants.all & RI.Overlap_Variants.all)
         loop
            if Present (First) then
               for Member of Convert_RI_Chain
                 (M, First, Original_Type, Is_Union, Toplevel_Members,
                  False, True)
               loop
                  Members_To_Update.Append (Member);
               end loop;
            end if;
         end loop;
      end if;

      declare
         Members : Metadata_Array (Members_To_Update.First_Index
''')
fix('gnatllvm-records-debug.adb', '''      --  an LLVM that supports variant parts with multiple members.

      if Types_Can_Have_Multiple_Variant_Members and then RI.Variants /= null
      then
''', '''      --  an LLVM that supports variant parts with multiple members.

      if Types_Can_Have_Multiple_Variant_Members and then Is_Union
        and then RI.Variants /= null
      then
''')

# 8. A signed 8-bit integer: DW_ATE_signed of that size is C's char for LLDB, DW_ATE_signed_char is not
fix(D, '''         when E_Signed_Integer_Type =>
            Result := Create_Basic_Type
              (DI_Builder, Get_Possibly_Local_Name (TE), Name,
               Get_Debug_File_Node (Get_Source_File_Index (S)),
               Get_Physical_Line_Number (S), Get_Scope_For (TE),
               Size, DW_ATE_Signed, DI_Flag_Zero);
''', '''         when E_Signed_Integer_Type =>
            Result := Create_Basic_Type
              (DI_Builder, Get_Possibly_Local_Name (TE), Name,
               Get_Debug_File_Node (Get_Source_File_Index (S)),
               Get_Physical_Line_Number (S), Get_Scope_For (TE),
               Size,
               (if Size = 8 then DW_ATE_Signed_Char else DW_ATE_Signed),
               DI_Flag_Zero);
''')

# 9. Where a nested procedure uses a variable of the one around it, the front end stores the variable's address after its
#    declaration, and gave that the line of the procedure: "step over" went there and back. Now the declaration's.
for old, new in (('''                                 Rhs :=
                                  Make_Attribute_Reference (Loc,
                                    Prefix         =>
                                      New_Occurrence_Of (Ent, Loc),
                                    Attribute_Name => Attr);
''', '''                                 Rhs :=
                                  Make_Attribute_Reference (Sloc (Ins),
                                    Prefix         =>
                                      New_Occurrence_Of (Ent, Sloc (Ins)),
                                    Attribute_Name => Attr);
'''),
                 ('''                                 Asn :=
                                   Make_Assignment_Statement (Loc,
                                     Name       =>
                                       Make_Selected_Component (Loc,
                                         Prefix        =>
                                           New_Occurrence_Of (STJ.ARECn, Loc),
                                         Selector_Name =>
                                           New_Occurrence_Of
                                             (Activation_Record_Component
                                                (Ent),
                                              Loc)),
                                     Expression => Rhs);
''', '''                                 Asn :=
                                   Make_Assignment_Statement (Sloc (Ins),
                                     Name       =>
                                       Make_Selected_Component (Sloc (Ins),
                                         Prefix        =>
                                           New_Occurrence_Of
                                             (STJ.ARECn, Sloc (Ins)),
                                         Selector_Name =>
                                           New_Occurrence_Of
                                             (Activation_Record_Component
                                                (Ent),
                                              Sloc (Ins))),
                                     Expression => Rhs);
''')):
    fix('gnat_src/exp_unst.adb', old, new)
fix('gnat_src/exp_unst.adb', '''                                 Ent : constant Entity_Id  := Node (Elmt);
                                 Loc : constant Source_Ptr := Sloc (Ent);
                                 Dec : constant Node_Id    :=
''',
    '''                                 Ent : constant Entity_Id  := Node (Elmt);
                                 Dec : constant Node_Id    :=
''')

# 10. (GNAT-LLVM's own) "pragma Inspection_Point" in a package, outside its subprograms, made code outside any function: with
#     -g the compiler stopped (ACATS's cxh3002). What it names there is in memory anyway.
fix('gnatllvm-exprs.adb', '''            if Emit_Debug_Info then
               declare
                  Item : Node_Id := First (PAAs);
''', '''            if Emit_Debug_Info and then not Library_Level then
               declare
                  Item : Node_Id := First (PAAs);
''')

# 11. (GNAT-LLVM's own) To make a variable's slot, the builder goes to the subprogram's first block and comes back, and
#     what followed had that block's line until the next statement: "step over" went to the subprogram's line and back.
#     Now the line comes back too.
fix('gnatllvm-helper.ads', '''   procedure Set_Current_Debug_Location (MD : Metadata_T)
     with Pre => Present (MD), Inline;
''', '''   procedure Set_Current_Debug_Location (MD : Metadata_T)
     with Pre => Present (MD), Inline;

   function Get_Current_Debug_Location return Metadata_T;

   procedure Restore_Debug_Location (MD : Metadata_T);
   --  Set the location to one read by the above, if there was one
''')
fix('gnatllvm-helper.adb', '''   end Set_Current_Debug_Location;
''', '''   end Set_Current_Debug_Location;

   --------------------------------
   -- Get_Current_Debug_Location --
   --------------------------------

   function Get_Current_Debug_Location return Metadata_T is
     (Get_Current_Debug_Location_2 (IR_Builder));

   ----------------------------
   -- Restore_Debug_Location --
   ----------------------------

   procedure Restore_Debug_Location (MD : Metadata_T) is
   begin
      if Present (MD) then
         Set_Current_Debug_Location (MD);
      end if;
   end Restore_Debug_Location;
''')
V = 'gnatllvm-variables.adb'
fix(V, 'with GNATLLVM.GLType;            use GNATLLVM.GLType;\n',
    'with GNATLLVM.GLType;            use GNATLLVM.GLType;\nwith GNATLLVM.Helper;            use GNATLLVM.Helper;\n')
fix(V, '''   --------------------------
   -- Maybe_Promote_Alloca --
''', '''   Promoted_From : Metadata_T := No_Metadata_T;
   --  The location before Maybe_Promote_Alloca moved to the entry block

   --------------------------
   -- Maybe_Promote_Alloca --
''')
fix(V, '''      then
         Set_Current_Position (Entry_Block_Allocas);
''', '''      then
         Promoted_From := Get_Current_Debug_Location;
         Set_Current_Position (Entry_Block_Allocas);
''')
fix(V, '''         Entry_Block_Allocas.Instr := +Alloca;
         Position_Builder_At_End (BB);
''', '''         Entry_Block_Allocas.Instr := +Alloca;
         Position_Builder_At_End (BB);
         Restore_Debug_Location (Promoted_From);
''')
B = 'gnatllvm-blocks.adb'
fix(B, 'with GNATLLVM.GLType;       use GNATLLVM.GLType;\n',
    'with GNATLLVM.GLType;       use GNATLLVM.GLType;\nwith GNATLLVM.Helper;       use GNATLLVM.Helper;\n')
fix(B, '''      BI : Block_Info renames Block_Stack.Table (Block_Stack.Last);
      Our_BB : constant Basic_Block_T := Get_Insert_Block;
''', '''      BI : Block_Info renames Block_Stack.Table (Block_Stack.Last);
      Our_BB : constant Basic_Block_T := Get_Insert_Block;
      Loc    : constant Metadata_T    := Get_Current_Debug_Location;
''')
fix(B, '''         BI.Stack_Save := Call (Get_Stack_Save_Fn, (1 .. 0 => <>));
         Position_Builder_At_End (Our_BB);
''', '''         BI.Stack_Save := Call (Get_Stack_Save_Fn, (1 .. 0 => <>));
         Position_Builder_At_End (Our_BB);
         Restore_Debug_Location (Loc);
''')
fix(B, '''      BI     : Block_Info renames Block_Stack.Table (Block_Stack.Last);
      Our_BB : constant Basic_Block_T := Get_Insert_Block;

   begin
      --  If we don't have a 64-bit''', '''      BI     : Block_Info renames Block_Stack.Table (Block_Stack.Last);
      Our_BB : constant Basic_Block_T := Get_Insert_Block;
      Loc    : constant Metadata_T    := Get_Current_Debug_Location;

   begin
      --  If we don't have a 64-bit''')
fix(B, '''      Create_Lifetime_Start (Ptr, Size);
      Position_Builder_At_End (Our_BB);
''', '''      Create_Lifetime_Start (Ptr, Size);
      Position_Builder_At_End (Our_BB);
      Restore_Debug_Location (Loc);
''')
S = 'gnatllvm-subprograms.adb'
fix(S, '''               Current_BB : constant Basic_Block_T := Get_Insert_Block;
            begin
               Set_Current_Position (Entry_Block_Allocas);
               Dummy_Memory := Alloca (IR_Builder, Byte_T, "");
               Position_Builder_At_End (Current_BB);
''', '''               Current_BB : constant Basic_Block_T := Get_Insert_Block;
               Loc        : constant Metadata_T    :=
                 Get_Current_Debug_Location;
            begin
               Set_Current_Position (Entry_Block_Allocas);
               Dummy_Memory := Alloca (IR_Builder, Byte_T, "");
               Position_Builder_At_End (Current_BB);
               Restore_Debug_Location (Loc);
''')
fix(S, '''      Map_Result : GL_Value;
      BB         : Basic_Block_T;
''', '''      Map_Result : GL_Value;
      BB         : Basic_Block_T;
      Loc        : Metadata_T;
''')
fix(S, '''         BB := Get_Insert_Block;
         Set_Current_Position (Entry_Block_Allocas);
''', '''         BB  := Get_Insert_Block;
         Loc := Get_Current_Debug_Location;
         Set_Current_Position (Entry_Block_Allocas);
''')
fix(S, '''            Entry_Block_Allocas := Get_Current_Position;
            Position_Builder_At_End (BB);
''', '''            Entry_Block_Allocas := Get_Current_Position;
            Position_Builder_At_End (BB);
            Restore_Debug_Location (Loc);
''')
