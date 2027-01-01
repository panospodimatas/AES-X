# A0: VCL gap list (2026-12-02)

Compared: the classic VCL palette (Delphi 7 / C++Builder 6: Standard, Additional, Win32, System,
Dialogs) plus the later components judged common, against
`NappBuilder-components/src/ncomp/ncdesc.c` (62 components in `i_COMPS`, read in full; the table ends at line
668) and NappPascal's `rtl/` (read: `controls`, `forms`, `stdctrls`, `comctrls`, `extctrls`,
`grids`, `dialogs`, `graphics`, `classes`, `inifiles`, `types`, `menus`, `buttons`, `actnlist`,
`printer`; the `nc*.inc` are generated from the descriptors, so they add nothing).
Nothing was built or run. I did not read `libaes`/`libvdi` (see "Not checked").

## How to read the table

- **have**: a component with that VCL name (or a clear equivalent) is in `ncdesc.c`, with its
  defining behaviour. Missing everyday members are in Notes. **partial**: the component is there
  but a structural part of the VCL class is not (no `TTreeNode`, no `TStatusPanel`, no
  `TToolButton`...). **missing**: not in `ncdesc.c`, not in the rtl.
- "ncdesc word" is the `.nform` word (the `nform` column of `i_COMPS`).
- AESXCL kind: `AES:` an AES object (`G_BUTTON`, `G_STRING`, `G_BOX`, `G_EDIT`...), `UD` a
  self-drawing `G_USERDEF` (virtual contents outside the OBJECT tree, as the proposal's
  architecture item 4), `comp` a composite of the other two, `NV` non-visual (no object), `lib`
  library class only.
- Size: S under about 300 lines of C, M 300 to 1,200, L over 1,200 (both estimates, not measured).
- Priority: core (the first forms need it), common, rare.
- Base-class members every row lacks are in section 2 (G1), not repeated in Notes.

Important finding first: the descriptors carry only a thin slice of VCL's members. `i_COMMON` is
Name, Enabled, Visible, SetFocus (plus hidden Index). Only a few kinds have Width/Height, and none has
Left, Top, Align, Anchors, Color, Font (only Size, Bold, Italic on some), Cursor, TabOrder or any
mouse or key-down event. The events in the table are Click, Change, Enter, Exit, KeyPress,
DblClick, Paint, Timer, and a few component ones. NappPascal's `TControl` (`controls.pas`) has
only `Enabled`, `Visible`, `SetFocus`, `Handle`; it is not VCL's TControl/TWinControl hierarchy.
Layout today is NAppGUI cells (`TLayout`), which AESXCL drops. So "have" below means "the
component exists and has its characteristic members", not "source compatible with Delphi".

## 1. The component table

### Standard

| Delphi | Page | Status | ncdesc word | AESXCL kind | Size | Prio | Notes |
|---|---|---|---|---|---|---|---|
| TFrame | Standard | have (2026-12-30) | panel | gxPascal's `Forms`: a frame's `.xfm` in its own control | M | common | on forms (`inline`), in other frames, made by the program |
| TMainMenu | Standard | have | item (kind MENUITEM, the form's `menu`) | AES: menu tree for `menu_bar` | M | core | gxPascal: Items, Images (drawn on Windows), Default, the form's Menu; no merging of an MDI child's |
| TPopupMenu | Standard | have | popupmenu | AES: menu tree for `menu_popup` | M | core | Items, OnPopup, PopupComponent; AutoPopup and Alignment are kept, not used |
| TLabel | Standard | have | label | AES: G_STRING (G_TEXT for colour and alignment; word wrap as UD) | S | core | Caption, Alignment, WordWrap, Font.Size/Bold/Italic; no AutoSize, Transparent, FocusControl, ShowAccelChar, Layout |
| TEdit | Standard | have | edit | AES: G_EDIT (classic G_FTEXT is fixed-length, template based; see Not checked) | M | core | Text, ReadOnly, Alignment, TextHint, Password (a Boolean; VCL has PasswordChar), MultiLine (non-VCL). No MaxLength, CharCase, NumbersOnly, SelStart/SelLength/SelText, SelectAll, Cut/Copy/PasteToClipboard, OnKeyDown. Pascal adds Clear |
| TMemo | Standard | have | textview | UD | L | core | Text, ReadOnly, WordWrap; Pascal adds Lines (TStrings over the text). No ScrollBars, WantReturns, WantTabs, MaxLength, Sel*, undo, clipboard methods, CaretPos |
| TButton | Standard | have | button | AES: G_BUTTON | S | core | Caption, Hint, Value; Pascal adds ModalResult. No Default, Cancel, WordWrap (D2007+) |
| TCheckBox | Standard | have | check, check3 | AES: G_BUTTON (selectable, check look from the theme) | S | core | Checked; Pascal adds State, AllowGrayed. No Alignment, OnClick-on-toggle details beyond Pascal's |
| TRadioButton | Standard | have | radio | AES: G_BUTTON (radio look); group = same parent | S | core | Checked; grouping was "radio buttons of one layout", must become "same Parent" |
| TListBox | Standard | have | listbox | UD (virtual rows) | M | core | Items, ItemIndex, MultiSelect, CheckBoxes (non-VCL). No Sorted, Selected[], SelCount, TopIndex, ItemHeight, Columns, Style (owner draw), OnDrawItem, OnMeasureItem, ItemAtPos |
| TComboBox | Standard | have | combo, popup (csDropDownList) | UD (edit plus drop-down popup) | M | core | Items, ItemIndex, Text; Pascal OnSelect, Style (read only). No DropDownCount, DroppedDown, OnDropDown, OnCloseUp, AutoComplete, owner draw styles, MaxLength |
| TScrollBar | Standard | missing | (slider is TTrackBar's) | UD (the classic nested G_BOX slider idiom is possible; self-drawing is simpler) | S | core | Min, Max, Position, PageSize, SmallChange, LargeChange, Kind, OnScroll; also needed by every scrolling widget |
| TGroupBox | Standard | have | groupbox | AES: G_BOX plus title (G_STRING) | S | core | Caption only (as `group`); children by Parent |
| TRadioGroup | Standard | have | radiogroup | comp: G_BOX plus G_BUTTON radios | S | core | Caption, Items, ItemIndex, OnClick. No Columns, ItemEnabled |
| TPanel | Standard | have | panel | UD container (clips children, proposal item 4) | M | core | Only Color. No Caption, Alignment, BevelOuter/Inner/Width, BorderStyle, BorderWidth, ParentColor, Locked, FullRepaint; all common |
| TActionList | Standard | have (2026-12-30) | actionlist | NV | M | core | gxPascal: TAction objects, OnExecute/OnUpdate, `Action` of controls and menu items, `StdActns` (edit, window, file, font, colour); the actions by name stay (OnNotify). Missing: TEditUndo, search actions, TActionManager |

### Additional

| Delphi | Page | Status | ncdesc word | AESXCL kind | Size | Prio | Notes |
|---|---|---|---|---|---|---|---|
| TBitBtn | Additional | have | bitbtn | UD (button with image) | S | common | Glyph, Caption; Pascal TCustomBitBtn only. No Kind (bkOK...), Layout, Margin, Spacing, NumGlyphs, ModalResult, Default, Cancel |
| TSpeedButton | Additional | have | speedbutton | UD | S | core | Glyph, Value. No GroupIndex, AllowAllUp, Down, Flat, Caption, Layout (toolbars need these) |
| TMaskEdit | Additional | have | maskedit | UD (or G_FTEXT: AES templates are close, but Delphi's mask letters differ) | M | common | EditMask, ClipText, IsComplete. No MaskedText, IsMasked, ValidateEdit, OnValidate |
| TStringGrid | Additional | have (2026-12-30) | stringgrid | UD (virtual cells) | L | core | gxPascal's: Cells, Objects, Rows, Cols, ColWidths, Options, LeftCol/TopRow, Selection (one cell or row), EditorMode, CellRect, MouseToCell, Canvas, OnSelectCell, OnGetEditText, OnSetEditText (once, as the editor closes), OnFixedCellClick, OnDrawCell, columns moved with the mouse (goColMoving, OnColumnMoved). Missing: a height of its own for a row, moved rows, a range chosen, ScrollBars, GridLineWidth |
| TDrawGrid | Additional | have (2026-12-30) | drawgrid | UD | (with TStringGrid) | core | the same without cells of its own; OnDrawCell with Canvas and the cell's rect |
| TImage | Additional | have | imageview | UD (cairo) | S | core | Picture, Stretch; Pascal adds Canvas. No Center, Proportional, Transparent, AutoSize, OnProgress. Also AES G_IMAGE/G_CICON are not enough (1 bit, icon only) |
| TShape | Additional | have | shape | UD | S | common | Shape, Pen, Brush, border. VCL shapes: stRectangle, stSquare, stRoundRect, stRoundSquare, stEllipse, stCircle: all present (as words) |
| TBevel | Additional | have | bevel | AES: G_BOX (3D look) or UD | S | common | Shape, Style |
| TScrollBox | Additional | have | scrollbox | UD container with scroll clip | M | core | Size only. No AutoScroll, HorzScrollBar/VertScrollBar objects (Range, Position, Visible), BorderStyle |
| TCheckListBox | Additional | have | checklistbox | UD (shares TListBox) | S | common | as a list box with check boxes; no Checked[], State[], OnClickCheck, AllowGrayed, Header[] |
| TSplitter | Additional | partial | splitter | UD (a bar between aligned neighbours) | S | core | Descriptor is a container of two cells, not VCL's separate control that resizes its Align neighbour. Needs MinSize, ResizeStyle, Beveled, AutoSnap, OnMoved, OnCanResize |
| TStaticText | Additional | have | statictext | comp: G_STRING in G_BOX (BorderStyle) | S | common | Caption, Alignment; no BorderStyle, AutoSize, FocusControl |
| TControlBar | Additional | missing | | UD container with draggable bands | M | rare | |
| TApplicationEvents | Additional | have (2026-12-30) | | NV | S | common | `AppEvnts`: OnIdle, OnException, OnHint, OnActivate, OnDeactivate, OnMinimize, OnRestore, OnActionExecute, OnActionUpdate; OnMessage, OnShortCut: none |
| TValueListEditor | Additional | have | valuelisteditor | UD (grid engine) | M | rare | Keys, Values, SetValue, InsertRow. No Strings (TStrings), ItemProps, KeyOptions, DisplayOptions, TitleCaptions |
| TLabeledEdit | Additional | have | labelededit | comp: G_STRING plus G_EDIT | S | common | EditLabel.Caption only; no LabelPosition, LabelSpacing, EditLabel as a real TBoundLabel |
| TColorBox | Additional | have | colorbox | UD | M | common | Style (standard|extended), Selected, Colors, AddColor. No Style set (cbStandardColors, cbExtendedColors, cbSystemColors, cbIncludeNone, cbCustomColor, cbPrettyNames), NamingMethod, OnGetColors |
| TChart (TeeChart) | Additional | partial (2027-01-02) | | gxPascal's own drawing | L | rare | gxPascal's `TeEngine`, `Series`, `Chart`: TLineSeries, TAreaSeries, TPointSeries, TBarSeries, THorizBarSeries, TPieSeries, Title, Foot, Legend, LeftAxis, BottomAxis, Marks, OnClickSeries, tips under the mouse. Missing: 3D, zoom, right and top axis, other series, printing |
| TActionManager, TActionMainMenuBar, TActionToolBar, TCustomizeDlg | Additional | missing | | UD | L | rare | D6+ only, skip |

### Win32

| Delphi | Page | Status | ncdesc word | AESXCL kind | Size | Prio | Notes |
|---|---|---|---|---|---|---|---|
| TTabControl | Win32 | have | tabcontrol | UD | M | core | Tabs, TabIndex, TabCount, TabText, OnChange. No TabPosition, Style (tsTabs/tsButtons/tsFlatButtons), MultiLine, Images, HotTrack, OnChanging, Tabs as TStrings |
| TPageControl | Win32 | partial | pagecontrol | UD container, one page visible | M | core | ActivePageIndex, PageCount. No TTabSheet class (Caption, TabVisible, PageIndex, ImageIndex), Pages[], ActivePage, FindNextPage, OnChanging, TabPosition, Style, Images |
| TTabSheet | Win32 | missing | | UD container (part of TPageControl) | (in TPageControl) | core | pages are layout columns today |
| TImageList | Win32 | partial | imagelist | NV | M | core | Count, FileNames, Add(file), Delete, Clear (files by index). No Width/Height, Draw(Canvas,X,Y,Index), GetBitmap, Add(Bitmap,Mask), AddMasked, ReplaceIcon, Masked, BkColor, DrawingStyle, ImageType, one-bitmap strip loading |
| TRichEdit | Win32 | partial | richedit | UD | L | common | SelAttributes (Name, Size, Bold, Italic, Color), SelText, Append, Select, ApplyToSelection, Clear, WordWrap. No Lines, SelStart/SelLength, SelAttributes.Style/Underline, Paragraph (Alignment, Numbering, Indent, Tab), PlainText, Load/SaveFromFile (RTF), FindText, Zoom, Print, OnSelectionChange, URL detection, Text with RTF |
| TTrackBar | Win32 | have | slider | UD | S | common | Position, Min, Max, Steps, Vertical, OnChange. No Frequency, TickMarks, TickStyle, Orientation (a Boolean here), SelStart/SelEnd, LineSize, PageSize |
| TProgressBar | Win32 | have | progress | UD (or nested G_BOX) | S | common | Position, Min, Max; Pascal adds Style (marquee), StepBy. No Step, StepIt, Smooth, Orientation, BarColor, Position as Integer only |
| TUpDown | Win32 | have | updown | UD | S | common | Pascal: Min, Max, Position, Increment, Wrap, OnClick (button). No Associate (the buddy edit), Orientation, ArrowKeys, Thousands, OnChanging |
| THotKey | Win32 | done | | Win32 on Windows, UD elsewhere | S | rare | gxPascal (A13, 2027-01-01): HotKey, Modifiers, InvalidKeys, OnChange |
| TAnimate | Win32 | missing | | UD | M | rare | AVI; skip |
| TDateTimePicker | Win32 | partial | datetimepicker | UD | M | common | Date and Time are strings ("YYYY-MM-DD"), not TDateTime; Kind (date|time), Year/Month/Day/Hour/Minute/Second. No DateTime, Format, DateFormat, MinDate, MaxDate, ShowCheckbox, Checked, DateMode, OnUserInput, OnDropDown/CloseUp |
| TMonthCalendar | Win32 | partial | monthcalendar | UD | M | common | Date (string), FirstDayOfWeek. No TDateTime Date, EndDate/MultiSelect, MinDate/MaxDate, ShowToday, ShowTodayCircle, WeekNumbers, OnGetMonthInfo, OnGetMonthBoldInfo |
| TTreeView | Win32 | partial | treeview | UD (virtual tree) | L | core | gxPascal (A13, 2026-12-30): TTreeNodes and TTreeNode as Delphi's (Add, AddChild, Insert, MoveTo, AlphaSort, CustomSort, Data, HasChildren, SelectedIndex, enumerators), OnChange/OnChanging/OnExpanding/OnExpanded/OnCollapsing/OnCollapsed/OnDeletion/OnAddition/OnCompare. C, C++: nodes by index. Missing: StateImages, MultiSelect, editing (OnEditing/OnEdited), custom drawing, drag |
| TListView | Win32 | partial | tableview | UD (virtual rows) | L | core | gxPascal (A13, 2026-12-30): TListItems/TListItem (Caption, SubItems, Checked, Data), TListColumns/TListColumn, AlphaSort/CustomSort, OnSelectItem/OnColumnClick/OnItemChecked/OnCompare/OnDeletion/OnInsert, OwnerData with OnData/OnDataFind/OnDataHint/OnDataStateChange (2026-12-31), labels edited and items drawn by the program (2027-01-01) |
| THeaderControl | Win32 | partial | headercontrol | Win32 on Windows, UD elsewhere | M | common | gxPascal (A13, 2027-01-01): Sections (Text, Width, MinWidth, MaxWidth, Alignment, AllowClick, ImageIndex), Images, OnSectionClick, OnSectionResize. Missing: AutoSize, DragReorder, FullDrag, OnSectionTrack, Style (hsButtons/hsFlat), sections drawn by the program |
| TStatusBar | Win32 | partial | statusbar | UD | M | core | Panels (TStatusPanels/TStatusPanel: Text, Width, Alignment, Bevel), SimplePanel, SizeGrip in gxPascal (A13, 2026-12-30), OnDrawPanel (psOwnerDraw). Missing: AutoHint |
| TToolBar | Win32 | partial | toolbar | UD container | L | core | Only Color; buttons are speedbuttons in a cell. No TToolButton (Style tbsButton/Check/DropDown/Separator/Divider, ImageIndex, Down, Grouped, AllowAllUp, MenuItem, DropdownMenu, Wrap), Images/HotImages/DisabledImages, Flat, ShowCaptions, List, Transparent, Wrapable, ButtonWidth/Height, EdgeBorders, customization. Can sit on TSpeedButton for a first cut |
| TCoolBar | Win32 | missing | | UD container | M | rare | |
| TPageScroller | Win32 | missing | | UD | S | rare | |
| TComboBoxEx | Win32 | done | | UD rows | M | rare | gxPascal (A13, 2027-01-01): ItemsEx, Images, Style; no picture in the field of a csExDropDown |

### System and Internet

| Delphi | Page | Status | ncdesc word | AESXCL kind | Size | Prio | Notes |
|---|---|---|---|---|---|---|---|
| TTimer | System | have | timer | NV | S | core | Interval, Enabled, OnTimer; Pascal `TTimer.Create(nil)` works too. AES timer events in `evnt_multi` |
| TPaintBox | System | have | view | UD | S | core | Pascal has Canvas and OnPaint. No OnMouse*/OnResize on the box (G1) |
| TMediaPlayer | System | have (2027-01-02) | | NV | M | rare | gxPascal's `MPlayer`, over `ax_media_*`: MCI on Windows, WAV on Linux, GemX and the BSDs, the browser's player on the web, none on TOS |
| TOleContainer, TDdeClient*/TDdeServer* | System | missing | | | | rare | Windows-only, out of scope |
| TWebBrowser | Internet | have | webview | UD hole for a host window (WebView2 on Windows, NetSurf on GemX) | L | rare | URL, Navigate only. Not drawable by the library; host-specific |
| THLine, TVLine, TPictureBox, TDropDownList, TCheckBox3, TLayout, TSelectDirectoryDialog | (non-VCL) | have | hline, vline, picture, popup, check3, layout, folderdialog | AES: G_BOX / UD | S | | NappBuilder's own words. Keep as aliases; TLayout is dropped with NAppGUI's layout |

### Dialogs

| Delphi | Page | Status | ncdesc word | AESXCL kind | Size | Prio | Notes |
|---|---|---|---|---|---|---|---|
| TOpenDialog | Dialogs | have | opendialog | NV (AES `fsel_exinput` or the native Windows dialog) | S | core | Title, Filter, FilterIndex, InitialDir, DefaultExt, FileName, FileTitle, Execute. No Options (ofAllowMultiSelect, ofOverwritePrompt, ofFileMustExist...), Files (TStrings), HistoryList, OnCanClose, OnTypeChange, OnSelectionChange |
| TSaveDialog | Dialogs | have | savedialog | NV | S | core | as TOpenDialog |
| TOpenPictureDialog, TSavePictureDialog | Dialogs | have (2026-12-30) | | NV (file selector plus preview) | S | rare | gxPascal's `ExtDlgs`, `AX_OFPREVIEW`; the picture on Windows alone |
| TFontDialog | Dialogs | have | fontdialog | NV (own AES form: list boxes, preview) | M | common | Font.Name/Size/Bold/Italic/Underline/StrikeOut/Color. Pascal: no `Font` as TFont. No Options, Device, MinFontSize, MaxFontSize, OnApply |
| TColorDialog | Dialogs | have | colordialog | NV (own AES form; AES has none) | M | common | Color. No CustomColors, Options (cdFullOpen...) |
| TPrintDialog, TPrinterSetupDialog | Dialogs | done | | NV | M | common | gxPascal's, with Printers (A13, 2026-12-30) |
| TFindDialog, TReplaceDialog | Dialogs | have | finddialog, replacedialog | NV (modeless AES form) | M | common | FindText, ReplaceText, MatchCase, WholeWord, Up, Execute, CloseDialog, OnFind, OnReplace. No Options set (frDown, frMatchCase...), Position, OnClose, OnShow |
| ShowMessage, MessageDlg, InputBox, InputQuery | Dialogs | have (Pascal functions, not in ncdesc) | | `form_alert` / own form | S | core | rtl `dialogs.pas`; no MessageDlgPos, CreateMessageDialog, DefaultFont |
| TTaskDialog | Dialogs | have (2027-01-02) | | NV (Windows' own, or an AES form) | M | rare | gxPascal's `Dialogs`, over `ax_task_dialog` |
| FileCtrl: TDriveComboBox, TDirectoryListBox, TFileListBox | Win 3.1 | have | drivelist, dirlist, filelist | UD (list box plus file system) | M | rare | Drive, Directory, Mask, FileName. No TFilterComboBox, Options, Directory-linked controls (DirList property) |
| TFilterComboBox | Win 3.1 | missing | | UD | S | rare | |

### Later components judged common

| Delphi | Since | Status | AESXCL kind | Size | Prio | Notes |
|---|---|---|---|---|---|---|
| TGridPanel | D2006 | done | | container (ax_flow.c) | M | common | gxPascal (A13, 2027-01-01): columns, rows, spans, ExpandStyle; no AutoSize |
| TFlowPanel | D2006 | done | | container (ax_flow.c) | S | common | gxPascal (A13, 2027-01-01): FlowStyle, AutoWrap, GetControlIndex, SetControlIndex; no AutoSize |
| TButtonedEdit | D2007 | have (2026-12-30) | comp: G_EDIT plus image buttons | M | common | gxPascal, `ax_set_edit_button`. HotImageIndex and PressedImageIndex are kept only |
| TSearchBox | XE | have (2026-12-30) | comp (an edit with the search glyph) | S | common | gxPascal; no spoken search |
| TLinkLabel | D2007 | have (2026-12-30) | UD (text with clickable parts) | M | common | gxPascal, `ax_link_label` |
| TNumberBox | XE | missing | comp (edit with spin) | S | common | TSpinEdit (Samples) is there |
| TCategoryPanelGroup, TCategoryPanel | D2007 | missing | UD container | M | rare | |
| TToggleSwitch | XE | missing | UD | S | rare | |
| TCalendarView, TCalendarPicker | XE | missing | UD | M | rare | TMonthCalendar covers the need |
| TControlList | XE | missing | UD (virtual repeater) | L | rare | |
| TRelativePanel, TStackPanel | XE | missing | UD container | M | rare | |
| TSplitView | XE | missing | UD container | M | rare | |
| TActivityIndicator | XE | missing | UD | S | rare | |
| TTrayIcon | D2006 | have (2026-12-30) | NV (Windows shell; GemX: menu bar status area) | S | common on Windows | gxPascal, `ax_tray_new`; on Windows alone |
| TBalloonHint / THintWindow | D2006 | partial | UD (small window) | S | core | Hint is a design property of many controls here; there is no tooltip window, no ShowHint, no HintPause (G3) |
| TSpinEdit (Samples) | Samples | have (2026-12-30) | comp | S | common | gxPascal, `ax_set_spin` |
| TDBGrid, TDBNavigator, TDBEdit, TDBText, TDBMemo, TDBCheckBox, TDBRadioGroup, TDBListBox, TDBComboBox, TDBLookupComboBox, TDBLookupListBox, TDBImage | Data | have (2026-12-30) | the plain controls' | the plain controls' | L | rare | gxPascal's `DBCtrls`, `DBGrids`, on `DB`'s TDataSource and any TDataSet (TSQLQuery, TBufDataset). TDBGrid with dgMultiSelect, columns moved with the mouse, pick lists, lookup lists and buttons in the cell (2026-12-31). TDBRichEdit, TDBCtrlGrid, TDBChart: none |

Counts of rows above (89 rows, some grouping several components): have (or done) 59, partial 13, missing 17 (2027-01-02).

## 2. Non-visual components and VCL infrastructure

| Item | Status | Where / what is missing | AESXCL kind | Size | Prio |
|---|---|---|---|---|---|
| G1 TControl / TWinControl / TGraphicControl / TCustomControl hierarchy | missing | Pascal `TControl` has Enabled, Visible, SetFocus, Handle only. Missing: Left/Top/Width/Height/BoundsRect/ClientRect/SetBounds, Parent, Controls[]/ControlCount, Align, Anchors, Constraints, Margins, Padding, AlignWithMargins, AutoSize, Color/ParentColor, Font/ParentFont (Font: Name, Size, Style, Color), Cursor, Hint/ShowHint, TabOrder/TabStop, PopupMenu, DoubleBuffered, Canvas (custom controls), BringToFront/SendToBack, Invalidate/Repaint/Update/Refresh, ClientToScreen/ScreenToClient, CanFocus/Focused, MouseCapture. Events: OnMouseDown/Up/Move/Wheel/Enter/Leave, OnKeyDown/Up (with TShiftState, TMouseButton), OnResize, OnContextPopup, drag and drop (BeginDrag, OnDragOver/Drop, OnStartDrag, OnEndDrag), docking (rare) | lib (core of the widget tree, over OBJECT) | L | core |
| VCL layout engine | missing | Align (alTop/Bottom/Left/Right/Client/Custom) with Anchors, Constraints, margins, AutoSize, Align order; descriptors use NAppGUI cells now | lib | M | core |
| TForm | partial | Have (`forms.pas`): Show, Hide, Close, ShowModal, CloseQuery, Release, Caption, ModalResult, Visible; OnCreate, OnDestroy, OnShow, OnHide, OnClose, OnCloseQuery. Missing: Left/Top/Width/Height/ClientWidth/ClientHeight, Position, BorderStyle, BorderIcons, FormStyle (fsStayOnTop; MDI rare), WindowState, Color, Font, Icon, Menu, PopupMenu, KeyPreview, ActiveControl, DefaultControl handling (Default/Cancel buttons), OnResize, OnPaint, OnActivate/OnDeactivate, OnKeyDown, OnMouse*, OnCanResize, OnConstrainedResize, AutoScroll, Scaled/PixelsPerInch, Constraints, Canvas, ScaleBy, Print | lib + AES window (`wind_*`) | M | core |
| TDataModule | have (2026-12-30) | in `Classes`, with a `.xfm` | lib | S | common |
| TApplication | partial | Have: Initialize, CreateForm, Run, Terminate, ProcessMessages, ShowException, MessageBox, Title, MainForm, Terminated, OnException, MainFormOnTaskbar. Missing: OnIdle, OnHint, OnMessage, OnActivate/OnDeactivate/OnMinimize/OnRestore, ShowHint, HintPause/HintHidePause, HelpFile/HelpContext (HtmlHelp), ExeName, ActiveForm, Icon, BringToFront, Minimize/Restore, HandleException, ModalLevel, HookMainWindow, UpdateFormatSettings | lib | M | core |
| TScreen | have (2026-12-30) | Forms, DataModules, ActiveForm, ActiveControl, Width, Height, the work area, PixelsPerInch, Fonts, Cursor, one Monitor, OnActiveFormChange, OnActiveControlChange. Missing: Cursors[] | lib | S | core |
| TClipboard | missing | Clipboard.AsText, SetTextBuf, HasFormat, Assign, Open/Close; AES scrap (`scrap_read/scrap_write`) and the Windows clipboard are the two backends (in `aes_win.c`, proposal A1) | NV | S | core |
| TStringList / TStrings | have | `classes.pas`: Add, AddObject, AddPair, AddStrings, Assign, BeginUpdate/EndUpdate, Delete, Exchange, Find, IndexOf, IndexOfName, Insert, Sort, CustomSort, Sorted, Duplicates, CaseSensitive, OwnsObjects, Values, Names, ValueFromIndex, Text, CommaText, DelimitedText, Load/SaveFromFile/Stream, OnChange, GetEnumerator. Missing: OnChanging, Capacity, StrictDelimiter, Encoding | lib | | core |
| TList, TObjectList-style | have | `TList` (Add, Insert, Delete, Remove, Extract, IndexOf, Exchange, Move, Sort, Pack, enumerator); `Generics.Collections`: TList<T>, TObjectList<T>, TStack<T>, TQueue<T>, TDictionary, TObjectDictionary, TArray. Missing: TObjectList (non generic, OwnsObjects), TStack/TQueue (non generic, Contnrs), TThreadList, TInterfaceList, TBits | lib | S | common |
| TStream, TFileStream, TMemoryStream, TStringStream | have | `classes.pas`. Also THandleStream, TBytesStream, TResourceStream, TBinaryReader/Writer, TStreamReader/TStreamWriter, TStringReader/TStringWriter | lib | S | common |
| TPersistent / TComponent | have | Owner, Name, Tag, Components[], FindComponent, FreeNotification, Insert/RemoveComponent. Missing: ComponentState (csDesigning, csLoading, csReading...), Loaded, ComponentStyle, `published` properties through RTTI (TypInfo), GetNamePath, Observers | lib | M | core |
| TCollection / TCollectionItem | missing | needed by TStatusBar.Panels, TListView.Columns, THeaderControl.Sections, TToolBar buttons, TGridPanel definitions | lib | S | core |
| TFont | have | Name, Size, Height, Color, Style, OnChange, Assign. Missing: Charset, Pitch, PixelsPerInch, Quality | lib (cairo) | S | core |
| TPen, TBrush | have | `TPen`: Color, Width, Style, Mode; `TBrush`: Color, Style. Missing: Brush.Bitmap, Pen.Handle (Pen.EndCap/Join, TCosmeticPen) | lib | S | core |
| TCanvas | have | MoveTo, LineTo, Rectangle, Ellipse, RoundRect, FillRect, FrameRect, Polygon, Polyline, Arc, Pie, Chord, TextOut, TextRect, TextExtent/Width/Height, Draw, StretchDraw, Pixels[], ClipRect, PenPos, Font/Pen/Brush (npcanvas.c on NAppGUI today). Missing (not seen in `graphics.pas`): CopyRect, FloodFill, DrawFocusRect, PolyBezier, BrushCopy, Lock/Unlock, CopyMode, TextFlags, Refresh, Handle as HDC | lib: re-base on libvdi's cairo | M | core |
| TBitmap | partial | SetSize, Canvas, PixelFormat, LoadFromFile/SaveToFile, Assign. Missing: Transparent/TransparentColor, ScanLine, LoadFromStream/SaveToStream, LoadFromResource, Handle, Mask, Monochrome | lib | S | core |
| TPicture, TGraphic | partial | Bitmap, Graphic, LoadFromFile/SaveToFile, Width, Height. `TPngImage` and `TJPEGImage` are only aliases of TBitmap (their own members are missing). TGIFImage (`GIFImg`) and RegisterFileFormat since 2027-01-02. Missing: TMetafile, Picture.Metafile | lib | M | common |
| TColor, TRect, TPoint, TSize | have | `graphics.pas` (cl* constants, RGB, ColorToRGB; system colours cl* partly), `types.pas` (Point, Rect). Missing: ColorToString, StringToColor, GetRValue/GetGValue/GetBValue, Bounds(), OffsetRect, InflateRect, IntersectRect, UnionRect, PtInRect, IsRectEmpty (unverified: not seen in `types.pas`; its size is 147 lines) | lib | S | core |
| TAction | have (2026-12-30) | see TActionList above | NV | M | core |
| TTimer | have | see table | NV | | core |
| Streaming of forms | partial | Own `.nform` text format (nform, `ncompgen`) is the one format; no `.dfm` (text) reader/writer, no TReader/TWriter/TFiler, no `ReadComponent`/`WriteComponent`, no `RegisterClass/FindClass`, no form inheritance, no frames. If C++Builder/Delphi source compatibility is a goal, a `.dfm` text reader is an M item; decision for the user | lib | M | common |
| Shortcuts and accelerators | missing | TShortCut, ShortCut(), ShortCutToText/TextToShortCut, TMenuItem.ShortCut, '&' accelerator in captions (descriptors use `&` in item text but no ShortCut member), KeyPreview. AES menu items carry a key text only | lib | S | core |
| Keys and mouse | missing | TShiftState, TMouseButton, TKeyEvent (OnKeyDown: Key: Word; Shift), VK_ constants, `Mouse.CursorPos`, `Screen.Cursor`. Only `OnKeyPress(Key: Char)` exists | lib | S | core |
| Hints | partial | Hint property on many descriptors (as `tooltip`); no THintWindow, ShowHint, HintPause, OnHint. AES has no tooltip window; a small topmost window or a G_USERDEF overlay is needed | lib | S | core |
| TIniFile, TMemIniFile | have | `inifiles.pas`: all Read/Write types, ReadSection(s), ReadSectionValues, EraseSection, DeleteKey, UpdateFile. Missing: TRegIniFile, ReadDate/ReadTime/ReadDateTime/ReadBinaryStream, ReadSubSections | lib | | common |
| TRegistry, TRegIniFile, TRegistryIniFile | have | `registry.pas`: Windows's registry there, a file per program elsewhere | lib | S | rare |
| TPrinter / Printer | have (2026-12-30) | `printers.pas` on AESXCL's printing: Canvas, BeginDoc/EndDoc/Abort, NewPage, PageWidth/PageHeight, Orientation, Copies, Printers, AssignPrn; `Dialogs`' TPrintDialog and TPrinterSetupDialog made by the program (not in the designer). Missing: Handle, GetPrinter/SetPrinter | lib | M | common |
| TThread, TCriticalSection, TEvent, Synchronize | missing | no threads in the rtl; AES is single-threaded, a Synchronize queue is needed if added | lib | M | common |
| Messages (TMessage, Dispatch, Perform, WndProc, `message` methods, CM_/WM_ ids) | missing | used by component writers more than by applications | lib | S | rare |
| Resources (TResourceStream, `{$R x.res}`, `{$R x.rc}`, images in resources, string tables) | have | `res.c`, `npres.c`; not the `.exe`'s own icon and version | lib | S | rare |
| Component registration (RegisterComponents, RegisterClass, `published`, TypInfo) | missing | `ncdesc.c` is the registry for the built-in ones; user components need the same entry | lib | M | common |
| SysUtils, DateUtils, StrUtils, Math | have | `sysutils.pas` (Format, IntToStr..., StrToFloat, dates, file names, FreeAndNil, Abort), `dateutils.pas`, `strutils.pas`, `math.pas`. Not audited line by line (unverified beyond the function names) | | | core |
| Exceptions | partial | Exception, EAbort, EConvertError, ENCError, EInvalidGraphic seen; EInOutError, EListError, EStreamError, EOutOfResources: unverified | lib | S | core |

## 3. The ten biggest gaps and the order

By effort (largest first), then the order I would do them in.

| # | Gap | Size | Why it is big |
|---|---|---|---|
| 1 | Grid family (TStringGrid, TDrawGrid, TValueListEditor) with Options, ColWidths, editing, selection, virtual drawing | L | one `G_USERDEF` engine, many members, in-place editor |
| 2 | TListView (items, columns, four view styles, virtual mode, sorting, icons) plus THeaderControl | L | exists as two descriptor lines only |
| 3 | TTreeView with TTreeNodes/TTreeNode, images, editing | L | descriptor is index based; the object model is missing |
| 4 | TMemo and TRichEdit text engine (selection, undo, scrolling, clipboard, RTF) | L | the editor in `libaes` may cover the single-line case only; unverified |
| 5 | VCL control hierarchy (G1) and layout engine (Align, Anchors, TGridPanel, TFlowPanel) | L | the shape of the whole library; everything is built on it |
| 6 | TForm, TApplication, TScreen, TDataModule, TFrame, key and mouse events, `.dfm` reader | M to L | many members, and the event plumbing from `evnt_multi` |
| 7 | Menus: TMainMenu, TMenuItem tree (Items, ShortCut, RadioItem, images), TPopupMenu, TActionList with TAction and `Action` links | M to L | AES menu trees versus VCL's object model |
| 8 | Bars and pages: TToolBar and TToolButton, TStatusBar with Panels, TPageControl with TTabSheet, TImageList (real), THeaderControl sections | M to L | each needs TCollection and image lists |
| 9 | Dialogs the AES lacks: TFontDialog, TColorDialog, Find/Replace, TPrintDialog, TPrinter; THintWindow | M | own forms on the AES, plus a printing path |
| 10 | Non-visual runtime: TClipboard, TCollection, TThread, TReader/TWriter, TRegistry, TypInfo-style published properties | M in total | many small pieces, some platform specific |

Order of work, with the proposal's phases:

1. **A2 (core):** G1 and the layout engine, TForm/TApplication/TScreen, key and mouse events,
   TCollection, TShortCut; then the simple AES-object widgets (TLabel, TButton, TCheckBox,
   TRadioButton, TEdit, TGroupBox, TRadioGroup, TPanel, TBevel, TStaticText, TLabeledEdit).
2. **A3a:** TScrollBar, TListBox, TComboBox, TScrollBox, TSplitter, TTabControl, TPageControl +
   TTabSheet, TTrackBar, TProgressBar, TUpDown, TSpeedButton, TBitBtn, TImage, TShape, TPaintBox, TTimer,
   TImageList (needed by the bars and lists).
3. **A3b:** menus and actions (7), TToolBar, TStatusBar, THeaderControl (8), hints.
4. **A3c:** TMemo, then the grid engine (1), then TListView (2), TTreeView (3), TRichEdit (4) last.
5. **A3d:** dialogs (9), TMonthCalendar, TDateTimePicker, TColorBox, TMaskEdit, TValueListEditor, file
   controls, TWebBrowser.
6. **A4 to A6:** the rest of gap 10, TPrinter, `.dfm` reader (if wanted), the "common" later
   components (TButtonedEdit, TSearchBox, TNumberBox, TLinkLabel, TTrayIcon).

Rough size, using the S/M/L figures above (S 200, M 700, L 1,800 lines): roughly 55,000 to 70,000
lines of C for everything marked core or common, against the proposal's 32,000-line estimate. That
estimate was for what exists today; the gap is mostly the VCL members and object models that
the descriptors do not carry. To redo after the A2 spike. The proposal's "about 32,000 lines"
therefore needs revising upward.

## Not checked

- `libaes` and `libvdi` were not read, so whether `G_EDIT` exists in `objc.c` or the editor can
  do free-length UTF-8 text, and what the look functions (`look.c`) offer for check boxes, radio
  buttons and sliders, is taken from the proposal, not verified.
- The rtl units are mostly generated from the descriptors, so Pascal members equal descriptor
  members except where a `.pas` adds its own (listed above). `controls.pas` may add events I did
  not see; I read its type section and grepped the others.
- `sysutils`, `dateutils`, `strutils`, `math`, `types` were checked by routine names, not read.
- VCL member lists are from my memory of Delphi 7 and later help; where I wrote "no X", it means X is
  absent from `ncdesc.c` and the rtl, not that Delphi requires it for every program.
