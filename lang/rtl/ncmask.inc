{ ncmask.inc - Mask's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TMaskEdit (VB6's MaskEdBox, .nform maskedit): An edit that takes only what its mask lets in (EditMask: 0 digit, L letter, A either, C any; lower case: may be left out) }
  TCustomMaskEdit = class(TWinControl)
  private
    function GetText: string;
    procedure SetText(const Value: string);
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
    function GetEditMask: string;
    procedure SetEditMask(const Value: string);
    function GetClipText: string;
    function GetIsComplete: Boolean;
  public
    class function NCWord: string; override;
    property Text: string read GetText write SetText;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly;
    property EditMask: string read GetEditMask write SetEditMask;
    property ClipText: string read GetClipText;
    property IsComplete: Boolean read GetIsComplete;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TMaskEdit}
  TMaskEdit = class(TCustomMaskEdit)
  end;
{$ENDIF}

