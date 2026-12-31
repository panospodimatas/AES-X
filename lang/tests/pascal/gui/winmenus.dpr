program winmenus;
{ inject: wait:100;pick:1;wait:2500 }
// not: linux freebsd netbsd gemx web tos

{ Windows's own menus: what AESXCL's items give them, read back from the window's menu bar with Windows's functions:
  the letters, the shortcuts, dots, ticks, the default item, pictures; then after changes; at last a pop-up menu while
  the program has no window }

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, ExtCtrls, Menus;

type
  TItemInfo = packed record
    cbSize, fMask, fType, fState, wID, Filler1: LongWord;
    hSubMenu, hbmpChecked, hbmpUnchecked: PtrUInt;
    dwItemData: PtrUInt;
    dwTypeData: Pointer;
    cch, Filler: LongWord;
    hbmpItem: PtrUInt;
  end;

  TMain = class(TForm)
    procedure Look(Sender: TObject);
    procedure Chosen(Sender: TObject);
  end;

function FindWindowA(C, T: PAnsiChar): PtrUInt; stdcall; external 'user32';
function BarOf(H: PtrUInt): PtrUInt; stdcall; external 'user32' name 'GetMenu';
function GetSubMenu(M: PtrUInt; I: Integer): PtrUInt; stdcall; external 'user32';
function GetMenuItemCount(M: PtrUInt): Integer; stdcall; external 'user32';
function GetMenuItemInfoA(M: PtrUInt; I: LongWord; ByPos: LongInt; var Info: TItemInfo): LongInt; stdcall; external 'user32';

var
  Main: TMain;
  Bar: TMainMenu;
  Pop: TPopupMenu;
  Pics: TImageList;
  FileMenu, View, M: TMenuItem;
  Clock: TTimer;
  B: TBitmap;
  Turn, I: Integer;

procedure ShowMenu(Menu: PtrUInt; const Before: string);
var
  Info: TItemInfo;
  Text: array[0..199] of AnsiChar;
  S: string;
  K, N: Integer;
begin
  for K := 0 to GetMenuItemCount(Menu) - 1 do
  begin
    FillChar(Info, SizeOf(Info), 0);
    FillChar(Text, SizeOf(Text), 0);
    Info.cbSize := SizeOf(Info);
    Info.fMask := $1 or $4 or $40 or $80 or $100;
    Info.dwTypeData := @Text;
    Info.cch := 200;
    if GetMenuItemInfoA(Menu, K, 1, Info) = 0 then
    begin
      WriteLn(Before, 'no item ', K);
      Continue;
    end;
    S := '';
    for N := 0 to 199 do
      if Text[N] = #0 then
        Break
      else if Text[N] = #9 then
        S := S + ' -> '
      else
        S := S + Text[N];
    if Info.fType and $800 <> 0 then S := '---';
    if Info.fState and $3 <> 0 then S := S + ', gray';
    if Info.fState and $8 <> 0 then S := S + ', checked';
    if Info.fType and $200 <> 0 then S := S + ', a dot';
    if Info.fState and $1000 <> 0 then S := S + ', default';
    if Info.hbmpItem <> 0 then S := S + ', a picture';
    WriteLn(Before, S);
    if Info.hSubMenu <> 0 then
      ShowMenu(Info.hSubMenu, Before + '  ');
  end;
end;

procedure TMain.Chosen(Sender: TObject);
begin
  WriteLn('chosen ', TMenuItem(Sender).Caption, ', windows shown: ', Ord(Main.Visible));
end;

procedure TMain.Look(Sender: TObject);
begin
  Inc(Turn);
  WriteLn('-- ', Turn);
  ShowMenu(BarOf(FindWindowA('AESXCLWindow', 'winmenus of AESXCL')), '');
  case Turn of
    1:
      begin
        FileMenu.Items[0].Default := True;
        WriteLn(FileMenu.Items[0].Default, ' ', FileMenu.Items[1].Default);
        FileMenu.Items[0].ImageIndex := -1;
        FileMenu.Items[1].Caption := 'Op&en it';
        FileMenu.Items[2].Enabled := True;
        View.Items[0].Checked := True;
        View.Items[2].RadioItem := False;
      end;
    2:
      begin
        FileMenu.Items[0].Default := False;
        Bar.Images := nil;
        View.Visible := False;
      end;
    3:
      begin
        Clock.Enabled := False;
        Hide;
        Pop.Popup(200, 200);
        WriteLn('back');
        Application.Terminate;
      end;
  end;
end;

function Item(const ACaption: string; AImage: Integer; AShort: TShortCut): TMenuItem;
begin
  Result := TMenuItem.Create(Main);
  Result.Caption := ACaption;
  Result.ImageIndex := AImage;
  Result.ShortCut := AShort;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Caption := 'winmenus of AESXCL';
  Pics := TImageList.Create(Main);
  Pics.Width := 16;
  Pics.Height := 16;
  for I := 0 to 2 do
  begin
    B := TBitmap.Create;
    B.SetSize(16, 16);
    B.Canvas.Brush.Color := clWhite;
    B.Canvas.FillRect(Rect(0, 0, 16, 16));
    case I of
      0: B.Canvas.Brush.Color := clRed;
      1: B.Canvas.Brush.Color := clGreen;
      2: B.Canvas.Brush.Color := clBlue;
    end;
    B.Canvas.Ellipse(1, 1, 15, 15);
    B.SaveToFile('winmenus.bmp');
    Pics.Add('winmenus.bmp');
    B.Free;
    DeleteFile('winmenus.bmp');
  end;
  Bar := TMainMenu.Create(Main);
  Bar.Images := Pics;
  FileMenu := Item('&File', -1, 0);
  FileMenu.Add(Item('&New', 0, ShortCut(Ord('N'), [ssCtrl])));
  FileMenu.Add(Item('&Open...', 1, ShortCut(Ord('O'), [ssCtrl])));
  FileMenu.Items[1].Default := True;
  M := Item('&Save', 2, ShortCut(Ord('S'), [ssCtrl]));
  M.Enabled := False;
  FileMenu.Add(M);
  FileMenu.Add(Item('-', -1, 0));
  FileMenu.Add(Item('Fish && chips', -1, 0));
  FileMenu.Add(Item('E&xit', -1, 0));
  Bar.Items.Add(FileMenu);
  View := Item('&View', -1, 0);
  for I := 1 to 3 do
  begin
    M := Item('Size &' + IntToStr(I), -1, 0);
    M.GroupIndex := 1;
    M.RadioItem := True;
    M.Checked := I = 2;
    View.Add(M);
  end;
  M := Item('&Tool bar', -1, 0);
  M.Checked := True;
  View.Add(M);
  Bar.Items.Add(View);
  Main.Menu := Bar;
  Pop := TPopupMenu.Create(Main);
  Pop.Items.Add(Item('&One', -1, 0));
  Pop.Items.Add(Item('&Two', -1, 0));
  Pop.Items[1].OnClick := Main.Chosen;
  Clock := TTimer.Create(Main);
  Clock.Interval := 250;
  Clock.OnTimer := Main.Look;
  Application.Run;
end.
