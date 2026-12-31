unit CodeEdit;
{ gxPascal's CodeEdit: TCodeEdit, an editor for program text -- AESXCL's (axcode.h),
  which is Scintilla: the language's words in colour, line numbers, marks in the
  margin, undo and redo without end, find and replace.

  Its text is UTF-8, its lines end as they came; SelStart, SelLength and CaretPos
  count characters.  OnChange and OnStatusChange come once its form shows.  On
  Windows the editor is a window of its own, which takes the letters and the
  arrows itself: OnKeyDown has the F-keys, Escape, Alt's and Ctrl's there, and
  OnMouseDown nothing. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Types, SysUtils, Classes, Controls;

type
  TCodeLanguage = (lgText, lgC, lgCPP, lgPascal, lgBasic, lgForm);

  { a line's mark in the margin }
  TCodeMark = (cmError, cmWarning, cmHere);

  TCodeFindOption = (cfMatchCase, cfWholeWord, cfBackward, cfWrap);
  TCodeFindOptions = set of TCodeFindOption;

  TCodeEdit = class;

  { each line read and written in its place, the others untouched }
  TNPCodeLines = class(TStrings)
  private
    FEdit: TCodeEdit;
    procedure Replace(AFrom, ATo: PtrInt; const S: AnsiString);
    function LineEnd: AnsiString;
  protected
    function Get(Index: Integer): string; override;
    function GetCount: Integer; override;
    procedure Put(Index: Integer; const S: string); override;
    function GetTextStr: string; override;
    procedure SetTextStr(const Value: string); override;
  public
    procedure Clear; override;
    procedure Delete(Index: Integer); override;
    procedure Insert(Index: Integer; const S: string); override;
  end;

  TCodeEdit = class(TWinControl)
  private
    FLines: TNPCodeLines;
    FOnStatusChange: TNotifyEvent;
    function GetText: string;
    procedure SetText(const Value: string);
    function GetLines: TStrings;
    procedure SetLines(Value: TStrings);
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
    function GetModified: Boolean;
    procedure SetModified(Value: Boolean);
    function GetSelStart: Integer;
    procedure SetSelStart(Value: Integer);
    function GetSelLength: Integer;
    procedure SetSelLength(Value: Integer);
    function GetSelText: string;
    procedure SetSelText(const Value: string);
    function GetCaretPos: TPoint;
    procedure SetCaretPos(const Value: TPoint);
    function GetLine: Integer;
    function GetColumn: Integer;
    function GetLineCount: Integer;
    function GetLanguage: TCodeLanguage;
    procedure SetLanguage(Value: TCodeLanguage);
    function GetScheme: string;
    procedure SetScheme(const Value: string);
    function GetWindowBars: Boolean;
    procedure SetWindowBars(Value: Boolean);
    function GetTabWidth: Integer;
    procedure SetTabWidth(Value: Integer);
    function GetUseTabs: Boolean;
    procedure SetUseTabs(Value: Boolean);
  public
    destructor Destroy; override;
    class function NCWord: string; override;
    procedure NPAttach(ABind: Pointer); override;
    procedure DoOther(Event: Integer); override;
    procedure StatusChange; virtual;
    procedure Clear;
    procedure SelectAll;
    procedure ClearSelection;
    procedure CutToClipboard;
    procedure CopyToClipboard;
    procedure PasteFromClipboard;
    procedure Undo;
    procedure Redo;
    procedure ClearUndo;
    function CanUndo: Boolean;
    function CanRedo: Boolean;
    { the file as it is, coloured by its name's extension; EFOpenError, EFCreateError when it cannot be }
    procedure LoadFromFile(const FileName: string);
    procedure SaveToFile(const FileName: string);
    class function LanguageOf(const FileName: string): TCodeLanguage;
    { shown there: both from 1 }
    procedure GotoLine(ALine: Integer; AColumn: Integer = 1);
    { from the cursor on; found: selected and shown }
    function Find(const What: string; Options: TCodeFindOptions = []): Boolean;
    { everywhere; how many there were.  One Undo takes them all back }
    function ReplaceAll(const What, ReplaceWith: string; Options: TCodeFindOptions = []): Integer;
    procedure Mark(ALine: Integer; Kind: TCodeMark);
    procedure ClearMarks(Kind: TCodeMark);
    { Scintilla's own messages (Scintilla.h's SCI_) }
    function Send(Msg: Cardinal; WParam: PtrUInt = 0; LParam: PtrInt = 0): PtrInt;
    property Text: string read GetText write SetText;
    property Lines: TStrings read GetLines write SetLines;
    { for the user: the program may still change it }
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly;
    { since it was set, loaded or saved; it can be set to False only }
    property Modified: Boolean read GetModified write SetModified;
    property SelStart: Integer read GetSelStart write SetSelStart;
    property SelLength: Integer read GetSelLength write SetSelLength;
    property SelText: string read GetSelText write SetSelText;
    { the cursor: X its character, Y its line, 0 the first }
    property CaretPos: TPoint read GetCaretPos write SetCaretPos;
    { the cursor as an editor shows it: from 1, a tab as wide as it is }
    property Line: Integer read GetLine;
    property Column: Integer read GetColumn;
    { one more than Lines has when the last one is empty }
    property LineCount: Integer read GetLineCount;
    property Language: TCodeLanguage read GetLanguage write SetLanguage;
    { its colours: a scheme's name or path; '' the system's }
    property ColorScheme: string read GetScheme write SetScheme;
    { GemX and Atari: the window's own scroll bars when it fills the window }
    property WindowBars: Boolean read GetWindowBars write SetWindowBars;
    property TabWidth: Integer read GetTabWidth write SetTabWidth;
    property UseTabs: Boolean read GetUseTabs write SetUseTabs;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    { the cursor, the selection or Modified is another }
    property OnStatusChange: TNotifyEvent read FOnStatusChange write FOnStatusChange;
  end;

implementation

const
  { gxpgui.h's NPG_E_STATUS }
  exStatus = 144;
  { Scintilla.h's }
  SCI_SETSAVEPOINT = 2014;
  SCI_GETEOLMODE = 2030;
  SCI_SETTABWIDTH = 2036;
  SCI_GETTABWIDTH = 2121;
  SCI_SETINDENT = 2122;
  SCI_SETUSETABS = 2124;
  SCI_GETUSETABS = 2125;
  SCI_GETLINEENDPOSITION = 2136;
  SCI_GETREADONLY = 2140;
  SCI_GETLINE = 2153;
  SCI_GETLINECOUNT = 2154;
  SCI_POSITIONFROMLINE = 2167;
  SCI_SETREADONLY = 2171;
  SCI_SETTARGETSTART = 2190;
  SCI_SETTARGETEND = 2192;
  SCI_REPLACETARGET = 2194;
  SCI_LINELENGTH = 2350;

  LISTINDEXERROR = 'List index (%d) out of bounds';

function npg_cstr(S: PAnsiChar): string; external;
function npg_status_event: Pointer; external;
procedure ax_set_text(C: Pointer; S: PAnsiChar); cdecl; external;
function ax_text(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_set_read_only(C: Pointer; Value: Integer); cdecl; external;
function ax_read_only(C: Pointer): Integer; cdecl; external;
function ax_sel_start(C: Pointer): Integer; cdecl; external;
procedure ax_set_sel_start(C: Pointer; Value: Integer); cdecl; external;
function ax_sel_length(C: Pointer): Integer; cdecl; external;
procedure ax_set_sel_length(C: Pointer; Value: Integer); cdecl; external;
function ax_sel_text(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_set_sel_text(C: Pointer; S: PAnsiChar); cdecl; external;
procedure ax_caret_pos(C, X, Y: Pointer); cdecl; external;
procedure ax_set_caret_pos(C: Pointer; X, Y: Integer); cdecl; external;
procedure ax_on_status_change(C, Event, Data: Pointer); cdecl; external;
function ax_code_send(C: Pointer; Msg: Cardinal; W: PtrUInt; L: PtrInt): PtrInt; cdecl; external;
procedure ax_code_set_language(C: Pointer; Lang: Integer); cdecl; external;
function ax_code_language(C: Pointer): Integer; cdecl; external;
function ax_code_language_of(Path: PAnsiChar): Integer; cdecl; external;
function ax_code_set_colors(C: Pointer; Scheme: PAnsiChar): Integer; cdecl; external;
function ax_code_colors(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_code_set_window_bars(C: Pointer; Value: Integer); cdecl; external;
function ax_code_window_bars(C: Pointer): Integer; cdecl; external;
function ax_code_load_file(C: Pointer; Path: PAnsiChar): Integer; cdecl; external;
function ax_code_save_file(C: Pointer; Path: PAnsiChar): Integer; cdecl; external;
function ax_code_modified(C: Pointer): Integer; cdecl; external;
function ax_code_can_undo(C: Pointer): Integer; cdecl; external;
function ax_code_can_redo(C: Pointer): Integer; cdecl; external;
procedure ax_code_undo(C: Pointer); cdecl; external;
procedure ax_code_redo(C: Pointer); cdecl; external;
procedure ax_code_empty_undo(C: Pointer); cdecl; external;
procedure ax_code_cut(C: Pointer); cdecl; external;
procedure ax_code_copy(C: Pointer); cdecl; external;
procedure ax_code_paste(C: Pointer); cdecl; external;
procedure ax_code_select_all(C: Pointer); cdecl; external;
function ax_code_line(C: Pointer): Integer; cdecl; external;
function ax_code_column(C: Pointer): Integer; cdecl; external;
procedure ax_code_goto(C: Pointer; Line, Column: Integer); cdecl; external;
function ax_code_find(C: Pointer; What: PAnsiChar; Flags: Integer): Integer; cdecl; external;
function ax_code_replace_all(C: Pointer; What, ReplaceWith: PAnsiChar; Flags: Integer): Integer; cdecl; external;
procedure ax_code_mark(C: Pointer; Line, Kind: Integer); cdecl; external;

{ TNPCodeLines }

function TNPCodeLines.LineEnd: AnsiString;
begin
  case FEdit.Send(SCI_GETEOLMODE) of
    0: Result := #13#10;
    1: Result := #13;
  else
    Result := #10;
  end;
end;

{ read only is for the user }
procedure TNPCodeLines.Replace(AFrom, ATo: PtrInt; const S: AnsiString);
var
  Kept: PtrInt;
begin
  Kept := FEdit.Send(SCI_GETREADONLY);
  FEdit.Send(SCI_SETREADONLY, 0);
  FEdit.Send(SCI_SETTARGETSTART, AFrom);
  FEdit.Send(SCI_SETTARGETEND, ATo);
  FEdit.Send(SCI_REPLACETARGET, Length(S), PtrInt(PAnsiChar(S)));
  FEdit.Send(SCI_SETREADONLY, Kept);
end;

{ what is after the last line's end is a line when there is something }
function TNPCodeLines.GetCount: Integer;
begin
  Result := FEdit.Send(SCI_GETLINECOUNT);
  if FEdit.Send(SCI_LINELENGTH, Result - 1) = 0 then
    Dec(Result);
end;

function TNPCodeLines.Get(Index: Integer): string;
var
  S: AnsiString;
  N: PtrInt;
begin
  if (Index < 0) or (Index >= GetCount) then
    Error(LISTINDEXERROR, Index);
  N := FEdit.Send(SCI_LINELENGTH, Index);
  SetLength(S, N);
  if N > 0 then
    FEdit.Send(SCI_GETLINE, Index, PtrInt(PAnsiChar(S)));
  while (N > 0) and (S[N] in [#13, #10]) do
    Dec(N);
  SetLength(S, N);
  Result := S;
end;

procedure TNPCodeLines.Put(Index: Integer; const S: string);
begin
  if (Index < 0) or (Index >= GetCount) then
    Error(LISTINDEXERROR, Index);
  Replace(FEdit.Send(SCI_POSITIONFROMLINE, Index), FEdit.Send(SCI_GETLINEENDPOSITION, Index), AnsiString(S));
end;

procedure TNPCodeLines.Insert(Index: Integer; const S: string);
var
  At: PtrInt;
begin
  if (Index < 0) or (Index > GetCount) then
    Error(LISTINDEXERROR, Index);
  if Index < FEdit.Send(SCI_GETLINECOUNT) then
  begin
    At := FEdit.Send(SCI_POSITIONFROMLINE, Index);
    Replace(At, At, AnsiString(S) + LineEnd);
  end
  else
  begin
    { the last line has no end yet }
    At := FEdit.Send(SCI_GETLINEENDPOSITION, Index - 1);
    Replace(At, At, LineEnd + AnsiString(S) + LineEnd);
  end;
end;

procedure TNPCodeLines.Delete(Index: Integer);
var
  At: PtrInt;
begin
  if (Index < 0) or (Index >= GetCount) then
    Error(LISTINDEXERROR, Index);
  At := FEdit.Send(SCI_POSITIONFROMLINE, Index);
  Replace(At, At + FEdit.Send(SCI_LINELENGTH, Index), '');
end;

procedure TNPCodeLines.Clear;
begin
  FEdit.Text := '';
end;

function TNPCodeLines.GetTextStr: string;
begin
  Result := FEdit.Text;
end;

procedure TNPCodeLines.SetTextStr(const Value: string);
begin
  FEdit.Text := Value;
end;

{ TCodeEdit }

destructor TCodeEdit.Destroy;
begin
  FLines.Free;
  inherited Destroy;
end;

class function TCodeEdit.NCWord: string;
begin
  Result := 'TCodeEdit';
end;

procedure TCodeEdit.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  ax_on_status_change(npg_bind_control(ABind), npg_status_event, ABind);
end;

procedure TCodeEdit.DoOther(Event: Integer);
begin
  if Event = exStatus then
    StatusChange
  else
    inherited DoOther(Event);
end;

procedure TCodeEdit.StatusChange;
begin
  if Assigned(FOnStatusChange) then
    FOnStatusChange(Self);
end;

function TCodeEdit.Send(Msg: Cardinal; WParam: PtrUInt; LParam: PtrInt): PtrInt;
begin
  Result := ax_code_send(Handle, Msg, WParam, LParam);
end;

function TCodeEdit.GetText: string;
begin
  Result := npg_cstr(ax_text(Handle));
end;

procedure TCodeEdit.SetText(const Value: string);
begin
  ax_set_text(Handle, PAnsiChar(AnsiString(Value)));
end;

function TCodeEdit.GetLines: TStrings;
begin
  if FLines = nil then
  begin
    FLines := TNPCodeLines.Create;
    FLines.FEdit := Self;
  end;
  Result := FLines;
end;

procedure TCodeEdit.SetLines(Value: TStrings);
begin
  GetLines.Assign(Value);
end;

procedure TCodeEdit.Clear;
begin
  Text := '';
end;

function TCodeEdit.GetReadOnly: Boolean;
begin
  Result := ax_read_only(Handle) <> 0;
end;

procedure TCodeEdit.SetReadOnly(Value: Boolean);
begin
  ax_set_read_only(Handle, Ord(Value));
end;

function TCodeEdit.GetModified: Boolean;
begin
  Result := ax_code_modified(Handle) <> 0;
end;

procedure TCodeEdit.SetModified(Value: Boolean);
begin
  if not Value then
    Send(SCI_SETSAVEPOINT);
end;

function TCodeEdit.GetSelStart: Integer;
begin
  Result := ax_sel_start(Handle);
end;

procedure TCodeEdit.SetSelStart(Value: Integer);
begin
  ax_set_sel_start(Handle, Value);
end;

function TCodeEdit.GetSelLength: Integer;
begin
  Result := ax_sel_length(Handle);
end;

procedure TCodeEdit.SetSelLength(Value: Integer);
begin
  ax_set_sel_length(Handle, Value);
end;

function TCodeEdit.GetSelText: string;
begin
  Result := npg_cstr(ax_sel_text(Handle));
end;

procedure TCodeEdit.SetSelText(const Value: string);
begin
  ax_set_sel_text(Handle, PAnsiChar(AnsiString(Value)));
end;

function TCodeEdit.GetCaretPos: TPoint;
begin
  ax_caret_pos(Handle, @Result.X, @Result.Y);
end;

procedure TCodeEdit.SetCaretPos(const Value: TPoint);
begin
  ax_set_caret_pos(Handle, Value.X, Value.Y);
end;

function TCodeEdit.GetLine: Integer;
begin
  Result := ax_code_line(Handle);
end;

function TCodeEdit.GetColumn: Integer;
begin
  Result := ax_code_column(Handle);
end;

function TCodeEdit.GetLineCount: Integer;
begin
  Result := Send(SCI_GETLINECOUNT);
end;

procedure TCodeEdit.SelectAll;
begin
  ax_code_select_all(Handle);
end;

procedure TCodeEdit.ClearSelection;
begin
  if SelLength > 0 then
    SelText := '';
end;

procedure TCodeEdit.CutToClipboard;
begin
  ax_code_cut(Handle);
end;

procedure TCodeEdit.CopyToClipboard;
begin
  ax_code_copy(Handle);
end;

procedure TCodeEdit.PasteFromClipboard;
begin
  ax_code_paste(Handle);
end;

procedure TCodeEdit.Undo;
begin
  ax_code_undo(Handle);
end;

procedure TCodeEdit.Redo;
begin
  ax_code_redo(Handle);
end;

procedure TCodeEdit.ClearUndo;
begin
  ax_code_empty_undo(Handle);
end;

function TCodeEdit.CanUndo: Boolean;
begin
  Result := ax_code_can_undo(Handle) <> 0;
end;

function TCodeEdit.CanRedo: Boolean;
begin
  Result := ax_code_can_redo(Handle) <> 0;
end;

procedure TCodeEdit.LoadFromFile(const FileName: string);
begin
  if ax_code_load_file(Handle, PAnsiChar(AnsiString(FileName))) <> 0 then
    raise EFOpenError.CreateFmt('Cannot open file "%s"', [FileName]);
end;

procedure TCodeEdit.SaveToFile(const FileName: string);
begin
  if ax_code_save_file(Handle, PAnsiChar(AnsiString(FileName))) <> 0 then
    raise EFCreateError.CreateFmt('Cannot create file "%s"', [FileName]);
end;

class function TCodeEdit.LanguageOf(const FileName: string): TCodeLanguage;
begin
  Result := TCodeLanguage(ax_code_language_of(PAnsiChar(AnsiString(FileName))));
end;

procedure TCodeEdit.GotoLine(ALine, AColumn: Integer);
begin
  ax_code_goto(Handle, ALine, AColumn);
end;

{ axcode.h's AX_FIND_ }
function FindFlags(Options: TCodeFindOptions): Integer;
begin
  Result := 0;
  if cfMatchCase in Options then Result := Result or 1;
  if cfWholeWord in Options then Result := Result or 2;
  if cfBackward in Options then Result := Result or 4;
  if cfWrap in Options then Result := Result or 8;
end;

function TCodeEdit.Find(const What: string; Options: TCodeFindOptions): Boolean;
begin
  Result := ax_code_find(Handle, PAnsiChar(AnsiString(What)), FindFlags(Options)) <> 0;
end;

function TCodeEdit.ReplaceAll(const What, ReplaceWith: string; Options: TCodeFindOptions): Integer;
var
  A, B: AnsiString;
begin
  A := What;
  B := ReplaceWith;
  Result := ax_code_replace_all(Handle, PAnsiChar(A), PAnsiChar(B), FindFlags(Options));
end;

procedure TCodeEdit.Mark(ALine: Integer; Kind: TCodeMark);
begin
  if ALine > 0 then
    ax_code_mark(Handle, ALine, Ord(Kind));
end;

procedure TCodeEdit.ClearMarks(Kind: TCodeMark);
begin
  ax_code_mark(Handle, 0, Ord(Kind));
end;

function TCodeEdit.GetLanguage: TCodeLanguage;
begin
  Result := TCodeLanguage(ax_code_language(Handle));
end;

procedure TCodeEdit.SetLanguage(Value: TCodeLanguage);
begin
  ax_code_set_language(Handle, Ord(Value));
end;

function TCodeEdit.GetScheme: string;
begin
  Result := npg_cstr(ax_code_colors(Handle));
end;

procedure TCodeEdit.SetScheme(const Value: string);
begin
  ax_code_set_colors(Handle, PAnsiChar(AnsiString(Value)));
end;

function TCodeEdit.GetWindowBars: Boolean;
begin
  Result := ax_code_window_bars(Handle) <> 0;
end;

procedure TCodeEdit.SetWindowBars(Value: Boolean);
begin
  ax_code_set_window_bars(Handle, Ord(Value));
end;

function TCodeEdit.GetTabWidth: Integer;
begin
  Result := Send(SCI_GETTABWIDTH);
end;

procedure TCodeEdit.SetTabWidth(Value: Integer);
begin
  if Value < 1 then
    Value := 1;
  Send(SCI_SETTABWIDTH, Value);
  Send(SCI_SETINDENT, Value);
end;

function TCodeEdit.GetUseTabs: Boolean;
begin
  Result := Send(SCI_GETUSETABS) <> 0;
end;

procedure TCodeEdit.SetUseTabs(Value: Boolean);
begin
  Send(SCI_SETUSETABS, Ord(Value));
end;

end.
