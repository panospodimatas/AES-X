unit Mask;
{ gxPascal's Mask: TMaskEdit: an edit that takes only what its mask lets in; the components' classes (ncmask.inc, ncompgen's from the
  descriptors in src/ncomp/ncdesc.c) }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Graphics, Controls;

{$DEFINE NC_OWN_TMaskEdit}
{$I ncmask.inc}

type
  TMaskEdit = class(TCustomMaskEdit)
  private
    function GetEditText: string;
    procedure SetEditText(const Value: string);
  public
    { what is seen, the mask's own characters and all, as Text is }
    property EditText: string read GetEditText write SetEditText;
    property MaxLength: Integer index nmMaxLength read NPInt;
  end;

implementation

{$I ncmask_imp.inc}

{ TMaskEdit }

function TMaskEdit.GetEditText: string;
begin
  Result := Text;
end;

procedure TMaskEdit.SetEditText(const Value: string);
begin
  Text := Value;
end;

end.
