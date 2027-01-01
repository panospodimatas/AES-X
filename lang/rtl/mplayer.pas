unit MPlayer;
{ gxPascal's own: TMediaPlayer, by the names of Delphi's unit.

  On Windows it plays what Windows' MCI plays: sound (wav, mid, mp3, wma), video (avi, wmv, mp4) as far as this Windows has
  a decoder that MCI can use, audio CDs; and it records with the waveaudio device.  On Linux, GemX and the BSDs it plays WAV files, on a web page what the
  browser plays; on an Atari nothing: Open raises EMCIDeviceError there. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, ExtCtrls, Buttons;

type
  TMPBtnType = (btPlay, btPause, btStop, btNext, btPrev, btStep, btBack, btRecord, btEject);
  TButtonSet = set of TMPBtnType;

  TMPModes = (mpNotReady, mpStopped, mpPlaying, mpRecording, mpSeeking, mpPaused, mpOpen);
  TMPDeviceTypes = (dtAutoSelect, dtAVIVideo, dtCDAudio, dtDAT, dtDigitalVideo, dtMMMovie, dtOther, dtOverlay, dtScanner,
    dtSequencer, dtVCR, dtVideodisc, dtWaveAudio);
  TMPTimeFormats = (tfMilliseconds, tfHMS, tfMSF, tfFrames, tfSMPTE24, tfSMPTE25, tfSMPTE30, tfSMPTE30Drop, tfBytes,
    tfSamples, tfTMSF);
  TMPNotifyValues = (nvSuccessful, nvSuperseded, nvAborted, nvFailure);
  TMPDevCaps = (mpCanStep, mpCanEject, mpCanPlay, mpCanRecord, mpUsesWindow);
  TMPDevCapsSet = set of TMPDevCaps;

  EMPNotify = procedure(Sender: TObject; Button: TMPBtnType; var DoDefault: Boolean) of object;
  EMPPostNotify = procedure(Sender: TObject; Button: TMPBtnType) of object;

  EMCIDeviceError = class(Exception);

  TMediaPlayer = class(TCustomPanel)
  private
    FDevice: Pointer;
    FButtons: array[TMPBtnType] of TSpeedButton;
    FTimer: TTimer;
    FFileName: string;
    FDeviceType: TMPDeviceTypes;
    FTimeFormat: TMPTimeFormats;
    FVisible, FEnabled, FColored: TButtonSet;
    FAutoEnable, FAutoOpen, FAutoRewind, FShareable, FLaying: Boolean;
    FNotify, FWait, FNotifySet, FWaitSet: Boolean;
    FNotifyValue: TMPNotifyValues;
    FFrom, FTo: Longint;
    FFromSet, FToSet: Boolean;
    FFrames: Longint;
    FError: Longint;
    FErrorMessage: string;
    FDisplay: TWinControl;
    FDisplayRect: TRect;
    FMode: TMPModes;
    FWaits: Boolean;
    FCaps: TMPDevCapsSet;
    FOnClick: EMPNotify;
    FOnPostClick: EMPPostNotify;
    FOnNotify: TNotifyEvent;
    procedure DrawGlyph(B: TMPBtnType);
    procedure Lay;
    procedure Enable;
    procedure Pressed(Sender: TObject);
    procedure Tick(Sender: TObject);
    procedure Did(NewMode: TMPModes);
    procedure Ends(Value: TMPNotifyValues);
    procedure Need;
    function Command(const S: string; var Answer: string): Boolean;
    procedure Tell(const S: string);
    function Ask(const S: string): string;
    function AskNumber(const S: string): Longint;
    procedure SetVisibleButtons(Value: TButtonSet);
    procedure SetEnabledButtons(Value: TButtonSet);
    procedure SetColoredButtons(Value: TButtonSet);
    procedure SetAutoEnable(Value: Boolean);
    procedure SetFileName(const Value: string);
    procedure SetNotify(Value: Boolean);
    procedure SetWait(Value: Boolean);
    procedure SetStartPos(Value: Longint);
    procedure SetEndPos(Value: Longint);
    procedure SetPosition(Value: Longint);
    procedure SetTimeFormat(Value: TMPTimeFormats);
    procedure SetDisplay(Value: TWinControl);
    function GetMode: TMPModes;
    function GetPosition: Longint;
    function GetLength: Longint;
    function GetStart: Longint;
    function GetTracks: Longint;
    function GetTrackLength(Track: Integer): Longint;
    function GetTrackPosition(Track: Integer): Longint;
  protected
    procedure Loaded; override;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure DoNotify; virtual;
    procedure Click(Button: TMPBtnType; var DoDefault: Boolean); reintroduce; overload; virtual;
    procedure PostClick(Button: TMPBtnType); virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure SetBounds(ALeft, ATop, AWidth, AHeight: Integer); override;
    procedure Resize; override;
    procedure Open;
    procedure Close;
    { from StartPos to EndPos when they were set since the last one, else from here to the end }
    procedure Play;
    procedure Stop;
    { playing it pauses, paused it goes on }
    procedure Pause;
    procedure PauseOnly;
    procedure Resume;
    procedure Rewind;
    { the next track, or the end; the track's beginning, or the one before it }
    procedure Next;
    procedure Previous;
    { Frames further, back }
    procedure Step;
    procedure Back;
    procedure StartRecording;
    { what was recorded, into FileName }
    procedure Save;
    procedure Eject;
    property Capabilities: TMPDevCapsSet read FCaps;
    { the last method's: 0, or what ErrorMessage says }
    property Error: Longint read FError;
    property ErrorMessage: string read FErrorMessage;
    property Mode: TMPModes read GetMode;
    property Length: Longint read GetLength;
    property Position: Longint read GetPosition write SetPosition;
    property Start: Longint read GetStart;
    property StartPos: Longint read FFrom write SetStartPos;
    property EndPos: Longint read FTo write SetEndPos;
    property Tracks: Longint read GetTracks;
    property TrackLength[Track: Integer]: Longint read GetTrackLength;
    property TrackPosition[Track: Integer]: Longint read GetTrackPosition;
    { for the next method alone: OnNotify when it is done; the method comes back only then }
    property Notify: Boolean read FNotify write SetNotify;
    property Wait: Boolean read FWait write SetWait;
    property NotifyValue: TMPNotifyValues read FNotifyValue;
    property TimeFormat: TMPTimeFormats read FTimeFormat write SetTimeFormat;
    { kept: the picture fills Display }
    property DisplayRect: TRect read FDisplayRect write FDisplayRect;
  published
    property ColoredButtons: TButtonSet read FColored write SetColoredButtons;
    property EnabledButtons: TButtonSet read FEnabled write SetEnabledButtons;
    property VisibleButtons: TButtonSet read FVisible write SetVisibleButtons;
    { the buttons that make sense now are enabled }
    property AutoEnable: Boolean read FAutoEnable write SetAutoEnable default True;
    property AutoOpen: Boolean read FAutoOpen write FAutoOpen default False;
    property AutoRewind: Boolean read FAutoRewind write FAutoRewind default True;
    property DeviceType: TMPDeviceTypes read FDeviceType write FDeviceType default dtAutoSelect;
    { where a video shows; nil: in a window of its own }
    property Display: TWinControl read FDisplay write SetDisplay;
    property FileName: string read FFileName write SetFileName;
    property Frames: Longint read FFrames write FFrames default 1;
    property Shareable: Boolean read FShareable write FShareable default False;
    property OnClick: EMPNotify read FOnClick write FOnClick;
    property OnPostClick: EMPPostNotify read FOnPostClick write FOnPostClick;
    property OnNotify: TNotifyEvent read FOnNotify write FOnNotify;
  end;

function MPFileNameToDeviceType(const FileName: string): TMPDeviceTypes;

implementation

const
  AllButtons = [btPlay..btEject];
  DeviceNames: array[TMPDeviceTypes] of string = ('', 'avivideo', 'cdaudio', 'dat', 'digitalvideo', 'mmmovie', 'other',
    'overlay', 'scanner', 'sequencer', 'vcr', 'videodisc', 'waveaudio');
  FormatNames: array[TMPTimeFormats] of string = ('milliseconds', 'hms', 'msf', 'frames', 'smpte 24', 'smpte 25', 'smpte 30',
    'smpte 30 drop', 'bytes', 'samples', 'tmsf');
  ModeNames: array[TMPModes] of string = ('not ready', 'stopped', 'playing', 'recording', 'seeking', 'paused', 'open');
  ButtonNames: array[TMPBtnType] of string = ('Play', 'Pause', 'Stop', 'Next', 'Previous', 'Step', 'Back', 'Record', 'Eject');
  SNotOpen = 'No MCI device open';
  MciErrorBase = 256;

function ax_media_open(AFile, AType: PAnsiChar; Shared: Integer; Error: PAnsiChar; Size: Integer): Pointer; cdecl; external;
procedure ax_media_close(M: Pointer); cdecl; external;
function ax_media_command(M: Pointer; S: PAnsiChar; Answer: PAnsiChar; Size: Integer): Integer; cdecl; external;
function ax_media_error(M: Pointer): PAnsiChar; cdecl; external;
function ax_media_display(M, C: Pointer): Integer; cdecl; external;

function MPFileNameToDeviceType(const FileName: string): TMPDeviceTypes;
var
  E: string;
begin
  E := LowerCase(ExtractFileExt(FileName));
  if E = '.wav' then
    Result := dtWaveAudio
  else if E = '.avi' then
    Result := dtAVIVideo
  else if (E = '.mid') or (E = '.rmi') then
    Result := dtSequencer
  else if E = '.cda' then
    Result := dtCDAudio
  else
    Result := dtAutoSelect;
end;

constructor TMediaPlayer.Create(AOwner: TComponent);
var
  B: TMPBtnType;
begin
  inherited Create(AOwner);
  FVisible := AllButtons;
  FEnabled := AllButtons;
  FColored := AllButtons;
  FAutoEnable := True;
  FAutoRewind := True;
  FFrames := 1;
  for B := btPlay to btEject do
  begin
    FButtons[B] := TSpeedButton.Create(Self);
    FButtons[B].Parent := Self;
    FButtons[B].Tag := Ord(B);
    FButtons[B].OnClick := Pressed;
    DrawGlyph(B);
  end;
  FTimer := TTimer.Create(Self);
  FTimer.Enabled := False;
  FTimer.Interval := 100;
  FTimer.OnTimer := Tick;
  SetBounds(Left, Top, 253, 30);
  Enable;
end;

destructor TMediaPlayer.Destroy;
begin
  FTimer.Enabled := False;
  if FDevice <> nil then
    ax_media_close(FDevice);
  FDevice := nil;
  inherited Destroy;
end;

procedure TMediaPlayer.Loaded;
begin
  inherited Loaded;
  Lay;
  Enable;
  if FAutoOpen then
    Open;
end;

procedure TMediaPlayer.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FDisplay) then
    SetDisplay(nil);
end;

{ --- the buttons --- }

{ A button's sign, 15 x 15, in its colour or black; what is not drawn shows the button }
procedure TMediaPlayer.DrawGlyph(B: TMPBtnType);
const
  Colours: array[TMPBtnType] of TColor = ($00008000, $00008080, $000000C0, $00800000, $00800000, $00800000, $00800000,
    $000000C0, $00404040);
var
  G: TBitmap;
  C: TCanvas;

  procedure Right(X, W: Integer);
  begin
    C.Polygon([Point(X, 2), Point(X + W, 7), Point(X, 12)]);
  end;

  procedure Left(X, W: Integer);
  begin
    C.Polygon([Point(X + W, 2), Point(X, 7), Point(X + W, 12)]);
  end;

begin
  G := TBitmap.Create;
  try
    G.SetSize(15, 15);
    C := G.Canvas;
    { the colour of the corner at the bottom left is the one that shows through }
    C.Brush.Color := clFuchsia;
    C.FillRect(Rect(0, 0, 15, 15));
    C.Brush.Color := clBlack;
    if B in FColored then
      C.Brush.Color := Colours[B];
    C.Pen.Color := C.Brush.Color;
    case B of
      btPlay: Right(4, 7);
      btPause:
        begin
          C.FillRect(Rect(3, 2, 6, 13));
          C.FillRect(Rect(9, 2, 12, 13));
        end;
      btStop: C.FillRect(Rect(3, 3, 12, 12));
      btNext:
        begin
          Right(1, 5);
          Right(6, 5);
          C.FillRect(Rect(12, 2, 14, 13));
        end;
      btPrev:
        begin
          Left(8, 5);
          Left(3, 5);
          C.FillRect(Rect(1, 2, 3, 13));
        end;
      btStep:
        begin
          C.FillRect(Rect(2, 2, 4, 13));
          Right(6, 6);
        end;
      btBack:
        begin
          Left(2, 6);
          C.FillRect(Rect(11, 2, 13, 13));
        end;
      btRecord: C.Ellipse(3, 3, 12, 12);
      btEject:
        begin
          C.Polygon([Point(7, 2), Point(12, 8), Point(2, 8)]);
          C.FillRect(Rect(2, 10, 13, 12));
        end;
    end;
    FButtons[B].Glyph := G;
  finally
    G.Free;
  end;
end;

{ Those that are seen side by side, over all of it }
procedure TMediaPlayer.Lay;
var
  B: TMPBtnType;
  N, K, X, X2: Integer;
begin
  if FLaying or (FButtons[btEject] = nil) then
    Exit;
  FLaying := True;
  try
    N := 0;
    for B := btPlay to btEject do
      if B in FVisible then
        Inc(N);
    K := 0;
    X := 0;
    for B := btPlay to btEject do
    begin
      FButtons[B].Visible := B in FVisible;
      if not (B in FVisible) then
        Continue;
      Inc(K);
      X2 := Width * K div N;
      FButtons[B].SetBounds(X, 0, X2 - X, Height);
      X := X2;
    end;
  finally
    FLaying := False;
  end;
end;

procedure TMediaPlayer.SetBounds(ALeft, ATop, AWidth, AHeight: Integer);
begin
  inherited SetBounds(ALeft, ATop, AWidth, AHeight);
  Lay;
end;

procedure TMediaPlayer.Resize;
begin
  inherited Resize;
  Lay;
end;

{ By the device's mode, if AutoEnable }
procedure TMediaPlayer.Enable;
var
  B: TMPBtnType;
  Can: TButtonSet;
begin
  if FButtons[btEject] = nil then
    Exit;
  Can := FEnabled;
  if FAutoEnable then
  begin
    Can := [];
    if FDevice <> nil then
      case FMode of
        mpStopped, mpOpen, mpNotReady: Can := [btPlay, btRecord, btNext, btPrev, btStep, btBack, btEject];
        mpPaused: Can := [btPlay, btPause, btStop, btRecord, btNext, btPrev, btStep, btBack, btEject];
        mpPlaying: Can := [btPause, btStop, btNext, btPrev];
        mpRecording: Can := [btPause, btStop];
        mpSeeking: Can := [btStop];
      end;
    if not (mpCanStep in FCaps) then
      Can := Can - [btStep, btBack];
    if not (mpCanRecord in FCaps) then
      Can := Can - [btRecord];
    if not (mpCanEject in FCaps) then
      Can := Can - [btEject];
    Can := Can * FEnabled;
  end;
  for B := btPlay to btEject do
    if FButtons[B].Enabled <> (B in Can) then
      FButtons[B].Enabled := B in Can;
end;

procedure TMediaPlayer.SetVisibleButtons(Value: TButtonSet);
begin
  FVisible := Value;
  Lay;
end;

procedure TMediaPlayer.SetEnabledButtons(Value: TButtonSet);
begin
  FEnabled := Value;
  Enable;
end;

procedure TMediaPlayer.SetColoredButtons(Value: TButtonSet);
var
  B: TMPBtnType;
  Was: TButtonSet;
begin
  Was := FColored;
  FColored := Value;
  for B := btPlay to btEject do
    if (B in Was) <> (B in Value) then
      DrawGlyph(B);
end;

procedure TMediaPlayer.SetAutoEnable(Value: Boolean);
begin
  FAutoEnable := Value;
  Enable;
end;

procedure TMediaPlayer.Click(Button: TMPBtnType; var DoDefault: Boolean);
begin
  if Assigned(FOnClick) then
    FOnClick(Self, Button, DoDefault);
end;

procedure TMediaPlayer.PostClick(Button: TMPBtnType);
begin
  if Assigned(FOnPostClick) then
    FOnPostClick(Self, Button);
end;

procedure TMediaPlayer.Pressed(Sender: TObject);
var
  B: TMPBtnType;
  Go: Boolean;
begin
  B := TMPBtnType((Sender as TSpeedButton).Tag);
  Go := True;
  Click(B, Go);
  if Go then
  begin
    case B of
      btPlay: Play;
      btPause: Pause;
      btStop: Stop;
      btNext: Next;
      btPrev: Previous;
      btStep: Step;
      btBack: Back;
      btRecord: StartRecording;
      btEject: Eject;
    end;
    PostClick(B);
  end;
end;

{ --- the device --- }

function TMediaPlayer.Command(const S: string; var Answer: string): Boolean;
var
  A: array[0..255] of AnsiChar;
begin
  Result := ax_media_command(FDevice, PAnsiChar(AnsiString(S)), @A[0], SizeOf(A)) <> 0;
  if Result then
  begin
    Answer := A;
    FError := 0;
    FErrorMessage := '';
  end
  else
  begin
    FError := MciErrorBase;
    FErrorMessage := ax_media_error(FDevice);
  end;
end;

procedure TMediaPlayer.Need;
begin
  if FDevice = nil then
  begin
    FError := MciErrorBase;
    FErrorMessage := SNotOpen;
    raise EMCIDeviceError.Create(SNotOpen);
  end;
end;

procedure TMediaPlayer.Tell(const S: string);
begin
  Ask(S);
end;

function TMediaPlayer.Ask(const S: string): string;
begin
  Need;
  if not Command(S, Result) then
    raise EMCIDeviceError.Create(FErrorMessage);
end;

function TMediaPlayer.AskNumber(const S: string): Longint;
begin
  Result := StrToIntDef(Trim(Ask(S)), 0);
end;

procedure TMediaPlayer.Open;
var
  Error: array[0..255] of AnsiChar;
  A: string;
begin
  Close;
  FCaps := [];
  Error[0] := #0;
  if (FDeviceType = dtAutoSelect) and (FFileName = '') then
  begin
    FError := MciErrorBase;
    FErrorMessage := 'The FileName and the DeviceType are not set';
    raise EMCIDeviceError.Create(FErrorMessage);
  end;
  FDevice := ax_media_open(PAnsiChar(AnsiString(FFileName)), PAnsiChar(AnsiString(DeviceNames[FDeviceType])), Ord(FShareable),
    @Error[0], SizeOf(Error));
  if FDevice = nil then
  begin
    FError := MciErrorBase;
    FErrorMessage := Error;
    Enable;
    raise EMCIDeviceError.Create(FErrorMessage);
  end;
  if Command('capability can play', A) and (A = 'true') then
    Include(FCaps, mpCanPlay);
  if Command('capability can record', A) and (A = 'true') then
    Include(FCaps, mpCanRecord);
  if Command('capability can eject', A) and (A = 'true') then
    Include(FCaps, mpCanEject);
  if Command('capability has video', A) and (A = 'true') then
  begin
    FCaps := FCaps + [mpUsesWindow, mpCanStep];
    if FDisplay <> nil then
      ax_media_display(FDevice, FDisplay.Handle);
  end;
  FError := 0;
  FErrorMessage := '';
  FTimeFormat := tfMilliseconds;
  FFromSet := False;
  FToSet := False;
  FMode := GetMode;
  FTimer.Enabled := True;
  Enable;
end;

procedure TMediaPlayer.Close;
begin
  FTimer.Enabled := False;
  if FDevice = nil then
    Exit;
  Ends(nvAborted);
  ax_media_close(FDevice);
  FDevice := nil;
  FMode := mpNotReady;
  FCaps := [];
  Enable;
end;

{ A method is done, or has begun what goes on: Notify and Wait were for it alone }
procedure TMediaPlayer.Did(NewMode: TMPModes);
var
  Tells: Boolean;
begin
  { (a file of no length at all, or Wait: it is over already) }
  if NewMode in [mpPlaying, mpRecording] then
    NewMode := GetMode;
  Tells := FNotifySet and FNotify;
  FNotifySet := False;
  FWaitSet := False;
  FMode := NewMode;
  Enable;
  if NewMode in [mpPlaying, mpRecording] then
    FWaits := Tells
  else if Tells then
  begin
    FWaits := False;
    FNotifyValue := nvSuccessful;
    DoNotify;
  end;
end;

{ What OnNotify was to tell of is over }
procedure TMediaPlayer.Ends(Value: TMPNotifyValues);
begin
  if not FWaits then
    Exit;
  FWaits := False;
  FNotifyValue := Value;
  DoNotify;
end;

procedure TMediaPlayer.DoNotify;
begin
  if Assigned(FOnNotify) then
    FOnNotify(Self);
end;

{ Ten times a second while it is open: has it come to the end?  The picture stays with its control }
procedure TMediaPlayer.Tick(Sender: TObject);
var
  M: TMPModes;
begin
  if FDevice = nil then
    Exit;
  if (FDisplay <> nil) and (mpUsesWindow in FCaps) then
    ax_media_display(FDevice, FDisplay.Handle);
  M := GetMode;
  if M = FMode then
    Exit;
  FMode := M;
  Enable;
  if not (M in [mpPlaying, mpRecording, mpSeeking, mpPaused]) then
    Ends(nvSuccessful);
end;

function TMediaPlayer.GetMode: TMPModes;
var
  A, Kept: string;
  E: Longint;
begin
  Result := mpNotReady;
  if FDevice = nil then
    Exit;
  E := FError;
  Kept := FErrorMessage;
  if Command('status mode', A) then
    for Result := High(TMPModes) downto Low(TMPModes) do
      if ModeNames[Result] = A then
        Break;
  FError := E;
  FErrorMessage := Kept;
end;

procedure TMediaPlayer.Play;
var
  S: string;
begin
  Need;
  Ends(nvSuperseded);
  if FAutoRewind and not FFromSet and not FToSet and (GetMode in [mpStopped, mpOpen]) and not (FDeviceType in [dtCDAudio]) and
    (Position >= Length) then
    Tell('seek to start');
  S := 'play';
  if FFromSet then
    S := S + ' from ' + IntToStr(FFrom);
  if FToSet then
    S := S + ' to ' + IntToStr(FTo);
  if FWaitSet and FWait then
    S := S + ' wait';
  FFromSet := False;
  FToSet := False;
  Tell(S);
  Did(mpPlaying);
end;

procedure TMediaPlayer.Stop;
begin
  Tell('stop');
  FMode := mpStopped;
  Ends(nvAborted);
  Did(mpStopped);
end;

procedure TMediaPlayer.Pause;
begin
  Need;
  case GetMode of
    mpPlaying, mpRecording: PauseOnly;
    mpPaused: Resume;
  end;
end;

procedure TMediaPlayer.PauseOnly;
begin
  Tell('pause');
  FMode := mpPaused;
  Enable;
end;

procedure TMediaPlayer.Resume;
begin
  { a device that cannot goes on by playing from here }
  Need;
  if GetMode <> mpPaused then
    Exit;
  try
    Tell('resume');
  except
    on EMCIDeviceError do
      Tell('play');
  end;
  FMode := GetMode;
  Enable;
end;

procedure TMediaPlayer.Rewind;
begin
  Tell('seek to start');
  FMode := mpStopped;
  Ends(nvAborted);
  Did(mpStopped);
end;

procedure TMediaPlayer.Next;
var
  I, N, P: Integer;
  Plays: Boolean;
begin
  Need;
  Plays := GetMode = mpPlaying;
  N := Tracks;
  P := Position;
  for I := 2 to N do
    if TrackPosition[I] > P then
    begin
      SetPosition(TrackPosition[I]);
      if Plays then
        Tell('play');
      Did(GetMode);
      Exit;
    end;
  Tell('seek to end');
  FMode := mpStopped;
  Ends(nvAborted);
  Did(mpStopped);
end;

procedure TMediaPlayer.Previous;
var
  I, N, P: Integer;
  Plays: Boolean;
begin
  Need;
  Plays := GetMode = mpPlaying;
  N := Tracks;
  P := Position;
  { the beginning of this one, or when it has hardly begun, of the one before }
  for I := N downto 2 do
    if TrackPosition[I] + 1000 < P then
    begin
      SetPosition(TrackPosition[I]);
      if Plays then
        Tell('play');
      Did(GetMode);
      Exit;
    end;
  Tell('seek to start');
  FMode := mpStopped;
  Ends(nvAborted);
  Did(mpStopped);
end;

procedure TMediaPlayer.Step;
begin
  Need;
  Tell('step by ' + IntToStr(FFrames));
  Did(GetMode);
end;

procedure TMediaPlayer.Back;
begin
  Need;
  Tell('step by ' + IntToStr(-FFrames));
  Did(GetMode);
end;

procedure TMediaPlayer.StartRecording;
var
  S: string;
begin
  Need;
  Ends(nvSuperseded);
  S := 'record';
  if FFromSet then
    S := S + ' from ' + IntToStr(FFrom);
  if FToSet then
    S := S + ' to ' + IntToStr(FTo);
  FFromSet := False;
  FToSet := False;
  Tell(S);
  Did(mpRecording);
end;

procedure TMediaPlayer.Save;
begin
  Need;
  if FFileName = '' then
    Exit;
  Tell('save "' + FFileName + '"');
  Did(GetMode);
end;

procedure TMediaPlayer.Eject;
begin
  Need;
  Tell('set door open');
  Did(GetMode);
end;

function TMediaPlayer.GetPosition: Longint;
begin
  Result := AskNumber('status position');
end;

procedure TMediaPlayer.SetPosition(Value: Longint);
begin
  Tell('seek to ' + IntToStr(Value));
  FMode := GetMode;
  Ends(nvAborted);
  Enable;
end;

function TMediaPlayer.GetLength: Longint;
begin
  Result := AskNumber('status length');
end;

function TMediaPlayer.GetStart: Longint;
begin
  Result := AskNumber('status start position');
end;

function TMediaPlayer.GetTracks: Longint;
begin
  Result := AskNumber('status number of tracks');
end;

function TMediaPlayer.GetTrackLength(Track: Integer): Longint;
begin
  Result := AskNumber('status length track ' + IntToStr(Track));
end;

function TMediaPlayer.GetTrackPosition(Track: Integer): Longint;
begin
  Result := AskNumber('status position track ' + IntToStr(Track));
end;

procedure TMediaPlayer.SetTimeFormat(Value: TMPTimeFormats);
begin
  Tell('set time format ' + FormatNames[Value]);
  FTimeFormat := Value;
end;

procedure TMediaPlayer.SetDisplay(Value: TWinControl);
begin
  if FDisplay <> nil then
    FDisplay.RemoveFreeNotification(Self);
  FDisplay := Value;
  if FDisplay <> nil then
    FDisplay.FreeNotification(Self);
  if (FDevice = nil) or not (mpUsesWindow in FCaps) then
    Exit;
  if FDisplay <> nil then
    ax_media_display(FDevice, FDisplay.Handle)
  else
    ax_media_display(FDevice, nil);
end;

procedure TMediaPlayer.SetFileName(const Value: string);
begin
  FFileName := Value;
end;

procedure TMediaPlayer.SetNotify(Value: Boolean);
begin
  FNotify := Value;
  FNotifySet := True;
end;

procedure TMediaPlayer.SetWait(Value: Boolean);
begin
  FWait := Value;
  FWaitSet := True;
end;

procedure TMediaPlayer.SetStartPos(Value: Longint);
begin
  FFrom := Value;
  FFromSet := True;
end;

procedure TMediaPlayer.SetEndPos(Value: Longint);
begin
  FTo := Value;
  FToSet := True;
end;

end.
