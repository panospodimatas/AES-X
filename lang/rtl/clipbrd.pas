unit Clipbrd;
{ gxPascal's Clipbrd (AES Everywhere A6c): TClipboard and Clipboard, the system's
  clipboard -- its text (AsText), whether it holds a format (HasFormat: CF_TEXT,
  CF_BITMAP), a picture copied in (Clipboard.Assign(Bitmap or Picture)) or pasted
  out (Bitmap.Assign(Clipboard)), and Clear. Pictures keep their transparency. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Graphics;

const
  CF_TEXT = 1;
  CF_BITMAP = 2;
  CF_DIB = 8;
  CF_UNICODETEXT = 13;
  CF_DIBV5 = 17;
  CF_PICTURE = 2;

type
  TClipboard = class(TPersistent)
  private
    function GetAsText: string;
    procedure SetAsText(const Value: string);
  protected
    procedure AssignTo(Dest: TPersistent); override;
  public
    procedure Assign(Source: TPersistent); override;
    procedure Clear;
    function HasFormat(Format: Word): Boolean;
    property AsText: string read GetAsText write SetAsText;
  end;

function Clipboard: TClipboard;

implementation

function gx_clip_gettext: string; external;
procedure gx_clip_settext(const Text: string); external;
function npc_clip_has(Formats: Integer): Integer; external;
function npc_clip_get(C: Pointer): Integer; external;
procedure npc_clip_set(C: Pointer); external;
procedure npc_clip_clear; external;

var
  FClipboard: TClipboard;

function Clipboard: TClipboard;
begin
  if FClipboard = nil then
    FClipboard := TClipboard.Create;
  Result := FClipboard;
end;

function TClipboard.GetAsText: string;
begin
  Result := gx_clip_gettext;
end;

procedure TClipboard.SetAsText(const Value: string);
begin
  gx_clip_settext(Value);
end;

procedure TClipboard.Clear;
begin
  npc_clip_clear;
end;

function TClipboard.HasFormat(Format: Word): Boolean;
begin
  case Format of
    CF_TEXT, CF_UNICODETEXT: Result := npc_clip_has(1) <> 0;
    CF_BITMAP, CF_DIB, CF_DIBV5: Result := npc_clip_has(2) <> 0;
  else
    Result := False;
  end;
end;

{ a bitmap's or a picture's onto the clipboard }
procedure TClipboard.Assign(Source: TPersistent);
begin
  if Source is TBitmap then
    npc_clip_set(TBitmap(Source).Canvas.Handle)
  else if Source is TPicture then
    npc_clip_set(TPicture(Source).Bitmap.Canvas.Handle)
  else
    inherited Assign(Source);
end;

{ the clipboard's picture into a bitmap or a picture (Bitmap.Assign(Clipboard)) }
procedure TClipboard.AssignTo(Dest: TPersistent);
var
  B: TBitmap;
begin
  if (Dest is TBitmap) or (Dest is TPicture) then
  begin
    B := TBitmap.Create;
    try
      if npc_clip_get(B.Canvas.Handle) = 0 then
        raise EConvertError.Create('The clipboard holds no picture');
      if Dest is TBitmap then
        TBitmap(Dest).Assign(B)
      else
        TPicture(Dest).Bitmap.Assign(B);
    finally
      B.Free;
    end;
  end
  else
    inherited AssignTo(Dest);
end;

finalization
  FClipboard.Free;
end.
