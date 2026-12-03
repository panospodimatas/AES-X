{ ncdialogs.inc - Dialogs's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TOpenDialog (VB6's OpenDialog, .nform opendialog): The system's dialog to choose a file to open }
  TCustomOpenDialog = class(TNCComponent)
  private
    function GetTitle: string;
    procedure SetTitle(const Value: string);
    function GetFilter: string;
    procedure SetFilter(const Value: string);
    function GetFilterIndex: Integer;
    procedure SetFilterIndex(Value: Integer);
    function GetInitialDir: string;
    procedure SetInitialDir(const Value: string);
    function GetDefaultExt: string;
    procedure SetDefaultExt(const Value: string);
    function GetFileName: string;
    procedure SetFileName(const Value: string);
    function GetFileTitle: string;
  public
    class function NCWord: string; override;
    property Title: string read GetTitle write SetTitle;
    property Filter: string read GetFilter write SetFilter;
    property FilterIndex: Integer read GetFilterIndex write SetFilterIndex;
    property InitialDir: string read GetInitialDir write SetInitialDir;
    property DefaultExt: string read GetDefaultExt write SetDefaultExt;
    property FileName: string read GetFileName write SetFileName;
    property FileTitle: string read GetFileTitle;
    function Execute: Boolean;
  end;

{$IFNDEF NC_OWN_TOpenDialog}
  TOpenDialog = class(TCustomOpenDialog)
  end;
{$ENDIF}

  { TSaveDialog (VB6's SaveDialog, .nform savedialog): The system's dialog to choose where to save a file }
  TCustomSaveDialog = class(TNCComponent)
  private
    function GetTitle: string;
    procedure SetTitle(const Value: string);
    function GetFilter: string;
    procedure SetFilter(const Value: string);
    function GetFilterIndex: Integer;
    procedure SetFilterIndex(Value: Integer);
    function GetInitialDir: string;
    procedure SetInitialDir(const Value: string);
    function GetDefaultExt: string;
    procedure SetDefaultExt(const Value: string);
    function GetFileName: string;
    procedure SetFileName(const Value: string);
    function GetFileTitle: string;
  public
    class function NCWord: string; override;
    property Title: string read GetTitle write SetTitle;
    property Filter: string read GetFilter write SetFilter;
    property FilterIndex: Integer read GetFilterIndex write SetFilterIndex;
    property InitialDir: string read GetInitialDir write SetInitialDir;
    property DefaultExt: string read GetDefaultExt write SetDefaultExt;
    property FileName: string read GetFileName write SetFileName;
    property FileTitle: string read GetFileTitle;
    function Execute: Boolean;
  end;

{$IFNDEF NC_OWN_TSaveDialog}
  TSaveDialog = class(TCustomSaveDialog)
  end;
{$ENDIF}

  { TSelectDirectoryDialog (VB6's FolderDialog, .nform folderdialog): The system's dialog to choose a folder }
  TCustomSelectDirectoryDialog = class(TNCComponent)
  private
    function GetTitle: string;
    procedure SetTitle(const Value: string);
    function GetInitialDir: string;
    procedure SetInitialDir(const Value: string);
    function GetFileName: string;
    procedure SetFileName(const Value: string);
  public
    class function NCWord: string; override;
    property Title: string read GetTitle write SetTitle;
    property InitialDir: string read GetInitialDir write SetInitialDir;
    property FileName: string read GetFileName write SetFileName;
    function Execute: Boolean;
  end;

{$IFNDEF NC_OWN_TSelectDirectoryDialog}
  TSelectDirectoryDialog = class(TCustomSelectDirectoryDialog)
  end;
{$ENDIF}

  { TColorDialog (VB6's ColorDialog, .nform colordialog): The system's dialog to choose a colour }
  TCustomColorDialog = class(TNCComponent)
  private
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
  public
    class function NCWord: string; override;
    property Color: TColor read GetColor write SetColor;
    function Execute: Boolean;
  end;

{$IFNDEF NC_OWN_TColorDialog}
  TColorDialog = class(TCustomColorDialog)
  end;
{$ENDIF}

  { TFontDialog's Font }
  TCustomFontDialogFont = class(TNCSub)
  private
    function GetName: string;
    procedure SetName(const Value: string);
    function GetSize: Integer;
    procedure SetSize(Value: Integer);
    function GetBold: Boolean;
    procedure SetBold(Value: Boolean);
    function GetItalic: Boolean;
    procedure SetItalic(Value: Boolean);
    function GetUnderline: Boolean;
    procedure SetUnderline(Value: Boolean);
    function GetStrikeOut: Boolean;
    procedure SetStrikeOut(Value: Boolean);
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
  public
    property Name: string read GetName write SetName;
    property Size: Integer read GetSize write SetSize;
    property Bold: Boolean read GetBold write SetBold;
    property Italic: Boolean read GetItalic write SetItalic;
    property Underline: Boolean read GetUnderline write SetUnderline;
    property StrikeOut: Boolean read GetStrikeOut write SetStrikeOut;
    property Color: TColor read GetColor write SetColor;
  end;

  { TFontDialog (VB6's FontDialog, .nform fontdialog): The system's dialog to choose a font }
  TCustomFontDialog = class(TNCComponent)
  private
    FNCFont: TCustomFontDialogFont;
    function GetFont: TCustomFontDialogFont;
  public
    class function NCWord: string; override;
    destructor Destroy; override;
    function Execute: Boolean;
    property Font: TCustomFontDialogFont read GetFont;
  end;

{$IFNDEF NC_OWN_TFontDialog}
  TFontDialog = class(TCustomFontDialog)
  end;
{$ENDIF}

  { TFindDialog (VB6's FindDialog, .nform finddialog): Asks what to find; OnFind as the user asks for the next one }
  TCustomFindDialog = class(TNCComponent)
  private
    function GetFindText: string;
    procedure SetFindText(const Value: string);
    function GetMatchCase: Boolean;
    procedure SetMatchCase(Value: Boolean);
    function GetWholeWord: Boolean;
    procedure SetWholeWord(Value: Boolean);
    function GetUp: Boolean;
    procedure SetUp(Value: Boolean);
  public
    class function NCWord: string; override;
    property FindText: string read GetFindText write SetFindText;
    property MatchCase: Boolean read GetMatchCase write SetMatchCase;
    property WholeWord: Boolean read GetWholeWord write SetWholeWord;
    property Up: Boolean read GetUp write SetUp;
    function Execute: Boolean;
    procedure CloseDialog;
    property OnFind: TNotifyEvent read FOnFind write FOnFind;
  end;

{$IFNDEF NC_OWN_TFindDialog}
  TFindDialog = class(TCustomFindDialog)
  end;
{$ENDIF}

  { TReplaceDialog (VB6's ReplaceDialog, .nform replacedialog): Asks what to find and what to put instead; OnFind, OnReplace }
  TCustomReplaceDialog = class(TNCComponent)
  private
    function GetFindText: string;
    procedure SetFindText(const Value: string);
    function GetMatchCase: Boolean;
    procedure SetMatchCase(Value: Boolean);
    function GetWholeWord: Boolean;
    procedure SetWholeWord(Value: Boolean);
    function GetUp: Boolean;
    procedure SetUp(Value: Boolean);
    function GetReplaceText: string;
    procedure SetReplaceText(const Value: string);
    function GetReplaceAll: Boolean;
  public
    class function NCWord: string; override;
    property FindText: string read GetFindText write SetFindText;
    property MatchCase: Boolean read GetMatchCase write SetMatchCase;
    property WholeWord: Boolean read GetWholeWord write SetWholeWord;
    property Up: Boolean read GetUp write SetUp;
    function Execute: Boolean;
    procedure CloseDialog;
    property ReplaceText: string read GetReplaceText write SetReplaceText;
    property ReplaceAll: Boolean read GetReplaceAll;
    property OnFind: TNotifyEvent read FOnFind write FOnFind;
    property OnReplace: TNotifyEvent read FOnReplace write FOnReplace;
  end;

{$IFNDEF NC_OWN_TReplaceDialog}
  TReplaceDialog = class(TCustomReplaceDialog)
  end;
{$ENDIF}

