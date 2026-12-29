/* AESXCL for C++: the components' classes -- written by tools/axgen.c from NappBuilder's descriptors
 * (ncomp/ncdesc.c); not to be edited.  Included by aesxcl.hpp.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

enum TAlignment { taLeftJustify, taCenter, taRightJustify };
enum TShapeType { stRectangle, stSquare, stEllipse, stCircle, stRoundRect, stRoundSquare };
enum TBevelShape { bsBox, bsFrame, bsTopLine, bsBottomLine, bsLeftLine, bsRightLine, bsSpacer };
enum TBevelStyle { bsLowered, bsRaised };
enum TCalDayOfWeek { dowMonday, dowTuesday, dowWednesday, dowThursday, dowFriday, dowSaturday, dowSunday };
enum TDateTimeKind { dtkDate, dtkTime };

/* Label: Text the user does not edit */
class TLabel : public TGraphicControl {
public:
    explicit TLabel(TComponent *AOwner) : TGraphicControl(AOwner, "TLabel") {}
    TLabel(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    TAlignment _get_Alignment() { return (TAlignment)GetInt("Alignment"); }
    void _set_Alignment(TAlignment v) { SetInt("Alignment", (int)v); }
    __declspec(property(get = _get_Alignment, put = _set_Alignment)) TAlignment Alignment;
    bool _get_WordWrap() { return GetBool("WordWrap"); }
    void _set_WordWrap(bool v) { SetBool("WordWrap", v); }
    __declspec(property(get = _get_WordWrap, put = _set_WordWrap)) bool WordWrap;
};

/* Button: A push button */
class TButton : public TWinControl {
public:
    explicit TButton(TComponent *AOwner) : TWinControl(AOwner, "TButton") {}
    TButton(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    bool _get_Default() { return GetBool("Default"); }
    void _set_Default(bool v) { SetBool("Default", v); }
    __declspec(property(get = _get_Default, put = _set_Default)) bool Default;
    bool _get_Cancel() { return GetBool("Cancel"); }
    void _set_Cancel(bool v) { SetBool("Cancel", v); }
    __declspec(property(get = _get_Cancel, put = _set_Cancel)) bool Cancel;
    int _get_ModalResult() { return (int)GetInt("ModalResult"); }
    void _set_ModalResult(int v) { SetInt("ModalResult", (int)v); }
    __declspec(property(get = _get_ModalResult, put = _set_ModalResult)) int ModalResult;
};

/* Check box: On or off */
class TCheckBox : public TWinControl {
public:
    explicit TCheckBox(TComponent *AOwner) : TWinControl(AOwner, "TCheckBox") {}
    TCheckBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    bool _get_Checked() { return GetBool("Checked"); }
    void _set_Checked(bool v) { SetBool("Checked", v); }
    __declspec(property(get = _get_Checked, put = _set_Checked)) bool Checked;
    TCheckBoxState _get_State() { return (TCheckBoxState)GetInt("State"); }
    void _set_State(TCheckBoxState v) { SetInt("State", (int)v); }
    __declspec(property(get = _get_State, put = _set_State)) TCheckBoxState State;
    bool _get_AllowGrayed() { return GetBool("AllowGrayed"); }
    void _set_AllowGrayed(bool v) { SetBool("AllowGrayed", v); }
    __declspec(property(get = _get_AllowGrayed, put = _set_AllowGrayed)) bool AllowGrayed;
};

/* Three-state check box: On, off or mixed (Delphi's TCheckBox with AllowGrayed) */
class TCheckBox3 : public TWinControl {
public:
    explicit TCheckBox3(TComponent *AOwner) : TWinControl(AOwner, "TCheckBox3") {}
    TCheckBox3(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    bool _get_Checked() { return GetBool("Checked"); }
    void _set_Checked(bool v) { SetBool("Checked", v); }
    __declspec(property(get = _get_Checked, put = _set_Checked)) bool Checked;
};

/* Radio button: One of a group: the radio buttons of one layout */
class TRadioButton : public TWinControl {
public:
    explicit TRadioButton(TComponent *AOwner) : TWinControl(AOwner, "TRadioButton") {}
    TRadioButton(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    bool _get_Checked() { return GetBool("Checked"); }
    void _set_Checked(bool v) { SetBool("Checked", v); }
    __declspec(property(get = _get_Checked, put = _set_Checked)) bool Checked;
};

/* Edit: A line of text the user edits (or several, multiline) */
class TEdit : public TWinControl {
public:
    explicit TEdit(TComponent *AOwner) : TWinControl(AOwner, "TEdit") {}
    TEdit(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TAlignment _get_Alignment() { return (TAlignment)GetInt("Alignment"); }
    void _set_Alignment(TAlignment v) { SetInt("Alignment", (int)v); }
    __declspec(property(get = _get_Alignment, put = _set_Alignment)) TAlignment Alignment;
    String _get_TextHint() { return GetStr("TextHint"); }
    void _set_TextHint(const String & v) { SetStr("TextHint", v); }
    __declspec(property(get = _get_TextHint, put = _set_TextHint)) String TextHint;
    bool _get_Password() { return GetBool("Password"); }
    void _set_Password(bool v) { SetBool("Password", v); }
    __declspec(property(get = _get_Password, put = _set_Password)) bool Password;
    bool _get_MultiLine() { return GetBool("MultiLine"); }
    void _set_MultiLine(bool v) { SetBool("MultiLine", v); }
    __declspec(property(get = _get_MultiLine, put = _set_MultiLine)) bool MultiLine;
    bool _get_ReadOnly() { return GetBool("ReadOnly"); }
    void _set_ReadOnly(bool v) { SetBool("ReadOnly", v); }
    __declspec(property(get = _get_ReadOnly, put = _set_ReadOnly)) bool ReadOnly;
    int _get_MaxLength() { return (int)GetInt("MaxLength"); }
    void _set_MaxLength(int v) { SetInt("MaxLength", (int)v); }
    __declspec(property(get = _get_MaxLength, put = _set_MaxLength)) int MaxLength;
    String _get_PasswordChar() { return GetStr("PasswordChar"); }
    void _set_PasswordChar(const String & v) { SetStr("PasswordChar", v); }
    __declspec(property(get = _get_PasswordChar, put = _set_PasswordChar)) String PasswordChar;
    int _get_SelStart() { return (int)GetInt("SelStart"); }
    void _set_SelStart(int v) { SetInt("SelStart", (int)v); }
    __declspec(property(get = _get_SelStart, put = _set_SelStart)) int SelStart;
    int _get_SelLength() { return (int)GetInt("SelLength"); }
    void _set_SelLength(int v) { SetInt("SelLength", (int)v); }
    __declspec(property(get = _get_SelLength, put = _set_SelLength)) int SelLength;
    String _get_SelText() { return GetStr("SelText"); }
    void _set_SelText(const String & v) { SetStr("SelText", v); }
    __declspec(property(get = _get_SelText, put = _set_SelText)) String SelText;
};

/* Mask edit: An edit that takes only what its mask lets in (EditMask: 0 digit, L letter, A either, C any; lower case: may be left out) */
class TMaskEdit : public TWinControl {
public:
    explicit TMaskEdit(TComponent *AOwner) : TWinControl(AOwner, "TMaskEdit") {}
    TMaskEdit(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TAlignment _get_Alignment() { return (TAlignment)GetInt("Alignment"); }
    void _set_Alignment(TAlignment v) { SetInt("Alignment", (int)v); }
    __declspec(property(get = _get_Alignment, put = _set_Alignment)) TAlignment Alignment;
    bool _get_ReadOnly() { return GetBool("ReadOnly"); }
    void _set_ReadOnly(bool v) { SetBool("ReadOnly", v); }
    __declspec(property(get = _get_ReadOnly, put = _set_ReadOnly)) bool ReadOnly;
    String _get_EditMask() { return GetStr("EditMask"); }
    void _set_EditMask(const String & v) { SetStr("EditMask", v); }
    __declspec(property(get = _get_EditMask, put = _set_EditMask)) String EditMask;
    String _get_ClipText() { return GetStr("ClipText"); }
    __declspec(property(get = _get_ClipText)) String ClipText;
    bool _get_IsComplete() { return GetBool("IsComplete"); }
    __declspec(property(get = _get_IsComplete)) bool IsComplete;
};

/* Combo box: An edit with a list to choose from */
class TComboBox : public TWinControl {
public:
    explicit TComboBox(TComponent *AOwner) : TWinControl(AOwner, "TComboBox") {}
    TComboBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Items() { return List("Items"); }
    __declspec(property(get = _list_Items)) TStrings *Items;
    TAlignment _get_Alignment() { return (TAlignment)GetInt("Alignment"); }
    void _set_Alignment(TAlignment v) { SetInt("Alignment", (int)v); }
    __declspec(property(get = _get_Alignment, put = _set_Alignment)) TAlignment Alignment;
    String _get_TextHint() { return GetStr("TextHint"); }
    void _set_TextHint(const String & v) { SetStr("TextHint", v); }
    __declspec(property(get = _get_TextHint, put = _set_TextHint)) String TextHint;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
    void Clear()
    {
        Call("Clear");
    }
    TComboBoxStyle _get_Style() { return (TComboBoxStyle)GetInt("Style"); }
    void _set_Style(TComboBoxStyle v) { SetInt("Style", (int)v); }
    __declspec(property(get = _get_Style, put = _set_Style)) TComboBoxStyle Style;
    int _get_DropDownCount() { return (int)GetInt("DropDownCount"); }
    void _set_DropDownCount(int v) { SetInt("DropDownCount", (int)v); }
    __declspec(property(get = _get_DropDownCount, put = _set_DropDownCount)) int DropDownCount;
    bool _get_Sorted() { return GetBool("Sorted"); }
    void _set_Sorted(bool v) { SetBool("Sorted", v); }
    __declspec(property(get = _get_Sorted, put = _set_Sorted)) bool Sorted;
};

/* Pop-up list: A list that drops down, one element chosen (Delphi's TComboBox with csDropDownList) */
class TDropDownList : public TWinControl {
public:
    explicit TDropDownList(TComponent *AOwner) : TWinControl(AOwner, "TDropDownList") {}
    TDropDownList(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Items() { return List("Items"); }
    __declspec(property(get = _list_Items)) TStrings *Items;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
    void Clear()
    {
        Call("Clear");
    }
};

/* List box: A list of elements */
class TListBox : public TWinControl {
public:
    explicit TListBox(TComponent *AOwner) : TWinControl(AOwner, "TListBox") {}
    TListBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Items() { return List("Items"); }
    __declspec(property(get = _list_Items)) TStrings *Items;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
    bool _get_CheckBoxes() { return GetBool("CheckBoxes"); }
    void _set_CheckBoxes(bool v) { SetBool("CheckBoxes", v); }
    __declspec(property(get = _get_CheckBoxes, put = _set_CheckBoxes)) bool CheckBoxes;
    bool _get_MultiSelect() { return GetBool("MultiSelect"); }
    void _set_MultiSelect(bool v) { SetBool("MultiSelect", v); }
    __declspec(property(get = _get_MultiSelect, put = _set_MultiSelect)) bool MultiSelect;
    void Clear()
    {
        Call("Clear");
    }
    bool _get_Sorted() { return GetBool("Sorted"); }
    void _set_Sorted(bool v) { SetBool("Sorted", v); }
    __declspec(property(get = _get_Sorted, put = _set_Sorted)) bool Sorted;
    int _get_ItemHeight() { return (int)GetInt("ItemHeight"); }
    void _set_ItemHeight(int v) { SetInt("ItemHeight", (int)v); }
    __declspec(property(get = _get_ItemHeight, put = _set_ItemHeight)) int ItemHeight;
};

/* Check list box: A list of elements, each with a check box */
class TCheckListBox : public TWinControl {
public:
    explicit TCheckListBox(TComponent *AOwner) : TWinControl(AOwner, "TCheckListBox") {}
    TCheckListBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Items() { return List("Items"); }
    __declspec(property(get = _list_Items)) TStrings *Items;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
    bool _get_MultiSelect() { return GetBool("MultiSelect"); }
    void _set_MultiSelect(bool v) { SetBool("MultiSelect", v); }
    __declspec(property(get = _get_MultiSelect, put = _set_MultiSelect)) bool MultiSelect;
    void Clear()
    {
        Call("Clear");
    }
};

/* Drive list: The drives, to choose one */
class TDriveComboBox : public TWinControl {
public:
    explicit TDriveComboBox(TComponent *AOwner) : TWinControl(AOwner, "TDriveComboBox") {}
    TDriveComboBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    String _get_Drive() { return GetStr("Drive"); }
    void _set_Drive(const String & v) { SetStr("Drive", v); }
    __declspec(property(get = _get_Drive, put = _set_Drive)) String Drive;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
    void Refresh()
    {
        Call("Refresh");
    }
};

/* Folder list: The folders down to one, and its folders */
class TDirectoryListBox : public TWinControl {
public:
    explicit TDirectoryListBox(TComponent *AOwner) : TWinControl(AOwner, "TDirectoryListBox") {}
    TDirectoryListBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    String _get_Directory() { return GetStr("Directory"); }
    void _set_Directory(const String & v) { SetStr("Directory", v); }
    __declspec(property(get = _get_Directory, put = _set_Directory)) String Directory;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
    void Refresh()
    {
        Call("Refresh");
    }
};

/* File list: A folder's files */
class TFileListBox : public TWinControl {
public:
    explicit TFileListBox(TComponent *AOwner) : TWinControl(AOwner, "TFileListBox") {}
    TFileListBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    String _get_Mask() { return GetStr("Mask"); }
    void _set_Mask(const String & v) { SetStr("Mask", v); }
    __declspec(property(get = _get_Mask, put = _set_Mask)) String Mask;
    bool _get_MultiSelect() { return GetBool("MultiSelect"); }
    void _set_MultiSelect(bool v) { SetBool("MultiSelect", v); }
    __declspec(property(get = _get_MultiSelect, put = _set_MultiSelect)) bool MultiSelect;
    String _get_Directory() { return GetStr("Directory"); }
    void _set_Directory(const String & v) { SetStr("Directory", v); }
    __declspec(property(get = _get_Directory, put = _set_Directory)) String Directory;
    String _get_FileName() { return GetStr("FileName"); }
    void _set_FileName(const String & v) { SetStr("FileName", v); }
    __declspec(property(get = _get_FileName, put = _set_FileName)) String FileName;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
    void Refresh()
    {
        Call("Refresh");
    }
};

/* Slider: A value the user drags */
class TTrackBar : public TWinControl {
public:
    explicit TTrackBar(TComponent *AOwner) : TWinControl(AOwner, "TTrackBar") {}
    TTrackBar(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    double _get_Position() { return GetReal("Position"); }
    void _set_Position(double v) { SetReal("Position", v); }
    __declspec(property(get = _get_Position, put = _set_Position)) double Position;
    int _get_Steps() { return (int)GetInt("Steps"); }
    void _set_Steps(int v) { SetInt("Steps", (int)v); }
    __declspec(property(get = _get_Steps, put = _set_Steps)) int Steps;
    bool _get_Vertical() { return GetBool("Vertical"); }
    void _set_Vertical(bool v) { SetBool("Vertical", v); }
    __declspec(property(get = _get_Vertical, put = _set_Vertical)) bool Vertical;
    double _get_Min() { return GetReal("Min"); }
    void _set_Min(double v) { SetReal("Min", v); }
    __declspec(property(get = _get_Min, put = _set_Min)) double Min;
    double _get_Max() { return GetReal("Max"); }
    void _set_Max(double v) { SetReal("Max", v); }
    __declspec(property(get = _get_Max, put = _set_Max)) double Max;
    int _get_Frequency() { return (int)GetInt("Frequency"); }
    void _set_Frequency(int v) { SetInt("Frequency", (int)v); }
    __declspec(property(get = _get_Frequency, put = _set_Frequency)) int Frequency;
};

/* Scroll bar: A scroll bar, across or upright (Vertical) */
class TScrollBar : public TWinControl {
public:
    explicit TScrollBar(TComponent *AOwner) : TWinControl(AOwner, "TScrollBar") {}
    TScrollBar(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    bool _get_Vertical() { return GetBool("Vertical"); }
    void _set_Vertical(bool v) { SetBool("Vertical", v); }
    __declspec(property(get = _get_Vertical, put = _set_Vertical)) bool Vertical;
    int _get_Min() { return (int)GetInt("Min"); }
    void _set_Min(int v) { SetInt("Min", (int)v); }
    __declspec(property(get = _get_Min, put = _set_Min)) int Min;
    int _get_Max() { return (int)GetInt("Max"); }
    void _set_Max(int v) { SetInt("Max", (int)v); }
    __declspec(property(get = _get_Max, put = _set_Max)) int Max;
    int _get_Position() { return (int)GetInt("Position"); }
    void _set_Position(int v) { SetInt("Position", (int)v); }
    __declspec(property(get = _get_Position, put = _set_Position)) int Position;
    int _get_SmallChange() { return (int)GetInt("SmallChange"); }
    void _set_SmallChange(int v) { SetInt("SmallChange", (int)v); }
    __declspec(property(get = _get_SmallChange, put = _set_SmallChange)) int SmallChange;
    int _get_LargeChange() { return (int)GetInt("LargeChange"); }
    void _set_LargeChange(int v) { SetInt("LargeChange", (int)v); }
    __declspec(property(get = _get_LargeChange, put = _set_LargeChange)) int LargeChange;
    int _get_PageSize() { return (int)GetInt("PageSize"); }
    void _set_PageSize(int v) { SetInt("PageSize", (int)v); }
    __declspec(property(get = _get_PageSize, put = _set_PageSize)) int PageSize;
    TScrollBarKind _get_Kind() { return (TScrollBarKind)GetInt("Kind"); }
    void _set_Kind(TScrollBarKind v) { SetInt("Kind", (int)v); }
    __declspec(property(get = _get_Kind, put = _set_Kind)) TScrollBarKind Kind;
};

/* Up-down: Two arrows, up and down */
class TUpDown : public TWinControl {
public:
    explicit TUpDown(TComponent *AOwner) : TWinControl(AOwner, "TUpDown") {}
    TUpDown(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    int _get_Min() { return (int)GetInt("Min"); }
    void _set_Min(int v) { SetInt("Min", (int)v); }
    __declspec(property(get = _get_Min, put = _set_Min)) int Min;
    int _get_Max() { return (int)GetInt("Max"); }
    void _set_Max(int v) { SetInt("Max", (int)v); }
    __declspec(property(get = _get_Max, put = _set_Max)) int Max;
    int _get_Position() { return (int)GetInt("Position"); }
    void _set_Position(int v) { SetInt("Position", (int)v); }
    __declspec(property(get = _get_Position, put = _set_Position)) int Position;
    int _get_Increment() { return (int)GetInt("Increment"); }
    void _set_Increment(int v) { SetInt("Increment", (int)v); }
    __declspec(property(get = _get_Increment, put = _set_Increment)) int Increment;
    bool _get_Wrap() { return GetBool("Wrap"); }
    void _set_Wrap(bool v) { SetBool("Wrap", v); }
    __declspec(property(get = _get_Wrap, put = _set_Wrap)) bool Wrap;
};

/* Rich edit: Text of many lines in fonts, sizes and colours */
class TRichEdit : public TWinControl {
public:
    explicit TRichEdit(TComponent *AOwner) : TWinControl(AOwner, "TRichEdit") {}
    TRichEdit(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    bool _get_ReadOnly() { return GetBool("ReadOnly"); }
    void _set_ReadOnly(bool v) { SetBool("ReadOnly", v); }
    __declspec(property(get = _get_ReadOnly, put = _set_ReadOnly)) bool ReadOnly;
    bool _get_WordWrap() { return GetBool("WordWrap"); }
    void _set_WordWrap(bool v) { SetBool("WordWrap", v); }
    __declspec(property(get = _get_WordWrap, put = _set_WordWrap)) bool WordWrap;
    TSubObject *_sub_SelAttributes() { return Sub("SelAttributes"); }
    __declspec(property(get = _sub_SelAttributes)) TSubObject *SelAttributes;
    void _set_SelText(const String & v) { SetStr("SelText", v); }
    __declspec(property(put = _set_SelText)) String SelText;
    void Append(const String & p0)
    {
        AxValue a_[] = { V(p0) };
        Call("Append", a_, 1);
    }
    void Select(int p0, int p1)
    {
        AxValue a_[] = { V(p0), V(p1) };
        Call("Select", a_, 2);
    }
    void ApplyToSelection()
    {
        Call("ApplyToSelection");
    }
    void Clear()
    {
        Call("Clear");
    }
    TStrings *_list_Lines() { return List("Lines"); }
    __declspec(property(get = _list_Lines)) TStrings *Lines;
};

/* Text view: Text of many lines */
class TMemo : public TWinControl {
public:
    explicit TMemo(TComponent *AOwner) : TWinControl(AOwner, "TMemo") {}
    TMemo(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    bool _get_ReadOnly() { return GetBool("ReadOnly"); }
    void _set_ReadOnly(bool v) { SetBool("ReadOnly", v); }
    __declspec(property(get = _get_ReadOnly, put = _set_ReadOnly)) bool ReadOnly;
    bool _get_WordWrap() { return GetBool("WordWrap"); }
    void _set_WordWrap(bool v) { SetBool("WordWrap", v); }
    __declspec(property(get = _get_WordWrap, put = _set_WordWrap)) bool WordWrap;
    TStrings *_list_Lines() { return List("Lines"); }
    __declspec(property(get = _list_Lines)) TStrings *Lines;
    TScrollStyle _get_ScrollBars() { return (TScrollStyle)GetInt("ScrollBars"); }
    void _set_ScrollBars(TScrollStyle v) { SetInt("ScrollBars", (int)v); }
    __declspec(property(get = _get_ScrollBars, put = _set_ScrollBars)) TScrollStyle ScrollBars;
    int _get_SelStart() { return (int)GetInt("SelStart"); }
    void _set_SelStart(int v) { SetInt("SelStart", (int)v); }
    __declspec(property(get = _get_SelStart, put = _set_SelStart)) int SelStart;
    int _get_SelLength() { return (int)GetInt("SelLength"); }
    void _set_SelLength(int v) { SetInt("SelLength", (int)v); }
    __declspec(property(get = _get_SelLength, put = _set_SelLength)) int SelLength;
};

/* Progress bar: How far something has got */
class TProgressBar : public TWinControl {
public:
    explicit TProgressBar(TComponent *AOwner) : TWinControl(AOwner, "TProgressBar") {}
    TProgressBar(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    double _get_Position() { return GetReal("Position"); }
    void _set_Position(double v) { SetReal("Position", v); }
    __declspec(property(get = _get_Position, put = _set_Position)) double Position;
    double _get_Min() { return GetReal("Min"); }
    void _set_Min(double v) { SetReal("Min", v); }
    __declspec(property(get = _get_Min, put = _set_Min)) double Min;
    double _get_Max() { return GetReal("Max"); }
    void _set_Max(double v) { SetReal("Max", v); }
    __declspec(property(get = _get_Max, put = _set_Max)) double Max;
};

/* Image: A picture */
class TImage : public TGraphicControl {
public:
    explicit TImage(TComponent *AOwner) : TGraphicControl(AOwner, "TImage") {}
    TImage(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    String _get_Picture() { return GetStr("Picture"); }
    void _set_Picture(const String & v) { SetStr("Picture", v); }
    __declspec(property(get = _get_Picture, put = _set_Picture)) String Picture;
    bool _get_Stretch() { return GetBool("Stretch"); }
    void _set_Stretch(bool v) { SetBool("Stretch", v); }
    __declspec(property(get = _get_Stretch, put = _set_Stretch)) bool Stretch;
};

/* Picture box: A picture, a colour, and what the program draws */
class TPictureBox : public TGraphicControl {
public:
    explicit TPictureBox(TComponent *AOwner) : TGraphicControl(AOwner, "TPictureBox") {}
    TPictureBox(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    String _get_Picture() { return GetStr("Picture"); }
    void _set_Picture(const String & v) { SetStr("Picture", v); }
    __declspec(property(get = _get_Picture, put = _set_Picture)) String Picture;
    void Refresh()
    {
        Call("Refresh");
    }
};

/* Shape: A rectangle, a square, an oval or a circle */
class TShape : public TGraphicControl {
public:
    explicit TShape(TComponent *AOwner) : TGraphicControl(AOwner, "TShape") {}
    TShape(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    TShapeType _get_Shape() { return (TShapeType)GetInt("Shape"); }
    void _set_Shape(TShapeType v) { SetInt("Shape", (int)v); }
    __declspec(property(get = _get_Shape, put = _set_Shape)) TShapeType Shape;
    TSubObject *_sub_Pen() { return Sub("Pen"); }
    __declspec(property(get = _sub_Pen)) TSubObject *Pen;
    TSubObject *_sub_Brush() { return Sub("Brush"); }
    __declspec(property(get = _sub_Brush)) TSubObject *Brush;
};

/* Table view: Rows and columns */
class TListView : public TWinControl {
public:
    explicit TListView(TComponent *AOwner) : TWinControl(AOwner, "TListView") {}
    TListView(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Columns() { return List("Columns"); }
    __declspec(property(get = _list_Columns)) TStrings *Columns;
    bool _get_MultiSelect() { return GetBool("MultiSelect"); }
    void _set_MultiSelect(bool v) { SetBool("MultiSelect", v); }
    __declspec(property(get = _get_MultiSelect, put = _set_MultiSelect)) bool MultiSelect;
    bool _get_RowSelect() { return GetBool("RowSelect"); }
    void _set_RowSelect(bool v) { SetBool("RowSelect", v); }
    __declspec(property(get = _get_RowSelect, put = _set_RowSelect)) bool RowSelect;
    bool _get_GridLines() { return GetBool("GridLines"); }
    void _set_GridLines(bool v) { SetBool("GridLines", v); }
    __declspec(property(get = _get_GridLines, put = _set_GridLines)) bool GridLines;
    int _get_ViewStyle() { return (int)GetInt("ViewStyle"); }
    void _set_ViewStyle(int v) { SetInt("ViewStyle", (int)v); }
    __declspec(property(get = _get_ViewStyle, put = _set_ViewStyle)) int ViewStyle;
};

/* Web view: A web page */
class TWebBrowser : public TWinControl {
public:
    explicit TWebBrowser(TComponent *AOwner) : TWinControl(AOwner, "TWebBrowser") {}
    TWebBrowser(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    String _get_URL() { return GetStr("URL"); }
    void _set_URL(const String & v) { SetStr("URL", v); }
    __declspec(property(get = _get_URL, put = _set_URL)) String URL;
    void Navigate(const String & p0)
    {
        AxValue a_[] = { V(p0) };
        Call("Navigate", a_, 1);
    }
};

/* View: A surface the program draws (its OnDraw) */
class TPaintBox : public TGraphicControl {
public:
    explicit TPaintBox(TComponent *AOwner) : TGraphicControl(AOwner, "TPaintBox") {}
    TPaintBox(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    bool _get_Scrollbars() { return GetBool("Scrollbars"); }
    void _set_Scrollbars(bool v) { SetBool("Scrollbars", v); }
    __declspec(property(get = _get_Scrollbars, put = _set_Scrollbars)) bool Scrollbars;
};

/* Horizontal line: A horizontal line */
class THLine : public TGraphicControl {
public:
    explicit THLine(TComponent *AOwner) : TGraphicControl(AOwner, "THLine") {}
    THLine(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    double _get_Length() { return GetReal("Length"); }
    void _set_Length(double v) { SetReal("Length", v); }
    __declspec(property(get = _get_Length, put = _set_Length)) double Length;
};

/* Vertical line: A vertical line */
class TVLine : public TGraphicControl {
public:
    explicit TVLine(TComponent *AOwner) : TGraphicControl(AOwner, "TVLine") {}
    TVLine(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    double _get_Length() { return GetReal("Length"); }
    void _set_Length(double v) { SetReal("Length", v); }
    __declspec(property(get = _get_Length, put = _set_Length)) double Length;
};

/* Line: A line from X1, Y1 to X2, Y2 */
class TLine : public TGraphicControl {
public:
    explicit TLine(TComponent *AOwner) : TGraphicControl(AOwner, "TLine") {}
    TLine(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    double _get_X1() { return GetReal("X1"); }
    void _set_X1(double v) { SetReal("X1", v); }
    __declspec(property(get = _get_X1, put = _set_X1)) double X1;
    double _get_Y1() { return GetReal("Y1"); }
    void _set_Y1(double v) { SetReal("Y1", v); }
    __declspec(property(get = _get_Y1, put = _set_Y1)) double Y1;
    double _get_X2() { return GetReal("X2"); }
    void _set_X2(double v) { SetReal("X2", v); }
    __declspec(property(get = _get_X2, put = _set_X2)) double X2;
    double _get_Y2() { return GetReal("Y2"); }
    void _set_Y2(double v) { SetReal("Y2", v); }
    __declspec(property(get = _get_Y2, put = _set_Y2)) double Y2;
    TSubObject *_sub_Pen() { return Sub("Pen"); }
    __declspec(property(get = _sub_Pen)) TSubObject *Pen;
    int _get_BorderStyle() { return (int)GetInt("BorderStyle"); }
    void _set_BorderStyle(int v) { SetInt("BorderStyle", (int)v); }
    __declspec(property(get = _get_BorderStyle, put = _set_BorderStyle)) int BorderStyle;
};

/* Data control: Four buttons that go through records: first, previous, next, last */
class TDataControl : public TGraphicControl {
public:
    explicit TDataControl(TComponent *AOwner) : TGraphicControl(AOwner, "TDataControl") {}
    TDataControl(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    int _get_Button() { return (int)GetInt("Button"); }
    __declspec(property(get = _get_Button)) int Button;
};

/* Menu item: A menu of the menu bar, or an item of one */
class TMenuItem : public TComponent {
public:
    explicit TMenuItem(TComponent *AOwner) : TComponent(AOwner, "TMenuItem") {}
    TMenuItem(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    String _get_Caption() { return GetStr("Caption"); }
    void _set_Caption(const String & v) { SetStr("Caption", v); }
    __declspec(property(get = _get_Caption, put = _set_Caption)) String Caption;
    bool _get_Checked() { return GetBool("Checked"); }
    void _set_Checked(bool v) { SetBool("Checked", v); }
    __declspec(property(get = _get_Checked, put = _set_Checked)) bool Checked;
    bool _get_Enabled() { return GetBool("Enabled"); }
    void _set_Enabled(bool v) { SetBool("Enabled", v); }
    __declspec(property(get = _get_Enabled, put = _set_Enabled)) bool Enabled;
    bool _get_Visible() { return GetBool("Visible"); }
    void _set_Visible(bool v) { SetBool("Visible", v); }
    __declspec(property(get = _get_Visible, put = _set_Visible)) bool Visible;
    String _get_ShortCut() { return GetStr("ShortCut"); }
    void _set_ShortCut(const String & v) { SetStr("ShortCut", v); }
    __declspec(property(get = _get_ShortCut, put = _set_ShortCut)) String ShortCut;
    bool _get_RadioItem() { return GetBool("RadioItem"); }
    void _set_RadioItem(bool v) { SetBool("RadioItem", v); }
    __declspec(property(get = _get_RadioItem, put = _set_RadioItem)) bool RadioItem;
};

/* Timer: Calls its OnTimer every Interval milliseconds */
class TTimer : public TComponent {
public:
    explicit TTimer(TComponent *AOwner) : TComponent(AOwner, "TTimer") {}
    TTimer(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    int _get_Interval() { return (int)GetInt("Interval"); }
    void _set_Interval(int v) { SetInt("Interval", (int)v); }
    __declspec(property(get = _get_Interval, put = _set_Interval)) int Interval;
    bool _get_Enabled() { return GetBool("Enabled"); }
    void _set_Enabled(bool v) { SetBool("Enabled", v); }
    __declspec(property(get = _get_Enabled, put = _set_Enabled)) bool Enabled;
};

/* Open dialog: The system's dialog to choose a file to open */
class TOpenDialog : public TComponent {
public:
    explicit TOpenDialog(TComponent *AOwner) : TComponent(AOwner, "TOpenDialog") {}
    TOpenDialog(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    String _get_Title() { return GetStr("Title"); }
    void _set_Title(const String & v) { SetStr("Title", v); }
    __declspec(property(get = _get_Title, put = _set_Title)) String Title;
    String _get_Filter() { return GetStr("Filter"); }
    void _set_Filter(const String & v) { SetStr("Filter", v); }
    __declspec(property(get = _get_Filter, put = _set_Filter)) String Filter;
    int _get_FilterIndex() { return (int)GetInt("FilterIndex"); }
    void _set_FilterIndex(int v) { SetInt("FilterIndex", (int)v); }
    __declspec(property(get = _get_FilterIndex, put = _set_FilterIndex)) int FilterIndex;
    String _get_InitialDir() { return GetStr("InitialDir"); }
    void _set_InitialDir(const String & v) { SetStr("InitialDir", v); }
    __declspec(property(get = _get_InitialDir, put = _set_InitialDir)) String InitialDir;
    String _get_DefaultExt() { return GetStr("DefaultExt"); }
    void _set_DefaultExt(const String & v) { SetStr("DefaultExt", v); }
    __declspec(property(get = _get_DefaultExt, put = _set_DefaultExt)) String DefaultExt;
    String _get_FileName() { return GetStr("FileName"); }
    void _set_FileName(const String & v) { SetStr("FileName", v); }
    __declspec(property(get = _get_FileName, put = _set_FileName)) String FileName;
    String _get_FileTitle() { return GetStr("FileTitle"); }
    __declspec(property(get = _get_FileTitle)) String FileTitle;
    bool Execute()
    {
        return (bool)Call("Execute").i;
    }
};

/* Save dialog: The system's dialog to choose where to save a file */
class TSaveDialog : public TComponent {
public:
    explicit TSaveDialog(TComponent *AOwner) : TComponent(AOwner, "TSaveDialog") {}
    TSaveDialog(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    String _get_Title() { return GetStr("Title"); }
    void _set_Title(const String & v) { SetStr("Title", v); }
    __declspec(property(get = _get_Title, put = _set_Title)) String Title;
    String _get_Filter() { return GetStr("Filter"); }
    void _set_Filter(const String & v) { SetStr("Filter", v); }
    __declspec(property(get = _get_Filter, put = _set_Filter)) String Filter;
    int _get_FilterIndex() { return (int)GetInt("FilterIndex"); }
    void _set_FilterIndex(int v) { SetInt("FilterIndex", (int)v); }
    __declspec(property(get = _get_FilterIndex, put = _set_FilterIndex)) int FilterIndex;
    String _get_InitialDir() { return GetStr("InitialDir"); }
    void _set_InitialDir(const String & v) { SetStr("InitialDir", v); }
    __declspec(property(get = _get_InitialDir, put = _set_InitialDir)) String InitialDir;
    String _get_DefaultExt() { return GetStr("DefaultExt"); }
    void _set_DefaultExt(const String & v) { SetStr("DefaultExt", v); }
    __declspec(property(get = _get_DefaultExt, put = _set_DefaultExt)) String DefaultExt;
    String _get_FileName() { return GetStr("FileName"); }
    void _set_FileName(const String & v) { SetStr("FileName", v); }
    __declspec(property(get = _get_FileName, put = _set_FileName)) String FileName;
    String _get_FileTitle() { return GetStr("FileTitle"); }
    __declspec(property(get = _get_FileTitle)) String FileTitle;
    bool Execute()
    {
        return (bool)Call("Execute").i;
    }
};

/* Folder dialog: The system's dialog to choose a folder */
class TSelectDirectoryDialog : public TComponent {
public:
    explicit TSelectDirectoryDialog(TComponent *AOwner) : TComponent(AOwner, "TSelectDirectoryDialog") {}
    TSelectDirectoryDialog(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    String _get_Title() { return GetStr("Title"); }
    void _set_Title(const String & v) { SetStr("Title", v); }
    __declspec(property(get = _get_Title, put = _set_Title)) String Title;
    String _get_InitialDir() { return GetStr("InitialDir"); }
    void _set_InitialDir(const String & v) { SetStr("InitialDir", v); }
    __declspec(property(get = _get_InitialDir, put = _set_InitialDir)) String InitialDir;
    String _get_FileName() { return GetStr("FileName"); }
    void _set_FileName(const String & v) { SetStr("FileName", v); }
    __declspec(property(get = _get_FileName, put = _set_FileName)) String FileName;
    bool Execute()
    {
        return (bool)Call("Execute").i;
    }
};

/* Colour dialog: The system's dialog to choose a colour */
class TColorDialog : public TComponent {
public:
    explicit TColorDialog(TComponent *AOwner) : TComponent(AOwner, "TColorDialog") {}
    TColorDialog(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    TColor _get_Color() { return (TColor)GetInt("Color"); }
    void _set_Color(TColor v) { SetInt("Color", (int)v); }
    __declspec(property(get = _get_Color, put = _set_Color)) TColor Color;
    bool Execute()
    {
        return (bool)Call("Execute").i;
    }
};

/* Font dialog: The system's dialog to choose a font */
class TFontDialog : public TComponent {
public:
    explicit TFontDialog(TComponent *AOwner) : TComponent(AOwner, "TFontDialog") {}
    TFontDialog(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    TSubObject *_sub_Font() { return Sub("Font"); }
    __declspec(property(get = _sub_Font)) TSubObject *Font;
    bool Execute()
    {
        return (bool)Call("Execute").i;
    }
};

/* Find dialog: Asks what to find; OnFind as the user asks for the next one */
class TFindDialog : public TComponent {
public:
    explicit TFindDialog(TComponent *AOwner) : TComponent(AOwner, "TFindDialog") {}
    TFindDialog(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    String _get_FindText() { return GetStr("FindText"); }
    void _set_FindText(const String & v) { SetStr("FindText", v); }
    __declspec(property(get = _get_FindText, put = _set_FindText)) String FindText;
    bool _get_MatchCase() { return GetBool("MatchCase"); }
    void _set_MatchCase(bool v) { SetBool("MatchCase", v); }
    __declspec(property(get = _get_MatchCase, put = _set_MatchCase)) bool MatchCase;
    bool _get_WholeWord() { return GetBool("WholeWord"); }
    void _set_WholeWord(bool v) { SetBool("WholeWord", v); }
    __declspec(property(get = _get_WholeWord, put = _set_WholeWord)) bool WholeWord;
    bool _get_Up() { return GetBool("Up"); }
    void _set_Up(bool v) { SetBool("Up", v); }
    __declspec(property(get = _get_Up, put = _set_Up)) bool Up;
    bool Execute()
    {
        return (bool)Call("Execute").i;
    }
    void CloseDialog()
    {
        Call("CloseDialog");
    }
};

/* Replace dialog: Asks what to find and what to put instead; OnFind, OnReplace */
class TReplaceDialog : public TComponent {
public:
    explicit TReplaceDialog(TComponent *AOwner) : TComponent(AOwner, "TReplaceDialog") {}
    TReplaceDialog(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    String _get_FindText() { return GetStr("FindText"); }
    void _set_FindText(const String & v) { SetStr("FindText", v); }
    __declspec(property(get = _get_FindText, put = _set_FindText)) String FindText;
    bool _get_MatchCase() { return GetBool("MatchCase"); }
    void _set_MatchCase(bool v) { SetBool("MatchCase", v); }
    __declspec(property(get = _get_MatchCase, put = _set_MatchCase)) bool MatchCase;
    bool _get_WholeWord() { return GetBool("WholeWord"); }
    void _set_WholeWord(bool v) { SetBool("WholeWord", v); }
    __declspec(property(get = _get_WholeWord, put = _set_WholeWord)) bool WholeWord;
    bool _get_Up() { return GetBool("Up"); }
    void _set_Up(bool v) { SetBool("Up", v); }
    __declspec(property(get = _get_Up, put = _set_Up)) bool Up;
    bool Execute()
    {
        return (bool)Call("Execute").i;
    }
    void CloseDialog()
    {
        Call("CloseDialog");
    }
    String _get_ReplaceText() { return GetStr("ReplaceText"); }
    void _set_ReplaceText(const String & v) { SetStr("ReplaceText", v); }
    __declspec(property(get = _get_ReplaceText, put = _set_ReplaceText)) String ReplaceText;
    bool _get_ReplaceAll() { return GetBool("ReplaceAll"); }
    __declspec(property(get = _get_ReplaceAll)) bool ReplaceAll;
};

/* Image list: Pictures by index */
class TImageList : public TComponent {
public:
    explicit TImageList(TComponent *AOwner) : TComponent(AOwner, "TImageList") {}
    TImageList(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    TStrings *_list_Images() { return List("Images"); }
    __declspec(property(get = _list_Images)) TStrings *Images;
    int _get_Count() { return (int)GetInt("Count"); }
    __declspec(property(get = _get_Count)) int Count;
    String _get_FileNames(int p0) { AxValue a_[] = { V(p0) }; return GetStr("FileNames", a_, 1); }
    __declspec(property(get = _get_FileNames)) String FileNames[];
    int Add(const String & p0)
    {
        AxValue a_[] = { V(p0) };
        return (int)Call("Add", a_, 1).i;
    }
    void Delete(int p0)
    {
        AxValue a_[] = { V(p0) };
        Call("Delete", a_, 1);
    }
    void Clear()
    {
        Call("Clear");
    }
};

/* Action list: Named actions, each enabled or not; OnExecute runs them */
class TActionList : public TComponent {
public:
    explicit TActionList(TComponent *AOwner) : TComponent(AOwner, "TActionList") {}
    TActionList(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    TStrings *_list_Actions() { return List("Actions"); }
    __declspec(property(get = _list_Actions)) TStrings *Actions;
    int _get_Count() { return (int)GetInt("Count"); }
    __declspec(property(get = _get_Count)) int Count;
    String _get_ActionNames(int p0) { AxValue a_[] = { V(p0) }; return GetStr("ActionNames", a_, 1); }
    __declspec(property(get = _get_ActionNames)) String ActionNames[];
    String _get_ActionName() { return GetStr("ActionName"); }
    __declspec(property(get = _get_ActionName)) String ActionName;
    bool Execute(const String & p0)
    {
        AxValue a_[] = { V(p0) };
        return (bool)Call("Execute", a_, 1).i;
    }
    void SetEnabled(const String & p0, bool p1)
    {
        AxValue a_[] = { V(p0), V(p1) };
        Call("SetEnabled", a_, 2);
    }
    bool IsEnabled(const String & p0)
    {
        AxValue a_[] = { V(p0) };
        return (bool)Call("IsEnabled", a_, 1).i;
    }
    void Add(const String & p0)
    {
        AxValue a_[] = { V(p0) };
        Call("Add", a_, 1);
    }
};

/* Popup menu: A menu of its own items, shown where the program says (Popup); each item's Click as for the menu bar's */
class TPopupMenu : public TComponent {
public:
    explicit TPopupMenu(TComponent *AOwner) : TComponent(AOwner, "TPopupMenu") {}
    TPopupMenu(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    int _get_Count() { return (int)GetInt("Count"); }
    __declspec(property(get = _get_Count)) int Count;
    void Popup(int p0, int p1)
    {
        AxValue a_[] = { V(p0), V(p1) };
        Call("Popup", a_, 2);
    }
    void PopupAtCursor()
    {
        Call("PopupAtCursor");
    }
};

/* Panel: A framed area with its own layout */
class TPanel : public TWinControl {
public:
    explicit TPanel(TComponent *AOwner) : TWinControl(AOwner, "TPanel") {}
    TPanel(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TBevelCut _get_BevelOuter() { return (TBevelCut)GetInt("BevelOuter"); }
    void _set_BevelOuter(TBevelCut v) { SetInt("BevelOuter", (int)v); }
    __declspec(property(get = _get_BevelOuter, put = _set_BevelOuter)) TBevelCut BevelOuter;
};

/* Group box: A titled frame around its own layout (VB6's Frame) */
class TGroupBox : public TWinControl {
public:
    explicit TGroupBox(TComponent *AOwner) : TWinControl(AOwner, "TGroupBox") {}
    TGroupBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
};

/* Scroll box: Its own layout, larger than its place, scrolled */
class TScrollBox : public TWinControl {
public:
    explicit TScrollBox(TComponent *AOwner) : TWinControl(AOwner, "TScrollBox") {}
    TScrollBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
};

/* Tool bar: A row of tool buttons (speed buttons) in its own layout */
class TToolBar : public TWinControl {
public:
    explicit TToolBar(TComponent *AOwner) : TWinControl(AOwner, "TToolBar") {}
    TToolBar(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    bool _get_ShowCaptions() { return GetBool("ShowCaptions"); }
    void _set_ShowCaptions(bool v) { SetBool("ShowCaptions", v); }
    __declspec(property(get = _get_ShowCaptions, put = _set_ShowCaptions)) bool ShowCaptions;
};

/* Radio group: Radio buttons from its items, in a titled frame */
class TRadioGroup : public TWinControl {
public:
    explicit TRadioGroup(TComponent *AOwner) : TWinControl(AOwner, "TRadioGroup") {}
    TRadioGroup(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Items() { return List("Items"); }
    __declspec(property(get = _list_Items)) TStrings *Items;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
};

/* Tab control: Tabs over one layout; OnChange as the user picks one */
class TTabControl : public TWinControl {
public:
    explicit TTabControl(TComponent *AOwner) : TWinControl(AOwner, "TTabControl") {}
    TTabControl(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Tabs() { return List("Tabs"); }
    __declspec(property(get = _list_Tabs)) TStrings *Tabs;
    int _get_TabIndex() { return (int)GetInt("TabIndex"); }
    void _set_TabIndex(int v) { SetInt("TabIndex", (int)v); }
    __declspec(property(get = _get_TabIndex, put = _set_TabIndex)) int TabIndex;
    int _get_TabCount() { return (int)GetInt("TabCount"); }
    __declspec(property(get = _get_TabCount)) int TabCount;
    String _get_TabText(int p0) { AxValue a_[] = { V(p0) }; return GetStr("TabText", a_, 1); }
    __declspec(property(get = _get_TabText)) String TabText[];
};

/* Page control: Pages under tabs: each column of its layout is a page */
class TPageControl : public TWinControl {
public:
    explicit TPageControl(TComponent *AOwner) : TWinControl(AOwner, "TPageControl") {}
    TPageControl(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Pages() { return List("Pages"); }
    __declspec(property(get = _list_Pages)) TStrings *Pages;
    int _get_ActivePageIndex() { return (int)GetInt("ActivePageIndex"); }
    void _set_ActivePageIndex(int v) { SetInt("ActivePageIndex", (int)v); }
    __declspec(property(get = _get_ActivePageIndex, put = _set_ActivePageIndex)) int ActivePageIndex;
    int _get_PageCount() { return (int)GetInt("PageCount"); }
    __declspec(property(get = _get_PageCount)) int PageCount;
};

/* Splitter: Its layout's two cells (two columns or two rows) with a bar between them the user drags; Position: the first one's size */
class TSplitter : public TWinControl {
public:
    explicit TSplitter(TComponent *AOwner) : TWinControl(AOwner, "TSplitter") {}
    TSplitter(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    int _get_Position() { return (int)GetInt("Position"); }
    void _set_Position(int v) { SetInt("Position", (int)v); }
    __declspec(property(get = _get_Position, put = _set_Position)) int Position;
};

/* Bevel: A sunken or raised line or box */
class TBevel : public TGraphicControl {
public:
    explicit TBevel(TComponent *AOwner) : TGraphicControl(AOwner, "TBevel") {}
    TBevel(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    TBevelShape _get_Shape() { return (TBevelShape)GetInt("Shape"); }
    void _set_Shape(TBevelShape v) { SetInt("Shape", (int)v); }
    __declspec(property(get = _get_Shape, put = _set_Shape)) TBevelShape Shape;
    TBevelStyle _get_Style() { return (TBevelStyle)GetInt("Style"); }
    void _set_Style(TBevelStyle v) { SetInt("Style", (int)v); }
    __declspec(property(get = _get_Style, put = _set_Style)) TBevelStyle Style;
};

/* Header: Column titles in sections; OnClick tells which (ClickedSection) */
class THeaderControl : public TWinControl {
public:
    explicit THeaderControl(TComponent *AOwner) : TWinControl(AOwner, "THeaderControl") {}
    THeaderControl(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Sections() { return List("Sections"); }
    __declspec(property(get = _list_Sections)) TStrings *Sections;
    int _get_SectionCount() { return (int)GetInt("SectionCount"); }
    __declspec(property(get = _get_SectionCount)) int SectionCount;
    String _get_SectionText(int p0) { AxValue a_[] = { V(p0) }; return GetStr("SectionText", a_, 1); }
    __declspec(property(get = _get_SectionText)) String SectionText[];
    int _get_ClickedSection() { return (int)GetInt("ClickedSection"); }
    __declspec(property(get = _get_ClickedSection)) int ClickedSection;
    void AddSection(const String & p0)
    {
        AxValue a_[] = { V(p0) };
        Call("AddSection", a_, 1);
    }
    void ClearSections()
    {
        Call("ClearSections");
    }
};

/* String grid: Rows and columns of text; a click or an arrow key chooses a cell */
class TStringGrid : public TWinControl {
public:
    explicit TStringGrid(TComponent *AOwner) : TWinControl(AOwner, "TStringGrid") {}
    TStringGrid(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    int _get_ColCount() { return (int)GetInt("ColCount"); }
    void _set_ColCount(int v) { SetInt("ColCount", (int)v); }
    __declspec(property(get = _get_ColCount, put = _set_ColCount)) int ColCount;
    int _get_RowCount() { return (int)GetInt("RowCount"); }
    void _set_RowCount(int v) { SetInt("RowCount", (int)v); }
    __declspec(property(get = _get_RowCount, put = _set_RowCount)) int RowCount;
    int _get_FixedCols() { return (int)GetInt("FixedCols"); }
    void _set_FixedCols(int v) { SetInt("FixedCols", (int)v); }
    __declspec(property(get = _get_FixedCols, put = _set_FixedCols)) int FixedCols;
    int _get_FixedRows() { return (int)GetInt("FixedRows"); }
    void _set_FixedRows(int v) { SetInt("FixedRows", (int)v); }
    __declspec(property(get = _get_FixedRows, put = _set_FixedRows)) int FixedRows;
    int _get_Col() { return (int)GetInt("Col"); }
    void _set_Col(int v) { SetInt("Col", (int)v); }
    __declspec(property(get = _get_Col, put = _set_Col)) int Col;
    int _get_Row() { return (int)GetInt("Row"); }
    void _set_Row(int v) { SetInt("Row", (int)v); }
    __declspec(property(get = _get_Row, put = _set_Row)) int Row;
    double _get_DefaultColWidth() { return GetReal("DefaultColWidth"); }
    void _set_DefaultColWidth(double v) { SetReal("DefaultColWidth", v); }
    __declspec(property(get = _get_DefaultColWidth, put = _set_DefaultColWidth)) double DefaultColWidth;
    double _get_DefaultRowHeight() { return GetReal("DefaultRowHeight"); }
    void _set_DefaultRowHeight(double v) { SetReal("DefaultRowHeight", v); }
    __declspec(property(get = _get_DefaultRowHeight, put = _set_DefaultRowHeight)) double DefaultRowHeight;
    String _get_Cells(int p0, int p1) { AxValue a_[] = { V(p0), V(p1) }; return GetStr("Cells", a_, 2); }
    void _set_Cells(int p0, int p1, const String & v) { AxValue a_[] = { V(p0), V(p1) }; SetStr("Cells", v, a_, 2); }
    __declspec(property(get = _get_Cells, put = _set_Cells)) String Cells[][];
    void SetCell(int p0, int p1, const String & p2)
    {
        AxValue a_[] = { V(p0), V(p1), V(p2) };
        Call("SetCell", a_, 3);
    }
};

/* Draw grid: Rows and columns the program draws, a cell at a time (OnDrawCell) */
class TDrawGrid : public TWinControl {
public:
    explicit TDrawGrid(TComponent *AOwner) : TWinControl(AOwner, "TDrawGrid") {}
    TDrawGrid(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    int _get_ColCount() { return (int)GetInt("ColCount"); }
    void _set_ColCount(int v) { SetInt("ColCount", (int)v); }
    __declspec(property(get = _get_ColCount, put = _set_ColCount)) int ColCount;
    int _get_RowCount() { return (int)GetInt("RowCount"); }
    void _set_RowCount(int v) { SetInt("RowCount", (int)v); }
    __declspec(property(get = _get_RowCount, put = _set_RowCount)) int RowCount;
    int _get_FixedCols() { return (int)GetInt("FixedCols"); }
    void _set_FixedCols(int v) { SetInt("FixedCols", (int)v); }
    __declspec(property(get = _get_FixedCols, put = _set_FixedCols)) int FixedCols;
    int _get_FixedRows() { return (int)GetInt("FixedRows"); }
    void _set_FixedRows(int v) { SetInt("FixedRows", (int)v); }
    __declspec(property(get = _get_FixedRows, put = _set_FixedRows)) int FixedRows;
    int _get_Col() { return (int)GetInt("Col"); }
    void _set_Col(int v) { SetInt("Col", (int)v); }
    __declspec(property(get = _get_Col, put = _set_Col)) int Col;
    int _get_Row() { return (int)GetInt("Row"); }
    void _set_Row(int v) { SetInt("Row", (int)v); }
    __declspec(property(get = _get_Row, put = _set_Row)) int Row;
    double _get_DefaultColWidth() { return GetReal("DefaultColWidth"); }
    void _set_DefaultColWidth(double v) { SetReal("DefaultColWidth", v); }
    __declspec(property(get = _get_DefaultColWidth, put = _set_DefaultColWidth)) double DefaultColWidth;
    double _get_DefaultRowHeight() { return GetReal("DefaultRowHeight"); }
    void _set_DefaultRowHeight(double v) { SetReal("DefaultRowHeight", v); }
    __declspec(property(get = _get_DefaultRowHeight, put = _set_DefaultRowHeight)) double DefaultRowHeight;
    int _get_DrawCol() { return (int)GetInt("DrawCol"); }
    __declspec(property(get = _get_DrawCol)) int DrawCol;
    int _get_DrawRow() { return (int)GetInt("DrawRow"); }
    __declspec(property(get = _get_DrawRow)) int DrawRow;
    double _get_CellWidth() { return GetReal("CellWidth"); }
    __declspec(property(get = _get_CellWidth)) double CellWidth;
    double _get_CellHeight() { return GetReal("CellHeight"); }
    __declspec(property(get = _get_CellHeight)) double CellHeight;
    void FillCell(int p0)
    {
        AxValue a_[] = { V(p0) };
        Call("FillCell", a_, 1);
    }
    void TextOut(double p0, double p1, const String & p2)
    {
        AxValue a_[] = { V(p0), V(p1), V(p2) };
        Call("TextOut", a_, 3);
    }
    void Line(double p0, double p1, double p2, double p3, int p4)
    {
        AxValue a_[] = { V(p0), V(p1), V(p2), V(p3), V(p4) };
        Call("Line", a_, 5);
    }
};

/* Tree view: Nodes under nodes, opened and closed; a click or an arrow key chooses one */
class TTreeView : public TWinControl {
public:
    explicit TTreeView(TComponent *AOwner) : TWinControl(AOwner, "TTreeView") {}
    TTreeView(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Items() { return List("Items"); }
    __declspec(property(get = _list_Items)) TStrings *Items;
    int _get_Count() { return (int)GetInt("Count"); }
    __declspec(property(get = _get_Count)) int Count;
    String _get_ItemText(int p0) { AxValue a_[] = { V(p0) }; return GetStr("ItemText", a_, 1); }
    void _set_ItemText(int p0, const String & v) { AxValue a_[] = { V(p0) }; SetStr("ItemText", v, a_, 1); }
    __declspec(property(get = _get_ItemText, put = _set_ItemText)) String ItemText[];
    int _get_ParentIndex(int p0) { AxValue a_[] = { V(p0) }; return (int)GetInt("ParentIndex", a_, 1); }
    __declspec(property(get = _get_ParentIndex)) int ParentIndex[];
    int _get_Selected() { return (int)GetInt("Selected"); }
    void _set_Selected(int v) { SetInt("Selected", (int)v); }
    __declspec(property(get = _get_Selected, put = _set_Selected)) int Selected;
    String _get_SelectedPath() { return GetStr("SelectedPath"); }
    __declspec(property(get = _get_SelectedPath)) String SelectedPath;
    int AddChild(int p0, const String & p1)
    {
        AxValue a_[] = { V(p0), V(p1) };
        return (int)Call("AddChild", a_, 2).i;
    }
    void Expand(int p0)
    {
        AxValue a_[] = { V(p0) };
        Call("Expand", a_, 1);
    }
    void Collapse(int p0)
    {
        AxValue a_[] = { V(p0) };
        Call("Collapse", a_, 1);
    }
    void Clear()
    {
        Call("Clear");
    }
};

/* Value list: Keys and their values, a row each */
class TValueListEditor : public TWinControl {
public:
    explicit TValueListEditor(TComponent *AOwner) : TWinControl(AOwner, "TValueListEditor") {}
    TValueListEditor(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TStrings *_list_Strings() { return List("Strings"); }
    __declspec(property(get = _list_Strings)) TStrings *Strings;
    int _get_Col() { return (int)GetInt("Col"); }
    void _set_Col(int v) { SetInt("Col", (int)v); }
    __declspec(property(get = _get_Col, put = _set_Col)) int Col;
    int _get_Row() { return (int)GetInt("Row"); }
    void _set_Row(int v) { SetInt("Row", (int)v); }
    __declspec(property(get = _get_Row, put = _set_Row)) int Row;
    double _get_DefaultColWidth() { return GetReal("DefaultColWidth"); }
    void _set_DefaultColWidth(double v) { SetReal("DefaultColWidth", v); }
    __declspec(property(get = _get_DefaultColWidth, put = _set_DefaultColWidth)) double DefaultColWidth;
    double _get_DefaultRowHeight() { return GetReal("DefaultRowHeight"); }
    void _set_DefaultRowHeight(double v) { SetReal("DefaultRowHeight", v); }
    __declspec(property(get = _get_DefaultRowHeight, put = _set_DefaultRowHeight)) double DefaultRowHeight;
    int _get_Count() { return (int)GetInt("Count"); }
    __declspec(property(get = _get_Count)) int Count;
    String _get_Keys(int p0) { AxValue a_[] = { V(p0) }; return GetStr("Keys", a_, 1); }
    void _set_Keys(int p0, const String & v) { AxValue a_[] = { V(p0) }; SetStr("Keys", v, a_, 1); }
    __declspec(property(get = _get_Keys, put = _set_Keys)) String Keys[];
    String _get_Values(const String & p0) { AxValue a_[] = { V(p0) }; return GetStr("Values", a_, 1); }
    void _set_Values(const String & p0, const String & v) { AxValue a_[] = { V(p0) }; SetStr("Values", v, a_, 1); }
    __declspec(property(get = _get_Values, put = _set_Values)) String Values[];
    void SetValue(const String & p0, const String & p1)
    {
        AxValue a_[] = { V(p0), V(p1) };
        Call("SetValue", a_, 2);
    }
    void InsertRow(const String & p0, const String & p1)
    {
        AxValue a_[] = { V(p0), V(p1) };
        Call("InsertRow", a_, 2);
    }
};

/* Month calendar: A month's days; a click or an arrow key chooses one */
class TMonthCalendar : public TWinControl {
public:
    explicit TMonthCalendar(TComponent *AOwner) : TWinControl(AOwner, "TMonthCalendar") {}
    TMonthCalendar(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    String _get_Date() { return GetStr("Date"); }
    void _set_Date(const String & v) { SetStr("Date", v); }
    __declspec(property(get = _get_Date, put = _set_Date)) String Date;
    TCalDayOfWeek _get_FirstDayOfWeek() { return (TCalDayOfWeek)GetInt("FirstDayOfWeek"); }
    void _set_FirstDayOfWeek(TCalDayOfWeek v) { SetInt("FirstDayOfWeek", (int)v); }
    __declspec(property(get = _get_FirstDayOfWeek, put = _set_FirstDayOfWeek)) TCalDayOfWeek FirstDayOfWeek;
    int _get_Year() { return (int)GetInt("Year"); }
    void _set_Year(int v) { SetInt("Year", (int)v); }
    __declspec(property(get = _get_Year, put = _set_Year)) int Year;
    int _get_Month() { return (int)GetInt("Month"); }
    void _set_Month(int v) { SetInt("Month", (int)v); }
    __declspec(property(get = _get_Month, put = _set_Month)) int Month;
    int _get_Day() { return (int)GetInt("Day"); }
    void _set_Day(int v) { SetInt("Day", (int)v); }
    __declspec(property(get = _get_Day, put = _set_Day)) int Day;
    int _get_DayOfWeek() { return (int)GetInt("DayOfWeek"); }
    __declspec(property(get = _get_DayOfWeek)) int DayOfWeek;
};

/* Colour box: A colour chosen from a list that drops down, each with its swatch */
class TColorBox : public TWinControl {
public:
    explicit TColorBox(TComponent *AOwner) : TWinControl(AOwner, "TColorBox") {}
    TColorBox(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    int _get_Style() { return (int)GetInt("Style"); }
    void _set_Style(int v) { SetInt("Style", (int)v); }
    __declspec(property(get = _get_Style, put = _set_Style)) int Style;
    TStrings *_list_CustomColors() { return List("CustomColors"); }
    __declspec(property(get = _list_CustomColors)) TStrings *CustomColors;
    TColor _get_Selected() { return (TColor)GetInt("Selected"); }
    void _set_Selected(TColor v) { SetInt("Selected", (int)v); }
    __declspec(property(get = _get_Selected, put = _set_Selected)) TColor Selected;
    int _get_ItemIndex() { return (int)GetInt("ItemIndex"); }
    void _set_ItemIndex(int v) { SetInt("ItemIndex", (int)v); }
    __declspec(property(get = _get_ItemIndex, put = _set_ItemIndex)) int ItemIndex;
    int _get_Count() { return (int)GetInt("Count"); }
    __declspec(property(get = _get_Count)) int Count;
    TColor _get_Colors(int p0) { AxValue a_[] = { V(p0) }; return (TColor)GetInt("Colors", a_, 1); }
    __declspec(property(get = _get_Colors)) TColor Colors[];
    String _get_ColorNames(int p0) { AxValue a_[] = { V(p0) }; return GetStr("ColorNames", a_, 1); }
    __declspec(property(get = _get_ColorNames)) String ColorNames[];
    void AddColor(int p0, const String & p1)
    {
        AxValue a_[] = { V(p0), V(p1) };
        Call("AddColor", a_, 2);
    }
};

/* Date and time picker: A date (or a time) whose parts the arrow keys change; a calendar drops down */
class TDateTimePicker : public TWinControl {
public:
    explicit TDateTimePicker(TComponent *AOwner) : TWinControl(AOwner, "TDateTimePicker") {}
    TDateTimePicker(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    String _get_Date() { return GetStr("Date"); }
    void _set_Date(const String & v) { SetStr("Date", v); }
    __declspec(property(get = _get_Date, put = _set_Date)) String Date;
    String _get_Time() { return GetStr("Time"); }
    void _set_Time(const String & v) { SetStr("Time", v); }
    __declspec(property(get = _get_Time, put = _set_Time)) String Time;
    TDateTimeKind _get_Kind() { return (TDateTimeKind)GetInt("Kind"); }
    void _set_Kind(TDateTimeKind v) { SetInt("Kind", (int)v); }
    __declspec(property(get = _get_Kind, put = _set_Kind)) TDateTimeKind Kind;
    int _get_Year() { return (int)GetInt("Year"); }
    void _set_Year(int v) { SetInt("Year", (int)v); }
    __declspec(property(get = _get_Year, put = _set_Year)) int Year;
    int _get_Month() { return (int)GetInt("Month"); }
    void _set_Month(int v) { SetInt("Month", (int)v); }
    __declspec(property(get = _get_Month, put = _set_Month)) int Month;
    int _get_Day() { return (int)GetInt("Day"); }
    void _set_Day(int v) { SetInt("Day", (int)v); }
    __declspec(property(get = _get_Day, put = _set_Day)) int Day;
    int _get_DayOfWeek() { return (int)GetInt("DayOfWeek"); }
    __declspec(property(get = _get_DayOfWeek)) int DayOfWeek;
    int _get_Hour() { return (int)GetInt("Hour"); }
    void _set_Hour(int v) { SetInt("Hour", (int)v); }
    __declspec(property(get = _get_Hour, put = _set_Hour)) int Hour;
    int _get_Minute() { return (int)GetInt("Minute"); }
    void _set_Minute(int v) { SetInt("Minute", (int)v); }
    __declspec(property(get = _get_Minute, put = _set_Minute)) int Minute;
    int _get_Second() { return (int)GetInt("Second"); }
    void _set_Second(int v) { SetInt("Second", (int)v); }
    __declspec(property(get = _get_Second, put = _set_Second)) int Second;
};

/* Button with picture: A push button with a picture beside its caption */
class TBitBtn : public TWinControl {
public:
    explicit TBitBtn(TComponent *AOwner) : TWinControl(AOwner, "TBitBtn") {}
    TBitBtn(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    String _get_Glyph() { return GetStr("Glyph"); }
    void _set_Glyph(const String & v) { SetStr("Glyph", v); }
    __declspec(property(get = _get_Glyph, put = _set_Glyph)) String Glyph;
    bool _get_Default() { return GetBool("Default"); }
    void _set_Default(bool v) { SetBool("Default", v); }
    __declspec(property(get = _get_Default, put = _set_Default)) bool Default;
    bool _get_Cancel() { return GetBool("Cancel"); }
    void _set_Cancel(bool v) { SetBool("Cancel", v); }
    __declspec(property(get = _get_Cancel, put = _set_Cancel)) bool Cancel;
    int _get_ModalResult() { return (int)GetInt("ModalResult"); }
    void _set_ModalResult(int v) { SetInt("ModalResult", (int)v); }
    __declspec(property(get = _get_ModalResult, put = _set_ModalResult)) int ModalResult;
    TBitBtnKind _get_Kind() { return (TBitBtnKind)GetInt("Kind"); }
    void _set_Kind(TBitBtnKind v) { SetInt("Kind", (int)v); }
    __declspec(property(get = _get_Kind, put = _set_Kind)) TBitBtnKind Kind;
};

/* Speed button: A flat button with a picture, as tool bars have */
class TSpeedButton : public TGraphicControl {
public:
    explicit TSpeedButton(TComponent *AOwner) : TGraphicControl(AOwner, "TSpeedButton") {}
    TSpeedButton(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    String _get_Glyph() { return GetStr("Glyph"); }
    void _set_Glyph(const String & v) { SetStr("Glyph", v); }
    __declspec(property(get = _get_Glyph, put = _set_Glyph)) String Glyph;
    bool _get_Down() { return GetBool("Down"); }
    void _set_Down(bool v) { SetBool("Down", v); }
    __declspec(property(get = _get_Down, put = _set_Down)) bool Down;
    int _get_GroupIndex() { return (int)GetInt("GroupIndex"); }
    void _set_GroupIndex(int v) { SetInt("GroupIndex", (int)v); }
    __declspec(property(get = _get_GroupIndex, put = _set_GroupIndex)) int GroupIndex;
    bool _get_Flat() { return GetBool("Flat"); }
    void _set_Flat(bool v) { SetBool("Flat", v); }
    __declspec(property(get = _get_Flat, put = _set_Flat)) bool Flat;
    bool _get_AllowAllUp() { return GetBool("AllowAllUp"); }
    void _set_AllowAllUp(bool v) { SetBool("AllowAllUp", v); }
    __declspec(property(get = _get_AllowAllUp, put = _set_AllowAllUp)) bool AllowAllUp;
};

/* Labeled edit: An edit with its caption beside it */
class TLabeledEdit : public TWinControl {
public:
    explicit TLabeledEdit(TComponent *AOwner) : TWinControl(AOwner, "TLabeledEdit") {}
    TLabeledEdit(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TSubObject *_sub_EditLabel() { return Sub("EditLabel"); }
    __declspec(property(get = _sub_EditLabel)) TSubObject *EditLabel;
    String _get_TextHint() { return GetStr("TextHint"); }
    void _set_TextHint(const String & v) { SetStr("TextHint", v); }
    __declspec(property(get = _get_TextHint, put = _set_TextHint)) String TextHint;
    bool _get_Password() { return GetBool("Password"); }
    void _set_Password(bool v) { SetBool("Password", v); }
    __declspec(property(get = _get_Password, put = _set_Password)) bool Password;
    bool _get_ReadOnly() { return GetBool("ReadOnly"); }
    void _set_ReadOnly(bool v) { SetBool("ReadOnly", v); }
    __declspec(property(get = _get_ReadOnly, put = _set_ReadOnly)) bool ReadOnly;
};

/* Static text: A label in a frame */
class TStaticText : public TWinControl {
public:
    explicit TStaticText(TComponent *AOwner) : TWinControl(AOwner, "TStaticText") {}
    TStaticText(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    TAlignment _get_Alignment() { return (TAlignment)GetInt("Alignment"); }
    void _set_Alignment(TAlignment v) { SetInt("Alignment", (int)v); }
    __declspec(property(get = _get_Alignment, put = _set_Alignment)) TAlignment Alignment;
};

/* Status bar: A bar with a line of text, for a form's bottom */
class TStatusBar : public TWinControl {
public:
    explicit TStatusBar(TComponent *AOwner) : TWinControl(AOwner, "TStatusBar") {}
    TStatusBar(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
    String _get_SimpleText() { return GetStr("SimpleText"); }
    void _set_SimpleText(const String & v) { SetStr("SimpleText", v); }
    __declspec(property(get = _get_SimpleText, put = _set_SimpleText)) String SimpleText;
    bool _get_SimplePanel() { return GetBool("SimplePanel"); }
    void _set_SimplePanel(bool v) { SetBool("SimplePanel", v); }
    __declspec(property(get = _get_SimplePanel, put = _set_SimplePanel)) bool SimplePanel;
};

class TLayout : public TWinControl {
public:
    explicit TLayout(TComponent *AOwner) : TWinControl(AOwner, "TLayout") {}
    TLayout(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
};

class TTabSheet : public TWinControl {
public:
    explicit TTabSheet(TComponent *AOwner) : TWinControl(AOwner, "TTabSheet") {}
    TTabSheet(TComponent *AOwner, AxControl *c) : TWinControl(AOwner, c) {}
};

class TMainMenu : public TComponent {
public:
    explicit TMainMenu(TComponent *AOwner) : TComponent(AOwner, "TMainMenu") {}
    TMainMenu(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
};

class TToolButton : public TGraphicControl {
public:
    explicit TToolButton(TComponent *AOwner) : TGraphicControl(AOwner, "TToolButton") {}
    TToolButton(TComponent *AOwner, AxControl *c) : TGraphicControl(AOwner, c) {}
    bool _get_Down() { return ax_down(FAx); }
    void _set_Down(bool v) { ax_set_down(FAx, v); }
    __declspec(property(get = _get_Down, put = _set_Down)) bool Down;
};

class TAction : public TComponent {
public:
    explicit TAction(TComponent *AOwner) : TComponent(AOwner, "TAction") {}
    TAction(TComponent *AOwner, AxControl *c) : TComponent(AOwner, c) {}
    String _get_Caption() { return ax_caption(FAx); }
    void _set_Caption(const String &s) { ax_set_caption(FAx, s.c_str()); }
    bool _get_Enabled() { return ax_enabled(FAx); }
    void _set_Enabled(bool v) { ax_set_enabled(FAx, v); }
    bool _get_Checked() { return ax_checked(FAx); }
    void _set_Checked(bool v) { ax_set_checked(FAx, v); }
    void Execute() { ax_execute_action(FAx); }
    __declspec(property(get = _get_Caption, put = _set_Caption)) String Caption;
    __declspec(property(get = _get_Enabled, put = _set_Enabled)) bool Enabled;
    __declspec(property(get = _get_Checked, put = _set_Checked)) bool Checked;
};

inline TComponent *AxMake(const char *cls, TComponent *owner, AxControl *c)
{
    if (!strcmp(cls, "TLabel")) return new TLabel(owner, c);
    if (!strcmp(cls, "TButton")) return new TButton(owner, c);
    if (!strcmp(cls, "TCheckBox")) return new TCheckBox(owner, c);
    if (!strcmp(cls, "TCheckBox3")) return new TCheckBox3(owner, c);
    if (!strcmp(cls, "TRadioButton")) return new TRadioButton(owner, c);
    if (!strcmp(cls, "TEdit")) return new TEdit(owner, c);
    if (!strcmp(cls, "TMaskEdit")) return new TMaskEdit(owner, c);
    if (!strcmp(cls, "TComboBox")) return new TComboBox(owner, c);
    if (!strcmp(cls, "TDropDownList")) return new TDropDownList(owner, c);
    if (!strcmp(cls, "TListBox")) return new TListBox(owner, c);
    if (!strcmp(cls, "TCheckListBox")) return new TCheckListBox(owner, c);
    if (!strcmp(cls, "TDriveComboBox")) return new TDriveComboBox(owner, c);
    if (!strcmp(cls, "TDirectoryListBox")) return new TDirectoryListBox(owner, c);
    if (!strcmp(cls, "TFileListBox")) return new TFileListBox(owner, c);
    if (!strcmp(cls, "TTrackBar")) return new TTrackBar(owner, c);
    if (!strcmp(cls, "TScrollBar")) return new TScrollBar(owner, c);
    if (!strcmp(cls, "TUpDown")) return new TUpDown(owner, c);
    if (!strcmp(cls, "TRichEdit")) return new TRichEdit(owner, c);
    if (!strcmp(cls, "TMemo")) return new TMemo(owner, c);
    if (!strcmp(cls, "TProgressBar")) return new TProgressBar(owner, c);
    if (!strcmp(cls, "TImage")) return new TImage(owner, c);
    if (!strcmp(cls, "TPictureBox")) return new TPictureBox(owner, c);
    if (!strcmp(cls, "TShape")) return new TShape(owner, c);
    if (!strcmp(cls, "TListView")) return new TListView(owner, c);
    if (!strcmp(cls, "TWebBrowser")) return new TWebBrowser(owner, c);
    if (!strcmp(cls, "TPaintBox")) return new TPaintBox(owner, c);
    if (!strcmp(cls, "THLine")) return new THLine(owner, c);
    if (!strcmp(cls, "TVLine")) return new TVLine(owner, c);
    if (!strcmp(cls, "TLine")) return new TLine(owner, c);
    if (!strcmp(cls, "TDataControl")) return new TDataControl(owner, c);
    if (!strcmp(cls, "TLayout")) return new TLayout(owner, c);
    if (!strcmp(cls, "TMenuItem")) return new TMenuItem(owner, c);
    if (!strcmp(cls, "TTimer")) return new TTimer(owner, c);
    if (!strcmp(cls, "TOpenDialog")) return new TOpenDialog(owner, c);
    if (!strcmp(cls, "TSaveDialog")) return new TSaveDialog(owner, c);
    if (!strcmp(cls, "TSelectDirectoryDialog")) return new TSelectDirectoryDialog(owner, c);
    if (!strcmp(cls, "TColorDialog")) return new TColorDialog(owner, c);
    if (!strcmp(cls, "TFontDialog")) return new TFontDialog(owner, c);
    if (!strcmp(cls, "TFindDialog")) return new TFindDialog(owner, c);
    if (!strcmp(cls, "TReplaceDialog")) return new TReplaceDialog(owner, c);
    if (!strcmp(cls, "TImageList")) return new TImageList(owner, c);
    if (!strcmp(cls, "TActionList")) return new TActionList(owner, c);
    if (!strcmp(cls, "TPopupMenu")) return new TPopupMenu(owner, c);
    if (!strcmp(cls, "TPanel")) return new TPanel(owner, c);
    if (!strcmp(cls, "TGroupBox")) return new TGroupBox(owner, c);
    if (!strcmp(cls, "TScrollBox")) return new TScrollBox(owner, c);
    if (!strcmp(cls, "TToolBar")) return new TToolBar(owner, c);
    if (!strcmp(cls, "TRadioGroup")) return new TRadioGroup(owner, c);
    if (!strcmp(cls, "TTabControl")) return new TTabControl(owner, c);
    if (!strcmp(cls, "TPageControl")) return new TPageControl(owner, c);
    if (!strcmp(cls, "TSplitter")) return new TSplitter(owner, c);
    if (!strcmp(cls, "TBevel")) return new TBevel(owner, c);
    if (!strcmp(cls, "THeaderControl")) return new THeaderControl(owner, c);
    if (!strcmp(cls, "TStringGrid")) return new TStringGrid(owner, c);
    if (!strcmp(cls, "TDrawGrid")) return new TDrawGrid(owner, c);
    if (!strcmp(cls, "TTreeView")) return new TTreeView(owner, c);
    if (!strcmp(cls, "TValueListEditor")) return new TValueListEditor(owner, c);
    if (!strcmp(cls, "TMonthCalendar")) return new TMonthCalendar(owner, c);
    if (!strcmp(cls, "TColorBox")) return new TColorBox(owner, c);
    if (!strcmp(cls, "TDateTimePicker")) return new TDateTimePicker(owner, c);
    if (!strcmp(cls, "TBitBtn")) return new TBitBtn(owner, c);
    if (!strcmp(cls, "TSpeedButton")) return new TSpeedButton(owner, c);
    if (!strcmp(cls, "TLabeledEdit")) return new TLabeledEdit(owner, c);
    if (!strcmp(cls, "TStaticText")) return new TStaticText(owner, c);
    if (!strcmp(cls, "TStatusBar")) return new TStatusBar(owner, c);
    if (!strcmp(cls, "TTabSheet")) return new TTabSheet(owner, c);
    if (!strcmp(cls, "TMainMenu")) return new TMainMenu(owner, c);
    if (!strcmp(cls, "TToolButton")) return new TToolButton(owner, c);
    if (!strcmp(cls, "TAction")) return new TAction(owner, c);
    if (ax_kind(c) >= AX_TIMER) return new TComponent(owner, c);
    return new TWinControl(owner, c);
}
