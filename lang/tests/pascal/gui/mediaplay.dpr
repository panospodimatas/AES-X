{ hidden: 5000 }
// not: web tos
program MediaPlay;
{ A WAV file of silence, of its own: played, paused, sought }
uses SysUtils, Classes, Controls, Forms, ExtCtrls, StdCtrls, Buttons, MPlayer;
type
  TForm1 = class(TForm)
  public
    P: TMediaPlayer;
    T: TTimer;
    N: Integer;
    procedure Told(Sender: TObject);
    procedure Tick(Sender: TObject);
    procedure Clicked(Sender: TObject; Button: TMPBtnType; var DoDefault: Boolean);
    procedure Posted(Sender: TObject; Button: TMPBtnType);
  end;
var
  Form1: TForm1;

  procedure Wav(const Name: string; Ms: Integer);
  var
    F: TFileStream;
    B: array of Byte;
    Size: LongWord;
    procedure L(V: LongWord); begin V := NtoLE(V); F.WriteBuffer(V, 4); end;
    procedure W(V: Word); begin V := NtoLE(V); F.WriteBuffer(V, 2); end;
  begin
    F := TFileStream.Create(Name, fmCreate);
    Size := 8000 * 2 * Ms div 1000;
    F.WriteBuffer(PAnsiChar('RIFF')^, 4); L(36 + Size);
    F.WriteBuffer(PAnsiChar('WAVEfmt ')^, 8); L(16); W(1); W(1); L(8000); L(16000); W(2); W(16);
    F.WriteBuffer(PAnsiChar('data')^, 4); L(Size);
    SetLength(B, Size);
    F.WriteBuffer(B[0], Size);
    F.Free;
  end;

  function ModeName(M: TMPModes): string;
  begin
    case M of
      mpNotReady: Result := 'not ready'; mpStopped: Result := 'stopped'; mpPlaying: Result := 'playing'; mpPaused: Result := 'paused';
    else Result := 'mode ' + IntToStr(Ord(M));
    end;
  end;

procedure TForm1.Told(Sender: TObject);
begin
  WriteLn('told: ', Ord(P.NotifyValue), ', ', ModeName(P.Mode), ', at the end ', P.Position >= 790);
  Inc(N);
  if N = 1 then
  begin
    { once more, from the beginning by itself }
    P.Notify := True;
    P.Play;
    WriteLn('again: ', ModeName(P.Mode), ' ', P.Position < 400);
    P.Stop;
  end
  else
    Close;
end;

procedure TForm1.Tick(Sender: TObject);
begin
  T.Enabled := False;
  WriteLn('in the middle: ', ModeName(P.Mode), ' ', (P.Position > 0) and (P.Position < 800));
  P.Pause;
  WriteLn(ModeName(P.Mode));
  P.Pause;
  WriteLn(ModeName(P.Mode));
end;

procedure TForm1.Clicked(Sender: TObject; Button: TMPBtnType; var DoDefault: Boolean);
begin
  WriteLn('button ', Ord(Button));
  DoDefault := Button <> btStop;
end;

procedure TForm1.Posted(Sender: TObject; Button: TMPBtnType);
begin
  WriteLn('after ', Ord(Button));
end;

var
  I: Integer;
begin
  Wav('mediaplay.wav', 800);
  Application.Initialize;
  Application.CreateForm(TForm1, Form1);
  with Form1 do
  begin
    SetBounds(80, 80, 420, 200);
    P := TMediaPlayer.Create(Form1);
    P.Parent := Form1;
    P.Left := 10;
    P.Top := 10;
    P.VisibleButtons := P.VisibleButtons - [btEject];
    WriteLn(P.Width, ' ', P.Height, ' ', P.ControlCount, ' ', P.Controls[1].Left, ' ', P.Controls[0].Enabled);
    try
      P.Play;
    except
      on E: EMCIDeviceError do
        WriteLn(E.Message);
    end;
    P.FileName := 'none.wav';
    try
      P.Open;
    except
      on E: EMCIDeviceError do
        WriteLn('not opened: ', P.Error <> 0, ' ', P.ErrorMessage <> '');
    end;
    P.FileName := 'mediaplay.wav';
    P.Open;
    WriteLn(ModeName(P.Mode), ' ', P.Length, ' ', P.Position, ' ', P.Tracks, ' ', mpCanPlay in P.Capabilities, ' ', mpUsesWindow in P.Capabilities);
    for I := 0 to 7 do
      Write(Ord(P.Controls[I].Enabled), ' ');
    WriteLn;
    P.Position := 300;
    WriteLn(P.Position);
    P.Rewind;
    P.StartPos := 200;
    P.EndPos := 300;
    P.Wait := True;
    P.Play;
    WriteLn('played: ', ModeName(P.Mode), ' ', P.Position);
    P.Next;
    WriteLn(P.Position);
    P.Previous;
    WriteLn(P.Position);
    P.OnNotify := Told;
    P.OnClick := Clicked;
    P.OnPostClick := Posted;
    P.Notify := True;
    (P.Controls[2] as TSpeedButton).Click;
    (P.Controls[0] as TSpeedButton).Click;
    WriteLn(ModeName(P.Mode));
    T := TTimer.Create(Form1);
    T.Interval := 250;
    T.OnTimer := Tick;
  end;
  Application.Run;
  Form1.P.Close;
  WriteLn(ModeName(Form1.P.Mode));
  DeleteFile('mediaplay.wav');
end.
