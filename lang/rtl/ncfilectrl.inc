{ ncfilectrl.inc - FileCtrl's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TDriveComboBox (VB6's DriveListBox, .nform drivelist): The drives, to choose one }
  TCustomDriveComboBox = class(TWinControl)
  private
    function GetDrive: string;
    procedure SetDrive(const Value: string);
    function GetItemIndex: Integer;
    procedure SetItemIndex(Value: Integer);
  public
    class function NCWord: string; override;
    property Drive: string read GetDrive write SetDrive;
    property ItemIndex: Integer read GetItemIndex write SetItemIndex;
    procedure Refresh;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TDriveComboBox}
  TDriveComboBox = class(TCustomDriveComboBox)
  end;
{$ENDIF}

  { TDirectoryListBox (VB6's DirListBox, .nform dirlist): The folders down to one, and its folders }
  TCustomDirectoryListBox = class(TWinControl)
  private
    function GetDirectory: string;
    procedure SetDirectory(const Value: string);
    function GetItemIndex: Integer;
    procedure SetItemIndex(Value: Integer);
  public
    class function NCWord: string; override;
    property Directory: string read GetDirectory write SetDirectory;
    property ItemIndex: Integer read GetItemIndex write SetItemIndex;
    procedure Refresh;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TDirectoryListBox}
  TDirectoryListBox = class(TCustomDirectoryListBox)
  end;
{$ENDIF}

  { TFileListBox (VB6's FileListBox, .nform filelist): A folder's files }
  TCustomFileListBox = class(TWinControl)
  private
    function GetMask: string;
    procedure SetMask(const Value: string);
    function GetDirectory: string;
    procedure SetDirectory(const Value: string);
    function GetFileName: string;
    procedure SetFileName(const Value: string);
    function GetItemIndex: Integer;
    procedure SetItemIndex(Value: Integer);
  public
    class function NCWord: string; override;
    property Mask: string read GetMask write SetMask;
    property Directory: string read GetDirectory write SetDirectory;
    property FileName: string read GetFileName write SetFileName;
    property ItemIndex: Integer read GetItemIndex write SetItemIndex;
    procedure Refresh;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnDblClick: TNotifyEvent read FOnDblClick write FOnDblClick;
    property OnPathChange: TNotifyEvent read FOnPathChange write FOnPathChange;
    property OnPatternChange: TNotifyEvent read FOnPatternChange write FOnPatternChange;
  end;

{$IFNDEF NC_OWN_TFileListBox}
  TFileListBox = class(TCustomFileListBox)
  end;
{$ENDIF}

