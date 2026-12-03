{ nccontrols.inc - Controls's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TImageList (VB6's ImageList, .nform imagelist): Pictures by index }
  TCustomImageList = class(TNCComponent)
  private
    function GetCount: Integer;
    function GetFileNames(AIndex: Integer): string;
  public
    class function NCWord: string; override;
    property Count: Integer read GetCount;
    property FileNames[AIndex: Integer]: string read GetFileNames;
    function Add(const AFileName: string): Integer;
    procedure Delete(AIndex: Integer);
    procedure Clear;
  end;

{$IFNDEF NC_OWN_TImageList}
  TImageList = class(TCustomImageList)
  end;
{$ENDIF}

