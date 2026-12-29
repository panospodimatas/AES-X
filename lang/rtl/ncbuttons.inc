{ ncbuttons.inc - Buttons's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TBitBtn (VB6's BitButton, .nform bitbtn): A push button with a picture beside its caption }
  TCustomBitBtn = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TBitBtn}
  TBitBtn = class(TCustomBitBtn)
  end;
{$ENDIF}

  { TSpeedButton (VB6's SpeedButton, .nform speedbutton): A flat button with a picture, as tool bars have }
  TCustomSpeedButton = class(TGraphicControl)
  private
  public
    class function NCWord: string; override;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TSpeedButton}
  TSpeedButton = class(TCustomSpeedButton)
  end;
{$ENDIF}

