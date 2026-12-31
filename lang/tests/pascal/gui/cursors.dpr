{ hidden: 5000 }
program Cursors;
{ a program's own mouse pointers: Graphics' TCursorImage (a .cur file's picture and hot spot, or any picture's), Screen.Cursors by
  number for the forms' and controls' Cursor; what is written after Application.Run comes when the program ends }
uses
  SysUtils, Classes, Types, Graphics, Controls, StdCtrls, ExtCtrls, Forms;

const
  crCross = 5;
  crPicture = 6;

type
  TMain = class(TForm)
  public
    Timer: TTimer;
    Ticks: Integer;
    procedure Tick(Sender: TObject);
    procedure Closed(Sender: TObject; var Action: TCloseAction);
    procedure Gone(Sender: TObject);
  end;

procedure TMain.Tick(Sender: TObject);
begin
  Inc(Ticks);
  if Ticks = 1 then
  begin
    { hidden for a while: the program goes on }
    Hide;
    WriteLn('hidden');
  end
  else if Ticks = 2 then
  begin
    Show;
    WriteLn('shown ', Screen.Cursors[crCross] <> 0);
  end
  else
    Close;
end;

procedure TMain.Closed(Sender: TObject; var Action: TCloseAction);
begin
  WriteLn('close');
end;

procedure TMain.Gone(Sender: TObject);
begin
  WriteLn('destroy');
end;

{ a .cur file: 32 x 32 pixels of one bit, its hot spot at 7, 9 }
procedure MakeCur(S: TStream);

  procedure Num(V, N: Integer);
  var
    B: Byte;
  begin
    while N > 0 do
    begin
      B := V and 255;
      S.WriteBuffer(B, 1);
      V := V shr 8;
      Dec(N);
    end;
  end;

var
  I: Integer;
begin
  Num(0, 2); Num(2, 2); Num(1, 2);
  Num(32, 1); Num(32, 1); Num(2, 1); Num(0, 1); Num(7, 2); Num(9, 2); Num(40 + 8 + 256, 4); Num(22, 4);
  Num(40, 4); Num(32, 4); Num(64, 4); Num(1, 2); Num(1, 2);
  for I := 1 to 6 do
    Num(0, 4);
  Num(0, 4); Num($FFFFFF, 4);
  { the picture from its last row: white in the upper half; the mask lets the left quarter be seen }
  for I := 31 downto 0 do
    if I < 16 then
      Num(-1, 4)
    else
      Num(0, 4);
  for I := 31 downto 0 do
  begin
    Num($00, 1); Num($FF, 1); Num($FF, 1); Num($FF, 1);
  end;
end;

var
  Main: TMain;
  Cur, Other: TCursorImage;
  S: TMemoryStream;
  P: TPanel;
  B: TButton;
begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Cur := TCursorImage.Create;
  S := TMemoryStream.Create;
  MakeCur(S);
  S.Position := 0;
  Cur.LoadFromStream(S);
  WriteLn(Cur.Width, 'x', Cur.Height, ' ', Cur.HotSpot.X, ',', Cur.HotSpot.Y, ' ', Cur.Handle <> 0, ' ', Cur.Handle = Cur.Handle);
  S.SaveToFile('cursors-test.cur');
  S.Free;
  Other := TCursorImage.Create;
  Other.LoadFromFile('cursors-test.cur');
  DeleteFile('cursors-test.cur');
  WriteLn(Other.HotSpot.X, ',', Other.HotSpot.Y, ' ', Other.Canvas.Pixels[2, 2] = clWhite, ' ', Other.Canvas.Pixels[2, 20] = clBlack);
  Screen.Cursors[crCross] := Cur.Handle;
  WriteLn(Screen.Cursors[crCross] = Cur.Handle, ' ', Screen.Cursors[99] = Screen.Cursors[98]);
  Other.SetSize(12, 12);
  Other.Canvas.Brush.Color := clRed;
  Other.Canvas.FillRect(Rect(0, 0, 12, 12));
  Other.HotSpot := Point(6, 6);
  Screen.Cursors[crPicture] := Other.ReleaseHandle;
  Other.Free;
  Cur.Free;
  P := TPanel.Create(Main);
  P.Parent := Main;
  P.SetBounds(10, 10, 200, 100);
  P.Cursor := crCross;
  B := TButton.Create(Main);
  B.Parent := P;
  B.SetBounds(10, 10, 80, 25);
  B.Cursor := crPicture;
  WriteLn(P.Cursor, ' ', B.Cursor);
  Screen.Cursor := crPicture;
  WriteLn(Screen.Cursor);
  Screen.Cursor := crDefault;
  Main.Timer := TTimer.Create(Main);
  Main.Timer.Interval := 60;
  Main.Timer.OnTimer := Main.Tick;
  Main.OnClose := Main.Closed;
  Main.OnDestroy := Main.Gone;
  WriteLn('run');
  Application.Run;
  WriteLn('run returns: ', Application.Terminated, ' ', Main.Ticks, ' ', Main.Visible);
end.
