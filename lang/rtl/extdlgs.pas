unit ExtDlgs;
{ gxPascal's ExtDlgs: the system's dialogs to open and to save a picture, with Delphi's
  names. On Windows the dialog shows the picture chosen, and its size; the other systems'
  dialogs are as they are for any file. The Filter is of the pictures Graphics reads
  (and writes, to save), unless the program sets its own. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Controls, Dialogs;

type
  TOpenPictureDialog = class(TOpenDialog)
  public
    procedure NPAttach(ABind: Pointer); override;
  end;

  TSavePictureDialog = class(TSaveDialog)
  public
    procedure NPAttach(ABind: Pointer); override;
  end;

const
  SPicturesToOpen = 'All pictures|*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.ico|PNG (*.png)|*.png|JPEG (*.jpg)|*.jpg;*.jpeg|' +
    'Bitmaps (*.bmp)|*.bmp|GIF (*.gif)|*.gif|Icons (*.ico)|*.ico';
  SPicturesToSave = 'PNG (*.png)|*.png|Bitmaps (*.bmp)|*.bmp';

implementation

procedure ax_set_options(Dialog: Pointer; Options: Integer); cdecl; external;

const
  { aesxcl.h's AX_OF }
  ofOverwrite = $0001;
  ofFileThere = $0002;
  ofPathThere = $0004;
  ofPreview = $0100;

procedure TOpenPictureDialog.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  ax_set_options(npg_bind_control(ABind), ofFileThere or ofPathThere or ofPreview);
  if Filter = '' then
    Filter := SPicturesToOpen;
end;

procedure TSavePictureDialog.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  ax_set_options(npg_bind_control(ABind), ofOverwrite or ofPathThere or ofPreview);
  if Filter = '' then
    Filter := SPicturesToSave;
end;

end.
