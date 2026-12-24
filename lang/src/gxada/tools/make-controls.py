# AESXCL.Controls, .Menus and .Dialogs from aesxcl_comp.hpp, the C++ classes tools\axgen.c writes from the
# component table (ncomp\ncdesc.c): so Ada's components have the members C++'s have.
#   py make-controls.py [-check]
# SPDX-License-Identifier: GPL-2.0-or-later
#
# MORE below has what the table leaves out, straight from the C API.  A line this script does not know stops it.
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'aesxcl')
HPP = os.path.join(HERE, '..', '..', '..', '..', 'aesxcl', 'aesxcl_comp.hpp')

TYPES = {'TCheckBox3': 'Check_Box_3', 'THLine': 'Horizontal_Line', 'TVLine': 'Vertical_Line', 'TShape': 'Shape_Control',
         'TBitBtn': 'Bitmap_Button', 'TDropDownList': 'Drop_Down_List', 'TSelectDirectoryDialog': 'Folder_Dialog'}
PACKAGE = {c: 'Dialogs' for c in ('TOpenDialog', 'TSaveDialog', 'TSelectDirectoryDialog', 'TColorDialog', 'TFontDialog',
                                  'TFindDialog', 'TReplaceDialog')} | {c: 'Menus' for c in ('TMenuItem', 'TMainMenu', 'TPopupMenu')}
BASES = {'TGraphicControl': 'Control', 'TWinControl': 'Window_Control', 'TComponent': 'Component'}
# the C++ enumerations: Ada's name, and its literals in the same order (their positions are the values)
ENUMS = {
    'TAlignment': ('Text_Alignment', None), 'TShapeType': ('Shape_Kind', 'Rectangle_Shape, Square, Ellipse, Circle, Round_Rectangle, Round_Square'),
    'TBevelShape': ('Bevel_Shape', 'Box, Frame, Top_Line, Bottom_Line, Left_Line, Right_Line, Spacer'),
    'TBevelStyle': ('Bevel_Style', 'Lowered, Raised'),
    'TCalDayOfWeek': ('Week_Day', 'Monday, Tuesday, Wednesday, Thursday, Friday, Saturday, Sunday'),
    'TDateTimeKind': ('Picker_Kind', 'Date_Picker, Time_Picker'),
    'TCheckBoxState': ('Check_State', 'Unchecked, Checked, Grayed'),
    'TScrollStyle': ('Scroll_Bars_Shown', 'No_Bars, Horizontal, Vertical, Both'),
    'TComboBoxStyle': ('Combo_Style', 'Drop_Down, Simple, Drop_Down_List_Only'),
    'TBevelCut': ('Bevel_Cut', 'No_Bevel, Lowered, Raised, Space'),
    'TBitBtnKind': ('Button_Kind', 'Custom, OK, Cancel, Help, Yes, No, Close, Abort_It, Retry, Ignore, All_Items')}
NAMES = {'Color': 'Chosen_Color', 'Select': 'Select_Range', 'Cells': 'Cell', 'Keys': 'Key', 'Colors': 'Color_At',
         'ColorNames': 'Color_Name', 'FileNames': 'File_Name_At', 'ActionNames': 'Action_Name_At', 'Values': 'Value_Of',
         'SetValue': None, 'URL': 'URL'}
PARAMS = {'Append': 'Text', 'Select': 'Start, Length', 'Navigate': 'URL', 'FileNames': 'Index', 'Add': 'Name',
          'Delete': 'Index', 'ActionNames': 'Index', 'Execute': 'Action', 'SetEnabled': 'Action, Value',
          'IsEnabled': 'Action', 'Popup': 'X, Y', 'TabText': 'Index', 'SectionText': 'Index', 'AddSection': 'Text',
          'Cells': 'Col, Row', 'SetCell': 'Col, Row, Value', 'FillCell': 'Value', 'TextOut': 'X, Y, Text',
          'Line': 'X1, Y1, X2, Y2, Value', 'ItemText': 'Index', 'ParentIndex': 'Index', 'AddChild': 'Parent, Text',
          'Expand': 'Index', 'Collapse': 'Index', 'Keys': 'Index', 'Values': 'Key', 'InsertRow': 'Key, Value',
          'Colors': 'Index', 'ColorNames': 'Index', 'AddColor': 'Value, Name'}
COLOR_PARAMS = {('FillCell', 0), ('Line', 4), ('AddColor', 0)}
EVENTS = {  # class: its own events (every control has the common ones)
    'TTimer': 'Timer', 'TMenuItem': 'Click', 'TPopupMenu': 'Popup', 'TFindDialog': 'Find', 'TReplaceDialog': 'Find Replace',
    'TAction': 'Execute Update', 'TActionList': 'Execute', 'TComboBox': 'Select Drop_Down Close_Up', 'TDropDownList': 'Select Drop_Down Close_Up',
    'TCheckListBox': 'Click_Check', 'TScrollBar': 'Scroll', 'TSplitter': 'Moved',
    'TListView': 'Select Column_Click Section_Resize', 'THeaderControl': 'Column_Click Section_Resize',
    'TTreeView': 'Expanded Collapsed', 'TStringGrid': 'Select Section_Resize Draw_Cell', 'TDrawGrid': 'Select Section_Resize Draw_Cell'}
TEXT_EDIT = '''Select_All = ax_select_all
Clear = ax_clear
Copy_To_Clipboard = ax_copy_to_clipboard
Cut_To_Clipboard = ax_cut_to_clipboard
Paste_From_Clipboard = ax_paste_from_clipboard'''
MORE = {    # class: NAME (PARAMETERS) [return TYPE] = C function
    'TLabel': 'Set_Auto_Size (Value : Boolean) = ax_set_auto_size\nSet_Focus_Control (Value : Window_Control) = ax_set_focus_control',
    'TButton': 'Click = ax_click', 'TBitBtn': 'Click = ax_click', 'TSpeedButton': 'Click = ax_click',
    'TEdit': TEXT_EDIT, 'TMemo': TEXT_EDIT + '''
Append (Value : String) = ax_append_text
Set_Want_Tabs (Value : Boolean) = ax_set_want_tabs
Set_Want_Returns (Value : Boolean) = ax_set_want_returns
Sel_Text return String = ax_sel_text
Set_Sel_Text (Value : String) = ax_set_sel_text''',
    'TComboBox': 'Set_Dropped_Down (Value : Boolean) = ax_set_dropped_down',
    'TListBox': '''Selected (Index : Integer) return Boolean = ax_selected
Set_Selected (Index : Integer; Value : Boolean) = ax_set_selected
Sel_Count return Integer = ax_sel_count
Top_Index return Integer = ax_top_index
Set_Top_Index (Value : Integer) = ax_set_top_index
Item_At (X, Y : Integer) return Integer = ax_item_at_pos
Set_Item_Color (Index : Integer; Value : Color) = ax_set_item_color''',
    'TCheckListBox': '''Checked (Index : Integer) return Boolean = ax_item_checked
Set_Checked (Index : Integer; Value : Boolean) = ax_set_item_checked''',
    'TListView': '''Item_Index return Integer = ax_item_index
Set_Item_Index (Value : Integer) = ax_set_item_index
Selected (Index : Integer) return Boolean = ax_selected
Set_Selected (Index : Integer; Value : Boolean) = ax_set_selected
Add_Column (Caption : String; Width : Integer) = ax_columns_add
Set_Column_Alignment (Index : Integer; Value : Text_Alignment) = ax_set_section_alignment
Clicked_Column return Integer = ax_clicked_section
Sub_Item (Index, Sub : Integer) return String = ax_sub_item
Set_Sub_Item (Index, Sub : Integer; Value : String) = ax_set_sub_item
Set_Check_Boxes (Value : Boolean) = ax_set_check_boxes
Checked (Index : Integer) return Boolean = ax_item_checked
Set_Checked (Index : Integer; Value : Boolean) = ax_set_item_checked
Set_Images (Value : Image_List) = ax_set_images
Set_Item_Image (Index, Image : Integer) = ax_set_item_image''',
    'TTreeView': '''Event_Item return Integer = ax_event_node
Set_Item_Text (Index : Integer; Value : String) = ax_node_set_text
Child_Count (Index : Integer) return Integer = ax_node_count
Child (Index, Place : Integer) return Integer = ax_node_child
Expanded (Index : Integer) return Boolean = ax_node_expanded
Delete_Item (Index : Integer) = ax_node_delete
Clear = ax_nodes_clear
Set_Images (Value : Image_List) = ax_set_images
Set_Item_Image (Index, Image : Integer) = ax_set_item_image''',
    'THeaderControl': '''Add_Section (Text : String; Width : Integer) = ax_sections_add
Section_Width (Index : Integer) return Integer = ax_section_width
Set_Section_Width (Index, Value : Integer) = ax_set_section_width''',
    'TStringGrid': 'GRID', 'TDrawGrid': 'GRID',
    'TPageControl': '''Set_Active_Page (Value : Tab_Sheet) = ax_set_active_page''',
    'TStatusBar': '''Add_Panel (Width : Integer) = ax_panels_add
Panel_Count return Integer = ax_panels_count
Panel_Text (Index : Integer) return String = ax_panel_text
Set_Panel_Text (Index : Integer; Value : String) = ax_set_panel_text
Set_Panel_Width (Index, Value : Integer) = ax_set_panel_width''',
    'TUpDown': 'Set_Associate (Value : Window_Control) = ax_set_associate',
    'TProgressBar': 'Set_Step (Value : Integer) = ax_set_step\nStep_It = ax_step_it',
    'TImageList': 'Set_Image_Size (Width, Height : Integer) = ax_set_image_size',
    'TToolBar': 'Set_Images (Value : Image_List) = ax_set_images\nSet_Button_Size (Width, Height : Integer) = ax_set_button_size',
    'TToolButton': 'Set_Image_Index (Value : Integer) = ax_set_image_index\nSet_Grouped (Value : Boolean) = ax_set_grouped\nClick = ax_click',
    'TImage': 'Set_Proportional (Value : Boolean) = ax_set_proportional\nSet_Center (Value : Boolean) = ax_set_center',
    'TScrollBar': '''Set_Vertical (Value : Boolean) = ax_set_sb_kind
Set_Page_Size (Value : Integer) = ax_set_page_size
Set_Small_Change (Value : Integer) = ax_set_small_change
Set_Large_Change (Value : Integer) = ax_set_large_change''',
    'TAction': 'Set_Short_Cut (Value : String) = ax_set_short_cut\nSet_Image_Index (Value : Integer) = ax_set_image_index',
    'TMenuItem': 'Click = ax_click\nSet_Image_Index (Value : Integer) = ax_set_image_index',
    'TMainMenu': '', 'TPopupMenu': ''}
MORE['TStringGrid'] = MORE['TDrawGrid'] = '''Col_Width (Col : Integer) return Integer = ax_col_width
Set_Col_Width (Col, Value : Integer) = ax_set_col_width'''
MORE['TStringGrid'] += '\nSet_Editing (Value : Boolean) = *'


def die(s):
    sys.exit('make-controls: ' + s)


def split_name(n):
    """ItemIndex -> Item_Index"""
    return re.sub(r'(?<=[a-z0-9])(?=[A-Z])|(?<=[A-Z])(?=[A-Z][a-z])', '_', n)


def ada_type(t):
    return TYPES.get(t) or split_name(t[1:])


def sub(head, params, ret):
    """'procedure X (a; b)' or 'function X (...) return T', broken where it is long"""
    kind = 'function ' if ret else 'procedure '
    tail = f' return {ret}' if ret else ''
    one = f'{kind}{head} ({"; ".join(params)}){tail}'
    if len(one) <= 106:
        return one
    return f'{kind}{head}\n     ({"; ".join(params)}){tail}'


class Package:
    def __init__(self, name):
        self.name, self.spec, self.body, self.classes, self.enums = name, [], [], [], set()
        self.seen = set()

    def add(self, head, params, ret, stmts=None, expr=None):
        key = head + '|' + '|'.join(re.sub(r'.*: (in out )?', '', p) + (f'*{p.count(",") + 1}') for p in params) + '|' + str(ret)
        if key in self.seen:
            return
        self.seen.add(key)
        s = sub(head, params, ret)
        self.spec.append('   ' + s + ';')
        if expr:
            self.body.append(f'   {s} is\n     ({expr});\n')
        else:
            self.body.append(f'   {s} is\n   begin\n' + ''.join(f'      {x};\n' for x in stmts) + f'   end {head};\n')


def enum(p, cpp):
    n, _ = ENUMS[cpp]
    p.enums.add(cpp)
    return n


def value_type(p, t):
    return {'String': 'String', 'const String &': 'String', 'int': 'Integer', 'bool': 'Boolean', 'double': 'Integer',     # (pixels and positions: AESXCL's own are int)
            'TColor': 'Color'}.get(t) or enum(p, t)


GET = {'String': 'Get_Text', 'Integer': 'Get_Integer', 'Boolean': 'Get_Boolean', 'Color': 'Get_Color'}
DIRECT = {'int': 'Integer', 'String': 'String', 'bool': 'Boolean'}


def more(p, T, line):
    m = re.fullmatch(r'(\w+)(?: \((.*?)\))?(?: return (\w+))? = (ax_\w+|\*)', line) or die('MORE: ' + line)
    name, ps, ret, fn = m.groups()
    if fn == '*':       # a string grid's goEditing
        p.add(name, [f'Self : in out {T}', ps], None,
              ['Raw.ax_set_grid_options\n        (H (Self), int ((Interfaces.C.unsigned (Raw.ax_grid_options (H (Self))) and not Raw.Const.AX_GOEDITING)\n         or (if Value then Raw.Const.AX_GOEDITING else 0)))'])
        return
    args, sig = ['H (Self)'], [f'Self : {"" if ret else "in out "}{T}']
    for part in (ps or '').split('; '):
        if not part:
            continue
        ns, t = part.split(' : ')
        if t in ('Integer', 'Boolean', 'String', 'Color', 'Text_Alignment'):
            sig.append(part)
            conv = {'Integer': 'int (%s)', 'Boolean': 'Boolean\'Pos (%s)', 'String': 'To_C (%s)',
                    'Color': 'Interfaces.Unsigned_32 (%s)',
                    'Text_Alignment': '(case %s is when Left => 0, when Right => 1, when Center => 2)'}[t]
        else:                   # another component
            sig.append(f'{ns} : in out {t}' + ("'Class" if t == 'Window_Control' else "'Class"))
            conv = 'H (%s)'
        args += [conv % n for n in ns.split(', ')]
    call = f'Raw.{fn} ({", ".join(args)})'
    if ret:
        p.add(name, sig, ret, expr={'Integer': f'Integer ({call})', 'Boolean': f'{call} /= 0',
                                   'String': f'Text_Of ({call})'}[ret])
    elif fn in ('ax_columns_add', 'ax_sections_add', 'ax_panels_add'):
        p.add(name, sig, None, [f'if {call} < 0 then\n         raise AESXCL_Error with "{name}: not added";\n      end if'])
    else:
        p.add(name, sig, None, [call])


def member_class(p, cls, base, doc, text):
    T = ada_type(cls)
    p.classes.append((cls, T))
    p.spec += ['', f'   --  {doc}'] if len(doc) < 105 else ['', '   --  ' + doc[:doc.rfind(' ', 0, 100)], '   --  ' + doc[doc.rfind(' ', 0, 100) + 1:]]
    p.spec += [f'   type {T} is new {BASES[base]} with private;']
    p.spec.append(f'   overriding function Class_Name (Self : {T}) return String is ("{cls}");')
    p.body.append(f'   {"-" * (len(T) + 6)}\n   -- {T} --\n   {"-" * (len(T) + 6)}\n')
    inout, get = f'Self : in out {T}', f'Self : {T}'

    def pars(n, s):
        """the C++ parameters: [Ada parameter], [Arg (x)]"""
        ts = [x.strip() for x in re.sub(r'\b[pv]\d*\b', '', s).split(',') if x.strip()]
        names = PARAMS[n].split(', ') if n in PARAMS else die(f'{cls}.{n}: parameter names')
        out, args = [], []
        for i, t in enumerate(ts):
            a = value_type(p, t)
            if (n, i) in COLOR_PARAMS:
                a = 'Color'
            out.append(f'{names[i]} : {a}')
            args.append(f'Arg (Delphi ({names[i]}))' if a == 'Color' else f'Arg ({names[i]})')
        return out, args

    def ada(n):
        return NAMES.get(n, split_name(n))

    def tail(args):
        return ', [' + ', '.join(args) + ']' if len(args) > 1 else f', [1 => {args[0]}]' if args else ''
    lines = text.split('\n')
    i = 0
    while i < len(lines):
        ln = lines[i].strip()
        i += 1
        if not ln or ln.startswith(('__declspec', 'explicit ', cls + '(')) or ln in ('{', '}', 'public:'):
            continue
        m = re.match(r'TStrings \*_list_(\w+)\(\)', ln)
        if m:
            p.add(ada(m[1]), [get], 'Item_List', expr=f'List_Of (Self, "{m[1]}")')
            continue
        m = re.match(r'TSubObject \*_sub_(\w+)\(\)', ln)
        if m:
            p.add(ada(m[1]), [get], 'Part', expr=f'Part_Of (Self, "{m[1]}")')
            continue
        m = re.match(r'(\w+) _get_(\w+)\((.*?)\) \{ return ax_\w+\(FAx\)', ln)
        if m:                   # straight from the C API
            fn = re.search(r'ax_\w+', ln)[0]
            more(p, T, f'{ada(m[2])} return {DIRECT[m[1]]} = {fn}')
            continue
        m = re.match(r'void _set_(\w+)\((const String &|\w+) ?\w\) \{ (ax_\w+)\(', ln)
        if m:
            t = {'const String &': 'String', 'int': 'Integer', 'bool': 'Boolean'}[m[2]]
            more(p, T, f'Set_{ada(m[1])} (Value : {t}) = {m[3]}')
            continue
        m = re.match(r'(\w+) _get_(\w+)\((.*?)\) \{', ln)
        if m:
            ps, args = pars(m[2], m[3]) if m[3] else ([], [])
            t = value_type(p, m[1])
            if m[2] == 'ModalResult':
                t = 'Dialog_Result'
            if t in GET:
                e = f'{GET[t]} (Self, "{m[2]}"{tail(args)})'
            elif t == 'Dialog_Result':
                e = f'Dialog_Result (Get_Integer (Self, "{m[2]}"))'
            else:
                e = f"{t}'Val (Get_Integer (Self, \"{m[2]}\"))"
            p.add(ada(m[2]), [get] + ps, t, expr=e)
            continue
        # the table says these four are only read, so ax_member_set refuses them: SetCell below, and MORE, do it
        if ln.startswith(('void _set_Cells(', 'void _set_ItemText(', 'void _set_Keys(', 'void _set_Values(')):
            continue
        m = re.match(r'void _set_(\w+)\((.*)\) \{', ln)
        if m:
            allp = m[2].rsplit(',', 1)
            vt = re.sub(r'\bv$', '', allp[-1].strip()).strip()
            ps, args = pars(m[1], allp[0]) if len(allp) > 1 else ([], [])
            t = 'Dialog_Result' if m[1] == 'ModalResult' else value_type(p, vt)
            if t == 'Color':
                st = f'Set_Color_Member (Self, "{m[1]}", Value{tail(args)})'
            elif t in GET:
                st = f'Set_Member (Self, "{m[1]}", Arg (Value){tail(args)})'
            elif t == 'Dialog_Result':
                st = f'Set_Member (Self, "{m[1]}", Arg (Integer (Value)))'
            else:
                st = f'Set_Member (Self, "{m[1]}", Arg (Integer ({t}\'Pos (Value))))'
            p.add('Set_' + ada(m[1]), [inout] + ps + [f'Value : {t}'], None, [st])
            continue
        m = re.match(r'(\w+) (\w+)\((.*)\)( \{ ax_execute_action\(FAx\); \})?$', ln)
        if m:                   # a method
            if ada(m[2]) is None:
                continue
            if m[4]:
                more(p, T, 'Execute = ax_execute_action')
                continue
            ps, args = pars(m[2], m[3]) if m[3] else ([], [])
            n = ada(m[2])
            if m[1] == 'void':
                p.add(n, [inout] + ps, None, [f'Call (Self, "{m[2]}"{tail(args)})'])
            else:
                t = value_type(p, m[1])
                c = f'Call_{"Text" if t == "String" else "Integer"} (Self, "{m[2]}"{tail(args)})'
                p.add(n, [inout] + ps, t, expr=c + (' /= 0' if t == 'Boolean' else ''))
            continue
        if ln.startswith(('AxValue', 'Call(', 'return ')):
            continue
        die(f'{cls}: what is: {ln}')
    for ln in MORE.get(cls, '').split('\n'):
        if ln:
            more(p, T, ln)
    if cls == 'TValueListEditor':   # (a string grid of two columns under a title row)
        p.add('Set_Key', [inout, 'Index : Integer', 'Value : String'], None,
              ['Raw.ax_set_cell (H (Self), 0, int (Index) + 1, To_C (Value))'])
        p.add('Set_Value_Of', [inout, 'Key : String', 'Value : String'], None,
              ['for I in 0 .. Integer (Raw.ax_row_count (H (Self))) - 2 loop\n         if Self.Key (I) = Key then\n'
               '            Raw.ax_set_cell (H (Self), 1, int (I) + 1, To_C (Value));\n            return;\n         end if;\n      end loop',
               'Self.Insert_Row (Key, Value)'])
    if cls == 'TListView':          # its rows: ax_items_... has them
        p.add('Items', [get], 'Item_List', expr='List_Of (Self, "Items")')
    for e in EVENTS.get(cls, '').split():
        if e == 'Draw_Cell':
            p.add('On_Draw_Cell', [inout, 'Handler : Draw_Cell_Handler'], None, ['Set_Handler (Self, Handler)'])
        else:
            p.add('On_' + e, [inout, 'Handler : Notify_Handler'], None, [f'Set_Handler (Self, {e}_Event, Handler)'])


HAND_SPEC = {
    'Controls': '''
   --  An action's caption, state and handler for a button, a menu item...
   procedure Set_Action (Self : in out Component'Class; Value : in out Action'Class);
''',
    'Menus': '''
   procedure Add_To
     (Self      : in out Menu_Item; Parent : in out Component'Class; Caption : String;
      Handler   : Notify_Handler := null; Short_Cut : String := ""; Name : String := "");
   --  Create in one call: an item of a menu, or of another item (a submenu).  Caption "-" is a line.

   procedure Set_Popup_Menu (Self : in out Control'Class; Value : in out Popup_Menu'Class);
   --  The right button shows it
''',
    'Dialogs': '''
   --  Messages

   type Message_Kind is (Warning, Error, Information, Confirmation, Custom);
   type Message_Button is (Yes, No, OK, Cancel, Abort_It, Retry, Ignore);
   type Message_Buttons is array (Message_Button) of Boolean;
   OK_Only   : constant Message_Buttons := [OK => True, others => False];
   OK_Cancel : constant Message_Buttons := [OK | Cancel => True, others => False];
   Yes_No    : constant Message_Buttons := [Yes | No => True, others => False];

   procedure Show_Message (Text : String);
   function Ask
     (Text : String; Kind : Message_Kind := Confirmation; Buttons : Message_Buttons := Yes_No)
      return Dialog_Result;
   --  The button's Result_...

   function Input_Query
     (Caption, Prompt : String; Value : in out Ada.Strings.Unbounded.Unbounded_String) return Boolean;
   --  A line of text (up to 4000 bytes); True: OK
'''}
HAND_BODY = {
    'Controls': '''   procedure Set_Action (Self : in out Component'Class; Value : in out Action'Class) is
   begin
      Raw.ax_set_action (H (Self), H (Value));
   end Set_Action;
''',
    'Menus': '''   procedure Add_To
     (Self      : in out Menu_Item; Parent : in out Component'Class; Caption : String;
      Handler   : Notify_Handler := null; Short_Cut : String := ""; Name : String := "") is
   begin
      Create (Self, Parent, Name);
      Self.Set_Caption (Caption);
      if Handler /= null then
         Self.On_Click (Handler);
      end if;
      if Short_Cut /= "" then
         Self.Set_Short_Cut (Short_Cut);
      end if;
   end Add_To;

   procedure Set_Popup_Menu (Self : in out Control'Class; Value : in out Popup_Menu'Class) is
   begin
      Raw.ax_set_popup_menu (H (Self), H (Value));
   end Set_Popup_Menu;
''',
    'Dialogs': '''   procedure Show_Message (Text : String) is
   begin
      Start;
      Raw.ax_show_message (To_C (Text));
   end Show_Message;

   function Ask
     (Text : String; Kind : Message_Kind := Confirmation; Buttons : Message_Buttons := Yes_No)
      return Dialog_Result
   is
      Bits : int := 0;
   begin
      Start;
      for B in Message_Button loop
         Bits := Bits + (if Buttons (B) then 2 ** Message_Button'Pos (B) else 0);
      end loop;
      return Dialog_Result (Raw.ax_message_dlg (To_C (Text), Message_Kind'Pos (Kind), Bits));
   end Ask;

   function Input_Query
     (Caption, Prompt : String; Value : in out Ada.Strings.Unbounded.Unbounded_String) return Boolean
   is
      Room : constant := 4001;
      V    : constant char_array := To_C (Ada.Strings.Unbounded.To_String (Value));
      B    : aliased char_array (1 .. Room) := [others => nul];
   begin
      if V'Length > Room then
         raise Constraint_Error with "Input_Query: more than 4000 bytes";
      end if;
      Start;
      B (1 .. V'Length) := V;
      return OK : constant Boolean :=
        Raw.ax_input_query (To_C (Caption), To_C (Prompt), B'Address, Room) /= 0
      do
         if OK then
            Value := Ada.Strings.Unbounded.To_Unbounded_String (To_Ada (B));
         end if;
      end return;
   end Input_Query;
'''}


def write(p):
    P = 'AESXCL.' + p.name
    head = ['--  Written by tools/make-controls.py from AESXCL\'s component table; not to be edited.',
            '--  SPDX-License-Identifier: GPL-2.0-or-later', '']
    en = []
    for c in ENUMS:
        n, lits = ENUMS[c]
        if c in p.enums and lits:
            one = f'   type {n} is ({lits});'
            en += [one] if len(one) < 110 else [f'   type {n} is', f'     ({lits});']
    spec = head + (['with Ada.Strings.Unbounded;', ''] if p.name == 'Dialogs' else []) + [f'package {P} is', ''] + en + p.spec
    spec += [HAND_SPEC[p.name], 'private', '']
    spec += [f'   type {T} is new {b} with null record;' for (_, T), b in zip(p.classes, p.bases)]
    spec += ['', f'end {P};', '']
    body = head + ['with AESXCL.Raw;', 'with Interfaces.C.Strings;', '', f'package body {P} is', '',
                   '   use Interfaces.C;', '',
                   '   function Text_Of (S : Interfaces.C.Strings.chars_ptr) return String is',
                   '     (if Interfaces.C.Strings."=" (S, Interfaces.C.Strings.Null_Ptr) then ""',
                   '      else Interfaces.C.Strings.Value (S));', '',
                   '   function Delphi (C : Color) return Integer is     --  16#BBGGRR#, as the members have colours',
                   '     (Integer (C mod 256) * 65_536 + Integer (C / 256 mod 256) * 256 + Integer (C / 65_536 mod 256));', '']
    text = ''.join(p.body + [HAND_BODY[p.name]])
    a, b = body.index('   function Text_Of (S : Interfaces.C.Strings.chars_ptr) return String is'), next(
        i for i, x in enumerate(body) if 'function Delphi' in x)
    if 'Delphi (' not in text:
        del body[b:]
    if 'Text_Of (' not in text:
        del body[a:b]
        body.remove('with Interfaces.C.Strings;')
        body.insert(body.index('with AESXCL.Raw;') + 1, 'with Interfaces.C;')
    body += p.body + [HAND_BODY[p.name]]
    body += ['   ------------------', '   -- For forms read --', '   ------------------', '']
    body = [x for x in body]
    for _, T in p.classes:
        body.append(f'   function New_{T} return Component_Access is (new {T});')
    body += ['', 'begin'] + [f'   Register ("{c}", New_{T}\'Access);' for c, T in p.classes] + [f'end {P};', '']
    base = P.lower().replace('.', '-')
    return [(base + '.ads', '\n'.join(spec)), (base + '.adb', '\n'.join(body))]


src = open(HPP, encoding='utf-8').read()
packs = {n: Package(n) for n in ('Controls', 'Menus', 'Dialogs')}
for p in packs.values():
    p.bases = []
found = re.findall(r'(?:/\* (.*?) \*/\n)?class (\w+) : public (\w+) \{\n(.*?)^\};', src, re.S | re.M)
order = {'TImageList': 0, 'TTabSheet': 0}       # used by others
for doc, cls, base, text in sorted(found, key=lambda x: order.get(x[1], 1)):
    p = packs[PACKAGE.get(cls, 'Controls')]
    doc = {'TTabSheet': "Tab sheet: a page control's page", 'TMainMenu': "Main menu: a form's menu bar", 'TScrollBar': 'Scroll bar',
           'TToolButton': "Tool button: a tool bar's", 'TAction': "Action: an action list's; what several controls do",
           'TLayout': 'Layout: a panel without a frame'}.get(cls) or ' '.join(doc.split())
    member_class(p, cls, base, doc.split('/* ')[-1], text)
    p.bases.append(BASES[base])
bad = 0
for p in packs.values():
    for name, s in write(p):
        path = os.path.join(OUT, name)
        if '-check' in sys.argv:
            same = os.path.exists(path) and open(path, encoding='utf-8').read() == s
            bad += not same
            print(name, 'up to date' if same else 'DIFFERS from the table')
        else:
            open(path, 'w', encoding='utf-8', newline='\n').write(s)
    print(f'AESXCL.{p.name}: {len(p.classes)} types, {sum(1 for x in p.spec if x.startswith(("   proc", "   func")))} subprograms')
print(len(found), 'classes in the C++ header')
sys.exit(bad)
