# every.adb: each component type of AESXCL.Controls, .Menus and .Dialogs made once, each of its properties read and
# set to what it had, its methods without parameters called.  A member AESXCL has not, or cannot set, is an error.
#   py make.py SPECS-FOLDER OUT.adb
import re, sys
PARENT = {'Tab_Sheet': 'Page_Control', 'Tool_Button': 'Tool_Bar', 'Action': 'Action_List', 'Menu_Item': 'Main_Menu'}
SKIP = {'Execute', 'Popup', 'Set_Focus'}        # what waits for a user
out, objs, body = [], {}, []
n = 0
for pack in ('Controls', 'Menus', 'Dialogs'):
    s = open(f'{sys.argv[1]}/aesxcl-{pack.lower()}.ads', encoding='utf-8').read().split('\nprivate\n')[0]
    s = re.sub(r'\n     \(', ' (', s)
    for t in re.findall(r'   type (\w+) is new \w+ with private;', s):
        objs[t] = pack
        body.append(f'   Section ("{t}");')
        gets = dict(re.findall(rf'   function (\w+) \(Self : {t}\) return (\w+);', s))
        for g, r in gets.items():
            if r in ('Item_List', 'Part'):
                if r == 'Item_List':
                    body.append(f'   begin\n      declare\n         N : Natural := O_{t}.{g}.Count;\n      begin\n         O_{t}.{g}.Set_Text (O_{t}.{g}.Text);\n         N := N + 1;\n      end;\n   exception\n      when E : others => Wrong ("{t}.{g}", E);\n   end;')
                continue
            has = re.search(rf'   procedure Set_{g} \(Self : in out {t}; Value : {r}\);', s)
            use = f'         O_{t}.Set_{g} (V);' if has else '         null;'
            body.append(f'   begin\n      declare\n         V : constant {pack + "." if re.search(rf"type {r} is", s) else ""}{r} := O_{t}.{g} with Unreferenced;\n      begin\n{use}\n      end;\n   exception\n      when E : others => Wrong ("{t}.{g}", E);\n   end;')
            n += 1 + bool(has)
        for m in re.findall(rf'   procedure (\w+) \(Self : in out {t}\);', s):
            if m not in SKIP:
                body.append(f'   begin\n      O_{t}.{m};\n   exception\n      when E : others => Wrong ("{t}.{m}", E);\n   end;')
                n += 1
        for name, typ in re.findall(rf'   procedure Set_(\w+) \(Self : in out {t}; Value : (\w+)\);', s):
            v = {'Boolean': 'True', 'Integer': '1', 'String': '"a"', 'Color': 'Red'}.get(typ)
            if name not in gets and v:
                body.append(f'   begin\n      O_{t}.Set_{name} ({v});\n   exception\n      when E : others => Wrong ("{t}.Set_{name}", E);\n   end;')
                n += 1
order = sorted(objs, key=lambda t: t in PARENT)
head = ['pragma Warnings (Off);', 'with Ada.Exceptions; with Ada.Strings.Fixed; with Ada.Text_IO; with Ada.Command_Line;',
        'with AESXCL.Forms; with AESXCL.Controls; with AESXCL.Menus; with AESXCL.Dialogs;', 'procedure Every is', '   use AESXCL;',
        '   F : Forms.Form;'] + [f'   O_{t} : {objs[t]}.{t};' for t in order] + ['   Bad : Natural := 0;',
        '   procedure Section (S : String) is null;', '   procedure Wrong (What : String; E : Ada.Exceptions.Exception_Occurrence) is',
        '      M : constant String := Ada.Exceptions.Exception_Message (E);', '   begin',
        '      if Ada.Strings.Fixed.Index (M, ": not a value") + Ada.Strings.Fixed.Index (M, ": not at this") > 0 then',
        '         return;          --  (no picture, no page: what it had is none)', '      end if;', '      Bad := Bad + 1;', '      Ada.Text_IO.Put_Line ("wrong: " & What & ": " & Ada.Exceptions.Exception_Name (E) & ": " & Ada.Exceptions.Exception_Message (E));',
        '   end Wrong;', 'begin', '   F.Create ("Every", 800, 600);']
head += [f'   O_{t}.Create ({"O_" + PARENT[t] if t in PARENT else "F"}, "X{t}");' for t in order]
tail = [f'   Ada.Text_IO.Put_Line ((if Bad = 0 then "PASS" else "FAIL") & " members{n} calls," & Bad\'Image & " wrong");',
        '   Ada.Command_Line.Set_Exit_Status (if Bad = 0 then 0 else 1);', 'end Every;', '']
open(sys.argv[2], 'w', encoding='utf-8', newline='\n').write('\n'.join(head + body + tail).replace('members%d' % n, 'members %d' % n))
