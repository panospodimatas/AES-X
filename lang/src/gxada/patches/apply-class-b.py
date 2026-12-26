# Two legal programs GNAT's front end rejects, found with ACATS's class B tests (lang/doc/gxada.md).
# Run: py apply-class-b.py SRC/gnat-llvm/llvm-interface
import sys
from pathlib import Path
R = Path(sys.argv[1])

def fix(name, old, new):
    p = R / name; b = p.read_bytes(); crlf = b'\r\n' in b; s = b.decode('latin-1').replace('\r\n', '\n')
    if new in s: print(name, 'already done'); return
    if s.count(old) != 1: sys.exit(f'{name}: the place to change is not there exactly once')
    s = s.replace(old, new); p.write_bytes((s.replace('\n', '\r\n') if crlf else s).encode('latin-1')); print(name, 'changed')

# 1. B611011: Post'Class => Obj'Old.I with Obj an access parameter. A dereference was taken only of the bare formal; the old
#    value of a formal and the function's result are of the type too (RM 6.1.1(7)).
fix('gnat_src/sem_prag.adb', '''           and then (not Is_Entity_Name (Prefix (Nod))
                      or else not Is_Formal (Entity (Prefix (Nod))))
         then
''', '''           and then (not Is_Entity_Name (Prefix (Nod))
                      or else not Is_Formal (Entity (Prefix (Nod))))

           --  Formal'Old and Function'Result denote the type as well

           and then not
             (Nkind (Prefix (Nod)) = N_Attribute_Reference
               and then
                 (Attribute_Name (Prefix (Nod)) = Name_Result
                   or else
                     (Attribute_Name (Prefix (Nod)) = Name_Old
                       and then Is_Entity_Name (Prefix (Prefix (Nod)))
                       and then Present (Entity (Prefix (Prefix (Nod))))
                       and then Is_Formal (Entity (Prefix (Prefix (Nod)))))))
         then
''')

# 2. B611018: an operation inherited with another Pre'Class than the interface's must be overridden, but in an abstract type
#    it is abstract instead (RM 6.1.1(14-16)). And the rule is not for a parent that has the interface already: the
#    interface's Pre'Class applies to the parent's operation then (RM 6.1.1(13)).
fix('gnat_src/sem_ch3.adb', '''                    and then Has_Non_Trivial_Precondition (Iface_Prim)
                  then
''', '''                    and then Has_Non_Trivial_Precondition (Iface_Prim)
                    and then not Interface_Present_In_Ancestor
                                   (Etype (Tagged_Type), Iface)
                  then
''')
fix('gnat_src/sem_ch3.adb', '''                     --  The operation is inherited and must be overridden

                     elsif not Comes_From_Source (Prim) then
''', '''                     --  The operation is inherited by an abstract type, and is
                     --  abstract

                     elsif not Comes_From_Source (Prim)
                       and then Is_Abstract_Type (Tagged_Type)
                     then
                        Set_Is_Abstract_Subprogram (Prim);

                     --  The operation is inherited and must be overridden

                     elsif not Comes_From_Source (Prim) then
''')
#    The same condition where the operation is derived, and made abstract at once
fix('gnat_src/sem_ch3.adb', '''            if Present (Iface_Prim)
              and then Has_Non_Trivial_Precondition (Iface_Prim)
            then
               Set_Is_Abstract_Subprogram (New_Subp);
''', '''            if Present (Iface_Prim)
              and then Has_Non_Trivial_Precondition (Iface_Prim)
              and then not Interface_Present_In_Ancestor
                             (Parent_Type, Find_Dispatching_Type (Iface_Prim))
            then
               Set_Is_Abstract_Subprogram (New_Subp);
''')
