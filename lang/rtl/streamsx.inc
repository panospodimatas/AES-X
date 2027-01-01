{ Classes' readers and writers (Delphi's): a text read line by line, written with Write and WriteLine, in an encoding;
  numbers and strings in binary, a PC's order of bytes on every machine.  gxPascal's strings are UTF-8: a Char here is
  a byte of it, so Read and Peek give bytes.  From Delphi's documentation. }

type
  TTextReader = class
  public
    procedure Close; virtual; abstract;
    { the next character, -1 no more; Read takes it }
    function Peek: Integer; virtual; abstract;
    function Read: Integer; overload; virtual; abstract;
    { as many as there are, up to Count, from Buffer[Index] on }
    function Read(var Buffer: TCharArray; Index, Count: Integer): Integer; overload; virtual; abstract;
    function ReadBlock(var Buffer: TCharArray; Index, Count: Integer): Integer; virtual;
    { to the line's end (CR, LF or both, not in the result) }
    function ReadLine: string; virtual; abstract;
    function ReadToEnd: string; virtual; abstract;
    procedure Rewind; virtual; abstract;
  end;

  TTextWriter = class
  public
    procedure Close; virtual; abstract;
    procedure Flush; virtual; abstract;
    procedure Write(Value: Boolean); overload; virtual;
    procedure Write(Value: Char); overload; virtual;
    procedure Write(const Value: TCharArray); overload; virtual;
    procedure Write(Value: Double); overload; virtual;
    procedure Write(Value: Integer); overload; virtual;
    procedure Write(Value: Int64); overload; virtual;
    procedure Write(Value: Cardinal); overload; virtual;
    procedure Write(Value: UInt64); overload; virtual;
    procedure Write(Value: TObject); overload; virtual;
    procedure Write(const Value: string); overload; virtual; abstract;
    procedure Write(const AFormat: string; const Args: array of const); overload;
    procedure Write(const Value: TCharArray; Index, Count: Integer); overload;
    procedure WriteLine; overload; virtual; abstract;
    procedure WriteLine(Value: Boolean); overload;
    procedure WriteLine(Value: Char); overload;
    procedure WriteLine(const Value: TCharArray); overload;
    procedure WriteLine(Value: Double); overload;
    procedure WriteLine(Value: Integer); overload;
    procedure WriteLine(Value: Int64); overload;
    procedure WriteLine(Value: Cardinal); overload;
    procedure WriteLine(Value: UInt64); overload;
    procedure WriteLine(Value: TObject); overload;
    procedure WriteLine(const Value: string); overload;
    procedure WriteLine(const AFormat: string; const Args: array of const); overload;
    procedure WriteLine(const Value: TCharArray; Index, Count: Integer); overload;
  end;

  TStringReader = class(TTextReader)
  private
    FText: string;
    FAt: Integer;
  public
    constructor Create(const S: string);
    procedure Close; override;
    function Peek: Integer; override;
    function Read: Integer; overload; override;
    function Read(var Buffer: TCharArray; Index, Count: Integer): Integer; overload; override;
    function ReadLine: string; override;
    function ReadToEnd: string; override;
    procedure Rewind; override;
  end;

  { ToString is what was written }
  TStringWriter = class(TTextWriter)
  private
    FBuilder: TStringBuilder;
    FOwns: Boolean;
  public
    constructor Create; overload;
    { to the end of Builder, which stays the caller's }
    constructor Create(Builder: TStringBuilder); overload;
    destructor Destroy; override;
    procedure Close; override;
    procedure Flush; override;
    procedure Write(const Value: string); overload; override;
    procedure WriteLine; overload; override;
    function ToString: string; override;
  end;

  { the encoding: a byte order mark's at the start (DetectBOM), else the one given, else UTF-8 }
  TStreamReader = class(TTextReader)
  private
    FStream: TStream;
    FOwns: Boolean;
    FEncoding, FGiven: TEncoding;
    FDetect, FStarted, FEnded: Boolean;
    FBufferSize: Integer;
    FStart: Int64;
    FRest: TBytes;
    FText: string;
    FAt: Integer;
    procedure Start(AStream: TStream; AEncoding: TEncoding; ADetect: Boolean; ASize: Integer);
    function Fill: Boolean;
    function GetEndOfStream: Boolean;
  public
    constructor Create(Stream: TStream); overload;
    constructor Create(Stream: TStream; DetectBOM: Boolean); overload;
    constructor Create(Stream: TStream; Encoding: TEncoding; DetectBOM: Boolean = False; BufferSize: Integer = 4096); overload;
    constructor Create(const Filename: string); overload;
    constructor Create(const Filename: string; DetectBOM: Boolean); overload;
    constructor Create(const Filename: string; Encoding: TEncoding; DetectBOM: Boolean = False; BufferSize: Integer = 4096); overload;
    destructor Destroy; override;
    procedure Close; override;
    { what is read ahead forgotten: BaseStream was moved }
    procedure DiscardBufferedData;
    { BaseStream freed with the reader }
    procedure OwnStream;
    function Peek: Integer; override;
    function Read: Integer; overload; override;
    function Read(var Buffer: TCharArray; Index, Count: Integer): Integer; overload; override;
    function ReadLine: string; override;
    function ReadToEnd: string; override;
    procedure Rewind; override;
    property BaseStream: TStream read FStream;
    property CurrentEncoding: TEncoding read FEncoding;
    property EndOfStream: Boolean read GetEndOfStream;
  end;

  { with an Encoding given and nothing in the stream yet, its byte order mark first (UTF-8's too, as Delphi's) }
  TStreamWriter = class(TTextWriter)
  private
    FStream: TStream;
    FOwns, FKeep: Boolean;
    FEncoding: TEncoding;
    FNewLine, FText: string;
    FBufferSize, FLen: Integer;
    procedure Start(AStream: TStream; AEncoding: TEncoding; ASize: Integer);
    procedure Put(const S: string);
    function GetAutoFlush: Boolean;
    procedure SetAutoFlush(Value: Boolean);
  public
    constructor Create(Stream: TStream); overload;
    constructor Create(Stream: TStream; Encoding: TEncoding; BufferSize: Integer = 4096); overload;
    constructor Create(const Filename: string; Append: Boolean = False); overload;
    constructor Create(const Filename: string; Append: Boolean; Encoding: TEncoding; BufferSize: Integer = 4096); overload;
    destructor Destroy; override;
    procedure Close; override;
    procedure Flush; override;
    procedure OwnStream;
    procedure Write(const Value: string); overload; override;
    procedure WriteLine; overload; override;
    { each Write in the stream at once (at first so) }
    property AutoFlush: Boolean read GetAutoFlush write SetAutoFlush;
    property NewLine: string read FNewLine write FNewLine;
    property Encoding: TEncoding read FEncoding;
    property BaseStream: TStream read FStream;
  end;

  TBinaryReader = class
  private
    FStream: TStream;
    FEncoding: TEncoding;
    FOwns: Boolean;
    function Take(out Ch: string): Boolean;
    function GetLength7: Integer;
  public
    constructor Create(Stream: TStream; AEncoding: TEncoding = nil; AOwnsStream: Boolean = False); overload;
    constructor Create(const Filename: string; Encoding: TEncoding = nil); overload;
    destructor Destroy; override;
    procedure Close; virtual;
    { the next byte of text, -1 no more }
    function PeekChar: Integer; virtual;
    function Read: Integer; overload; virtual;
    function Read(var Buffer: TCharArray; Index, Count: Integer): Integer; overload; virtual;
    function Read(const Buffer: TBytes; Index, Count: Integer): Integer; overload; virtual;
    function ReadBoolean: Boolean; virtual;
    function ReadByte: Byte; virtual;
    { Count bytes, fewer at the end }
    function ReadBytes(Count: Integer): TBytes; virtual;
    function ReadChar: Char; virtual;
    function ReadChars(Count: Integer): TCharArray; virtual;
    function ReadDouble: Double; virtual;
    function ReadSingle: Single; virtual;
    function ReadSByte: ShortInt; inline;
    function ReadShortInt: ShortInt; virtual;
    function ReadSmallInt: SmallInt; virtual;
    function ReadInt16: SmallInt; inline;
    function ReadInteger: Integer; virtual;
    function ReadInt32: Integer; inline;
    function ReadInt64: Int64; virtual;
    function ReadWord: Word; virtual;
    function ReadUInt16: Word; inline;
    function ReadCardinal: Cardinal; virtual;
    function ReadUInt32: Cardinal; inline;
    function ReadUInt64: UInt64; virtual;
    { its length in bytes (seven bits a byte), then its text }
    function ReadString: string; virtual;
    property BaseStream: TStream read FStream;
  end;

  TBinaryWriter = class
  private
    FStream: TStream;
    FEncoding: TEncoding;
    FOwns: Boolean;
  public
    constructor Create(Stream: TStream); overload;
    constructor Create(Stream: TStream; Encoding: TEncoding); overload;
    constructor Create(Stream: TStream; Encoding: TEncoding; AOwnsStream: Boolean); overload;
    constructor Create(const Filename: string; Append: Boolean = False); overload;
    constructor Create(const Filename: string; Append: Boolean; Encoding: TEncoding); overload;
    destructor Destroy; override;
    procedure Close; virtual;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; virtual;
    procedure Write(Value: Byte); overload; virtual;
    procedure Write(Value: Boolean); overload; virtual;
    procedure Write(Value: Char); overload; virtual;
    procedure Write(const Value: TCharArray); overload; virtual;
    procedure Write(const Value: TCharArray; Index, Count: Integer); overload; virtual;
    procedure Write(const Value: TBytes); overload; virtual;
    procedure Write(const Value: TBytes; Index, Count: Integer); overload; virtual;
    procedure Write(Value: Double); overload; virtual;
    procedure Write(Value: Single); overload; virtual;
    procedure Write(Value: ShortInt); overload; virtual;
    procedure Write(Value: SmallInt); overload; virtual;
    procedure Write(Value: Word); overload; virtual;
    procedure Write(Value: Integer); overload; virtual;
    procedure Write(Value: Cardinal); overload; virtual;
    procedure Write(Value: Int64); overload; virtual;
    procedure Write(Value: UInt64); overload; virtual;
    procedure Write(const Value: string); overload; virtual;
    property BaseStream: TStream read FStream;
    property OutStream: TStream read FStream;
  end;

  EResNotFound = class(Exception);

  { a resource of the program ($R x.res, $R x.rc), read only: ResType RT_RCDATA (Types) or a name }
  TResourceStream = class(TCustomMemoryStream)
  private
    procedure Find(Instance: THandle; Name, ResType: PChar; const Shown: string);
  public
    constructor Create(Instance: THandle; const ResName: string; ResType: PChar);
    constructor CreateFromID(Instance: THandle; ResID: Integer; ResType: PChar);
    function Write(const Buffer; Count: Longint): Longint; override;
  end;
