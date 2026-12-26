unit zipper;

{ gxPascal's RTL: Free Pascal's zipper unit -- zip files. TZipper writes one from files on disk or from streams
  (Entries.AddFileEntry), each entry deflated (stored when it is empty or its CompressionLevel is clnone), with
  Zip64 records when sizes or offsets pass 4 GB; TUnZipper lists a zip's entries (Examine) and extracts them all
  or by name, into OutputPath or into streams of the program's own (OnCreateStream / OnDoneStream), checking each
  deflated entry's CRC-32. The headers are written as Free Pascal 3.2.2 writes them (a zip made here opens there
  and the other way round); they are read and written a byte at a time, little-endian on every target (the Atari
  too). Deflating is zstream's, over zlib-ng: compressed sizes differ from Free Pascal's. Not here: TShrinker
  (Shrink compression), symbolic links (extracted as files), extracted files' dates and attributes (gxPascal's
  SysUtils has no FileSetDate or FileSetAttr yet). Written from Free Pascal's documentation and PKWARE's APPNOTE. }

{$MODE OBJFPC}
{$H+}

interface

uses
  SysUtils, Classes, zstream;

const
  { signatures }
  END_OF_CENTRAL_DIR_SIGNATURE = $06054B50;
  ZIP64_END_OF_CENTRAL_DIR_SIGNATURE = $06064B50;
  ZIP64_END_OF_CENTRAL_DIR_LOCATOR_SIGNATURE = $07064B50;
  LOCAL_FILE_HEADER_SIGNATURE = $04034B50;
  CENTRAL_FILE_HEADER_SIGNATURE = $02014B50;
  ZIP64_HEADER_ID = $0001;
  INFOZIP_UNICODE_PATH_ID = $7075;
  EFS_LANGUAGE_ENCODING_FLAG = $800;

  { the system that made an entry (the high byte of "version made by") }
  OS_FAT = 0;
  OS_UNIX = 3;
  OS_OS2 = 6;
  OS_NTFS = 10;
  OS_VFAT = 14;
  OS_OSX = 19;

  { Unix's file modes, as zip files keep them }
  UNIX_MASK = $F000;
  UNIX_FIFO = $1000;
  UNIX_CHAR = $2000;
  UNIX_DIR = $4000;
  UNIX_BLK = $6000;
  UNIX_FILE = $8000;
  UNIX_LINK = $A000;
  UNIX_SOCK = $C000;
  UNIX_RUSR = $0100;
  UNIX_WUSR = $0080;
  UNIX_XUSR = $0040;
  UNIX_RGRP = $0020;
  UNIX_WGRP = $0010;
  UNIX_XGRP = $0008;
  UNIX_ROTH = $0004;
  UNIX_WOTH = $0002;
  UNIX_XOTH = $0001;
  UNIX_DEFAULT = UNIX_RUSR or UNIX_WUSR or UNIX_XUSR or UNIX_RGRP or UNIX_ROTH;

type
  { the records of a zip file (APPNOTE's), little-endian on disk }
  Local_File_Header_Type = packed record
    Signature: LongInt;
    Extract_Version_Reqd: Word;
    Bit_Flag: Word;
    Compress_Method: Word;
    Last_Mod_Time: Word;
    Last_Mod_Date: Word;
    Crc32: LongWord;
    Compressed_Size: LongWord;
    Uncompressed_Size: LongWord;
    Filename_Length: Word;
    Extra_Field_Length: Word;
  end;

  Extensible_Data_Field_Header_Type = packed record
    Header_ID: Word;
    Data_Size: Word;
  end;

  Zip64_Extended_Info_Field_Type = packed record
    Original_Size: QWord;
    Compressed_Size: QWord;
    Relative_Hdr_Offset: QWord;
    Disk_Start_Number: LongWord;
  end;

  Central_File_Header_Type = packed record
    Signature: LongInt;
    MadeBy_Version: Word;
    Extract_Version_Reqd: Word;
    Bit_Flag: Word;
    Compress_Method: Word;
    Last_Mod_Time: Word;
    Last_Mod_Date: Word;
    Crc32: LongWord;
    Compressed_Size: LongWord;
    Uncompressed_Size: LongWord;
    Filename_Length: Word;
    Extra_Field_Length: Word;
    File_Comment_Length: Word;
    Starting_Disk_Num: Word;
    Internal_Attributes: Word;
    External_Attributes: LongWord;
    Local_Header_Offset: LongWord;
  end;

  End_of_Central_Dir_Type = packed record
    Signature: LongInt;
    Disk_Number: Word;
    Central_Dir_Start_Disk: Word;
    Entries_This_Disk: Word;
    Total_Entries: Word;
    Central_Dir_Size: LongWord;
    Start_Disk_Offset: LongWord;
    ZipFile_Comment_Length: Word;
  end;

  Zip64_End_of_Central_Dir_type = packed record
    Signature: LongInt;
    Record_Size: QWord;
    Version_Made_By: Word;
    Extract_Version_Reqd: Word;
    Disk_Number: LongWord;
    Central_Dir_Start_Disk: LongWord;
    Entries_This_Disk: QWord;
    Total_Entries: QWord;
    Central_Dir_Size: QWord;
    Start_Disk_Offset: QWord;
  end;

  Zip64_End_of_Central_Dir_Locator_type = packed record
    Signature: LongInt;
    Zip64_EOCD_Start_Disk: LongWord;
    Central_Dir_Zip64_EOCD_Offset: QWord;
    Total_Disks: LongWord;
  end;

const
  { CRC-32's table (the reflected polynomial $EDB88320) }
  Crc_32_Tab: array[0..255] of LongWord = (
    $00000000, $77073096, $ee0e612c, $990951ba, $076dc419, $706af48f, $e963a535, $9e6495a3,
    $0edb8832, $79dcb8a4, $e0d5e91e, $97d2d988, $09b64c2b, $7eb17cbd, $e7b82d07, $90bf1d91,
    $1db71064, $6ab020f2, $f3b97148, $84be41de, $1adad47d, $6ddde4eb, $f4d4b551, $83d385c7,
    $136c9856, $646ba8c0, $fd62f97a, $8a65c9ec, $14015c4f, $63066cd9, $fa0f3d63, $8d080df5,
    $3b6e20c8, $4c69105e, $d56041e4, $a2677172, $3c03e4d1, $4b04d447, $d20d85fd, $a50ab56b,
    $35b5a8fa, $42b2986c, $dbbbc9d6, $acbcf940, $32d86ce3, $45df5c75, $dcd60dcf, $abd13d59,
    $26d930ac, $51de003a, $c8d75180, $bfd06116, $21b4f4b5, $56b3c423, $cfba9599, $b8bda50f,
    $2802b89e, $5f058808, $c60cd9b2, $b10be924, $2f6f7c87, $58684c11, $c1611dab, $b6662d3d,
    $76dc4190, $01db7106, $98d220bc, $efd5102a, $71b18589, $06b6b51f, $9fbfe4a5, $e8b8d433,
    $7807c9a2, $0f00f934, $9609a88e, $e10e9818, $7f6a0dbb, $086d3d2d, $91646c97, $e6635c01,
    $6b6b51f4, $1c6c6162, $856530d8, $f262004e, $6c0695ed, $1b01a57b, $8208f4c1, $f50fc457,
    $65b0d9c6, $12b7e950, $8bbeb8ea, $fcb9887c, $62dd1ddf, $15da2d49, $8cd37cf3, $fbd44c65,
    $4db26158, $3ab551ce, $a3bc0074, $d4bb30e2, $4adfa541, $3dd895d7, $a4d1c46d, $d3d6f4fb,
    $4369e96a, $346ed9fc, $ad678846, $da60b8d0, $44042d73, $33031de5, $aa0a4c5f, $dd0d7cc9,
    $5005713c, $270241aa, $be0b1010, $c90c2086, $5768b525, $206f85b3, $b966d409, $ce61e49f,
    $5edef90e, $29d9c998, $b0d09822, $c7d7a8b4, $59b33d17, $2eb40d81, $b7bd5c3b, $c0ba6cad,
    $edb88320, $9abfb3b6, $03b6e20c, $74b1d29a, $ead54739, $9dd277af, $04db2615, $73dc1683,
    $e3630b12, $94643b84, $0d6d6a3e, $7a6a5aa8, $e40ecf0b, $9309ff9d, $0a00ae27, $7d079eb1,
    $f00f9344, $8708a3d2, $1e01f268, $6906c2fe, $f762575d, $806567cb, $196c3671, $6e6b06e7,
    $fed41b76, $89d32be0, $10da7a5a, $67dd4acc, $f9b9df6f, $8ebeeff9, $17b7be43, $60b08ed5,
    $d6d6a3e8, $a1d1937e, $38d8c2c4, $4fdff252, $d1bb67f1, $a6bc5767, $3fb506dd, $48b2364b,
    $d80d2bda, $af0a1b4c, $36034af6, $41047a60, $df60efc3, $a867df55, $316e8eef, $4669be79,
    $cb61b38c, $bc66831a, $256fd2a0, $5268e236, $cc0c7795, $bb0b4703, $220216b9, $5505262f,
    $c5ba3bbe, $b2bd0b28, $2bb45a92, $5cb36a04, $c2d7ffa7, $b5d0cf31, $2cd99e8b, $5bdeae1d,
    $9b64c2b0, $ec63f226, $756aa39c, $026d930a, $9c0906a9, $eb0e363f, $72076785, $05005713,
    $95bf4a82, $e2b87a14, $7bb12bae, $0cb61b38, $92d28e9b, $e5d5be0d, $7cdcefb7, $0bdbdf21,
    $86d3d2d4, $f1d4e242, $68ddb3f8, $1fda836e, $81be16cd, $f6b9265b, $6fb077e1, $18b74777,
    $88085ae6, $ff0f6a70, $66063bca, $11010b5c, $8f659eff, $f862ae69, $616bffd3, $166ccf45,
    $a00ae278, $d70dd2ee, $4e048354, $3903b3c2, $a7672661, $d06016f7, $4969474d, $3e6e77db,
    $aed16a4a, $d9d65adc, $40df0b66, $37d83bf0, $a9bcae53, $debb9ec5, $47b2cf7f, $30b5ffe9,
    $bdbdf21c, $cabac28a, $53b39330, $24b4a3a6, $bad03605, $cdd70693, $54de5729, $23d967bf,
    $b3667a2e, $c4614ab8, $5d681b02, $2a6f2b94, $b40bbe37, $c30c8ea1, $5a05df1b, $2d02ef8d
  );

type
  TProgressEvent = procedure(Sender: TObject; const Pct: Double) of object;
  TProgressEventEx = procedure(Sender: TObject; const ATotPos, ATotSize: Int64) of object;
  TOnEndOfFileEvent = procedure(Sender: TObject; const Ratio: Double) of object;
  TOnStartFileEvent = procedure(Sender: TObject; const AFileName: string) of object;

  { packs AInFile into AOutFile, working out the data's CRC-32 }
  TCompressor = class(TObject)
  private
    FTerminated: Boolean;
  protected
    FInFile: TStream;
    FOutFile: TStream;
    FCrc32Val: LongWord;
    FBufferSize: LongWord;
    FOnPercent: Integer;
    FOnProgress: TProgressEvent;
    procedure UpdC32(Octet: Byte);
  public
    constructor Create(AInFile, AOutFile: TStream; ABufSize: LongWord); virtual;
    procedure Compress; virtual; abstract;
    class function ZipID: Word; virtual; abstract;
    class function ZipVersionReqd: Word; virtual; abstract;
    function ZipBitFlag: Word; virtual; abstract;
    procedure Terminate;
    property BufferSize: LongWord read FBufferSize;
    property OnPercent: Integer read FOnPercent write FOnPercent;
    property OnProgress: TProgressEvent read FOnProgress write FOnProgress;
    property Crc32Val: LongWord read FCrc32Val write FCrc32Val;
    property Terminated: Boolean read FTerminated;
  end;

  { unpacks AInFile into AOutFile, working out the data's CRC-32 }
  TDeCompressor = class(TObject)
  protected
    FInFile: TStream;
    FOutFile: TStream;
    FCrc32Val: LongWord;
    FBufferSize: LongWord;
    FOnPercent: Integer;
    FOnProgress: TProgressEvent;
    FOnProgressEx: TProgressEventEx;
    FTotPos: Int64;
    FTotSize: Int64;
    FTerminated: Boolean;
    procedure UpdC32(Octet: Byte);
  public
    constructor Create(AInFile, AOutFile: TStream; ABufSize: LongWord); virtual;
    procedure DeCompress; virtual; abstract;
    procedure Terminate;
    class function ZipID: Word; virtual; abstract;
    property BufferSize: LongWord read FBufferSize;
    property OnPercent: Integer read FOnPercent write FOnPercent;
    property OnProgress: TProgressEvent read FOnProgress write FOnProgress;
    property OnProgressEx: TProgressEventEx read FOnProgressEx write FOnProgressEx;
    property Crc32Val: LongWord read FCrc32Val write FCrc32Val;
    property Terminated: Boolean read FTerminated;
  end;

  { method 8: deflate }
  TDeflater = class(TCompressor)
  private
    FCompressionLevel: Tcompressionlevel;
  public
    constructor Create(AInFile, AOutFile: TStream; ABufSize: LongWord); override;
    procedure Compress; override;
    class function ZipID: Word; override;
    class function ZipVersionReqd: Word; override;
    function ZipBitFlag: Word; override;
    property CompressionLevel: Tcompressionlevel read FCompressionLevel write FCompressionLevel;
  end;

  TInflater = class(TDeCompressor)
  public
    constructor Create(AInFile, AOutFile: TStream; ABufSize: LongWord); override;
    procedure DeCompress; override;
    class function ZipID: Word; override;
  end;

  { one entry: a file on disk (DiskFileName) or a stream, and its name in the zip (ArchiveFileName, with '/') }
  TZipFileEntry = class(TCollectionItem)
  private
    FArchiveFileName: string;
    FUTF8FileName: UTF8String;
    FUTF8DiskFileName: UTF8String;
    FAttributes: LongWord;
    FDateTime: TDateTime;
    FDiskFileName: string;
    FHeaderPos: Int64;
    FNeedsZip64: Boolean;
    FOS: Byte;
    FSize: Int64;
    FStream: TStream;
    FCompressionLevel: Tcompressionlevel;
    function GetArchiveFileName: string;
    function GetUTF8ArchiveFileName: UTF8String;
    function GetUTF8DiskFileName: UTF8String;
    procedure SetArchiveFileName(const AValue: string);
    procedure SetDiskFileName(const AValue: string);
    procedure SetUTF8ArchiveFileName(AValue: UTF8String);
    procedure SetUTF8DiskFileName(AValue: UTF8String);
  protected
    property HdrPos: Int64 read FHeaderPos write FHeaderPos;
    property NeedsZip64: Boolean read FNeedsZip64 write FNeedsZip64;
  public
    constructor Create(ACollection: TCollection); override;
    function IsDirectory: Boolean;
    function IsLink: Boolean;
    procedure Assign(Source: TPersistent); override;
    property Stream: TStream read FStream write FStream;
  published
    property ArchiveFileName: string read GetArchiveFileName write SetArchiveFileName;
    property UTF8ArchiveFileName: UTF8String read GetUTF8ArchiveFileName write SetUTF8ArchiveFileName;
    property DiskFileName: string read FDiskFileName write SetDiskFileName;
    property UTF8DiskFileName: UTF8String read GetUTF8DiskFileName write SetUTF8DiskFileName;
    property Size: Int64 read FSize write FSize;
    property DateTime: TDateTime read FDateTime write FDateTime;
    property OS: Byte read FOS write FOS;
    property Attributes: LongWord read FAttributes write FAttributes;
    property CompressionLevel: Tcompressionlevel read FCompressionLevel write FCompressionLevel;
  end;

  TZipFileEntries = class(TCollection)
  private
    function GetZ(AIndex: Integer): TZipFileEntry;
    procedure SetZ(AIndex: Integer; const AValue: TZipFileEntry);
  public
    function AddFileEntry(const ADiskFileName: string): TZipFileEntry; overload;
    function AddFileEntry(const ADiskFileName, AArchiveFileName: string): TZipFileEntry; overload;
    function AddFileEntry(const AStream: TStream; const AArchiveFileName: string): TZipFileEntry; overload;
    procedure AddFileEntries(const List: TStrings);
    property Entries[AIndex: Integer]: TZipFileEntry read GetZ write SetZ; default;
  end;

  { what TZipper keeps of each entry it wrote, for the central directory }
  TZipWritten = record
    Hdr: Local_File_Header_Type;
    Name: RawByteString;
    Zip64: Zip64_Extended_Info_Field_Type;
    Pos: Int64;
  end;

  TZipper = class(TObject)
  private
    FEntries: TZipFileEntries;
    FTerminated: Boolean;
    FZipping: Boolean;
    FBufSize: LongWord;
    FFileName: RawByteString;
    FFileComment: string;
    FFiles: TStrings;
    FInMemSize: Int64;
    FZipFileNeedsZip64: Boolean;
    FOutStream: TStream;
    FInFile: TStream;
    LocalHdr: Local_File_Header_Type;
    LocalZip64ExtHdr: Extensible_Data_Field_Header_Type;
    LocalZip64Fld: Zip64_Extended_Info_Field_Type;
    CentralHdr: Central_File_Header_Type;
    EndHdr: End_of_Central_Dir_Type;
    FOnPercent: LongInt;
    FOnProgress: TProgressEvent;
    FOnEndOfFile: TOnEndOfFileEvent;
    FOnStartFile: TOnStartFileEvent;
    FCurrentCompressor: TCompressor;
    FUseLanguageEncoding: Boolean;
    FWritten: array of TZipWritten;
    FWrittenCount: Integer;
    function CheckEntries: Integer;
    procedure SetEntries(const AValue: TZipFileEntries);
  protected
    procedure CloseInput(Item: TZipFileEntry);
    procedure StartZipFile(Item: TZipFileEntry);
    function UpdateZipHeader(Item: TZipFileEntry; FZip: TStream; ACRC: LongWord; AMethod: Word;
      AZipVersionReqd: Word; AZipBitFlag: Word): Boolean;
    procedure BuildZipDirectory;
    procedure DoEndOfFile;
    procedure ZipOneFile(Item: TZipFileEntry); virtual;
    function OpenInput(Item: TZipFileEntry): Boolean;
    procedure GetFileInfo;
    procedure SetBufSize(Value: LongWord);
    procedure SetFileName(Value: RawByteString);
    function CreateCompressor(Item: TZipFileEntry; AInFile, AZipStream: TStream): TCompressor; virtual;
    property NeedsZip64: Boolean read FZipFileNeedsZip64 write FZipFileNeedsZip64;
  public
    constructor Create;
    destructor Destroy; override;
    procedure ZipAllFiles; virtual;
    procedure SaveToFile(const AFileName: RawByteString);
    procedure SaveToStream(AStream: TStream);
    procedure ZipFile(const aFileToBeZipped: RawByteString); overload;
    procedure ZipFile(const AZipFileName, aFileToBeZipped: RawByteString); overload;
    procedure ZipFiles(const AZipFileName: RawByteString; FileList: TStrings); overload;
    procedure ZipFiles(const AZipFileName: RawByteString; const FileList: array of RawByteString); overload;
    procedure ZipFiles(const aFileList: array of RawByteString); overload;
    procedure ZipFiles(FileList: TStrings); overload;
    procedure ZipFiles(const AZipFileName: RawByteString; Entries: TZipFileEntries); overload;
    procedure ZipFiles(Entries: TZipFileEntries); overload;
    class procedure Zip(const AZipFileName: RawByteString; const aFileToBeZipped: RawByteString); overload;
    class procedure Zip(const AZipFileName: RawByteString; aFileList: array of RawByteString); overload;
    class procedure Zip(const AZipFileName: RawByteString; aFileList: TStrings); overload;
    procedure Clear;
    procedure Terminate;
    property BufferSize: LongWord read FBufSize write SetBufSize;
    property OnPercent: Integer read FOnPercent write FOnPercent;
    property OnProgress: TProgressEvent read FOnProgress write FOnProgress;
    property OnStartFile: TOnStartFileEvent read FOnStartFile write FOnStartFile;
    property OnEndFile: TOnEndOfFileEvent read FOnEndOfFile write FOnEndOfFile;
    property FileName: RawByteString read FFileName write SetFileName;
    property FileComment: string read FFileComment write FFileComment;
    { (Free Pascal's says: use Entries.AddFileEntry or Entries.AddFileEntries instead) }
    property Files: TStrings read FFiles;
    property InMemSize: Int64 read FInMemSize write FInMemSize;
    property Entries: TZipFileEntries read FEntries write SetEntries;
    property Terminated: Boolean read FTerminated;
    { names as UTF-8, said so in each header (APPNOTE's language encoding flag) }
    property UseLanguageEncoding: Boolean read FUseLanguageEncoding write FUseLanguageEncoding;
  end;

  { an entry as a zip file has it }
  TFullZipFileEntry = class(TZipFileEntry)
  private
    FBitFlags: Word;
    FCompressedSize: QWord;
    FCompressMethod: Word;
    FCRC32: LongWord;
  public
    property BitFlags: Word read FBitFlags;
    property CompressMethod: Word read FCompressMethod;
    property CompressedSize: QWord read FCompressedSize;
    property CRC32: LongWord read FCRC32 write FCRC32;
  end;

  TOnCustomStreamEvent = procedure(Sender: TObject; var AStream: TStream; AItem: TFullZipFileEntry) of object;
  TCustomInputStreamEvent = procedure(Sender: TObject; var AStream: TStream) of object;

  TFullZipFileEntries = class(TZipFileEntries)
  private
    function GetFZ(AIndex: Integer): TFullZipFileEntry;
    procedure SetFZ(AIndex: Integer; const AValue: TFullZipFileEntry);
  public
    property FullEntries[AIndex: Integer]: TFullZipFileEntry read GetFZ write SetFZ; default;
  end;

  TUnZipper = class(TObject)
  private
    FOnCloseInputStream: TCustomInputStreamEvent;
    FOnCreateStream: TOnCustomStreamEvent;
    FOnDoneStream: TOnCustomStreamEvent;
    FOnOpenInputStream: TCustomInputStreamEvent;
    FUnZipping: Boolean;
    FBufSize: LongWord;
    FFileName: RawByteString;
    FOutputPath: RawByteString;
    FFileComment: string;
    FEntries: TFullZipFileEntries;
    FFiles: TStrings;
    FUseUTF8: Boolean;
    FFlat: Boolean;
    FZipStream: TStream;
    LocalHdr: Local_File_Header_Type;
    LocalZip64Fld: Zip64_Extended_Info_Field_Type;
    CentralHdr: Central_File_Header_Type;
    FTotPos: Int64;
    FTotSize: Int64;
    FTerminated: Boolean;
    FOnPercent: LongInt;
    FOnProgress: TProgressEvent;
    FOnProgressEx: TProgressEventEx;
    FOnEndOfFile: TOnEndOfFileEvent;
    FOnStartFile: TOnStartFileEvent;
    FCurrentDecompressor: TDeCompressor;
    function CalcTotalSize(AllFiles: Boolean): Int64;
    function IsMatch(I: TFullZipFileEntry): Boolean;
  protected
    procedure OpenInput;
    procedure CloseOutput(Item: TFullZipFileEntry; var OutStream: TStream);
    procedure CloseInput;
    procedure FindEndHeaders(out AEndHdr: End_of_Central_Dir_Type; out AEndHdrPos: Int64;
      out AEndZip64Hdr: Zip64_End_of_Central_Dir_type; out AEndZip64HdrPos: Int64);
    procedure ReadZipDirectory;
    procedure ReadZipHeader(Item: TFullZipFileEntry; out AMethod: Word);
    procedure DoEndOfFile;
    procedure UnZipOneFile(Item: TFullZipFileEntry); virtual;
    function OpenOutput(OutFileName: RawByteString; out OutStream: TStream; Item: TFullZipFileEntry): Boolean;
    procedure SetBufSize(Value: LongWord);
    procedure SetFileName(Value: RawByteString);
    procedure SetOutputPath(Value: RawByteString);
    function CreateDeCompressor(Item: TZipFileEntry; AMethod: Word; AZipFile, AOutFile: TStream): TDeCompressor;
      virtual;
  public
    constructor Create;
    destructor Destroy; override;
    procedure UnZipAllFiles; overload; virtual;
    procedure UnZipFile(const aExtractFileName: RawByteString); overload;
    procedure UnZipFile(const AZipFileName, aExtractFileName: RawByteString); overload;
    procedure UnZipFiles(const AZipFileName: RawByteString; FileList: TStrings); overload;
    procedure UnZipFiles(const AZipFileName: RawByteString; aFileList: array of RawByteString); overload;
    procedure UnZipFiles(aFileList: TStrings); overload;
    procedure UnZipAllFiles(const AZipFileName: RawByteString); overload;
    class procedure Unzip(const AZipFileName: RawByteString); overload;
    class procedure Unzip(const AZipFileName: RawByteString; aExtractFileName: RawByteString); overload;
    class procedure Unzip(const AZipFileName: RawByteString; aFileList: array of RawByteString); overload;
    class procedure Unzip(const AZipFileName: RawByteString; aFileList: TStrings); overload;
    procedure Clear;
    procedure Examine;
    procedure Terminate;
    property BufferSize: LongWord read FBufSize write SetBufSize;
    property OnOpenInputStream: TCustomInputStreamEvent read FOnOpenInputStream write FOnOpenInputStream;
    property OnCloseInputStream: TCustomInputStreamEvent read FOnCloseInputStream write FOnCloseInputStream;
    property OnCreateStream: TOnCustomStreamEvent read FOnCreateStream write FOnCreateStream;
    property OnDoneStream: TOnCustomStreamEvent read FOnDoneStream write FOnDoneStream;
    property OnPercent: Integer read FOnPercent write FOnPercent;
    property OnProgress: TProgressEvent read FOnProgress write FOnProgress;
    property OnProgressEx: TProgressEventEx read FOnProgressEx write FOnProgressEx;
    property OnStartFile: TOnStartFileEvent read FOnStartFile write FOnStartFile;
    property OnEndFile: TOnEndOfFileEvent read FOnEndOfFile write FOnEndOfFile;
    property FileName: RawByteString read FFileName write SetFileName;
    property OutputPath: RawByteString read FOutputPath write SetOutputPath;
    property FileComment: string read FFileComment;
    property Files: TStrings read FFiles;
    property Entries: TFullZipFileEntries read FEntries;
    property UseUTF8: Boolean read FUseUTF8 write FUseUTF8;
    { everything extracted into OutputPath itself, without the entries' folders (unzip -j) }
    property Flat: Boolean read FFlat write FFlat;
    property Terminated: Boolean read FTerminated;
  end;

  EZipError = class(Exception);

implementation

uses
  paszlib;

resourcestring
  SErrBufsizeChange = 'Changing buffer size is not allowed while (un)zipping.';
  SErrFileChange = 'Changing output file name is not allowed while (un)zipping.';
  SErrInvalidCRC = 'Invalid CRC checksum while unzipping %s.';
  SErrCorruptZIP = 'Corrupt ZIP file %s.';
  SErrUnsupportedCompressionFormat = 'Unsupported compression format %d';
  SErrUnsupportedMultipleDisksCD = 'A central directory split over multiple disks is unsupported.';
  SErrMaxEntries = 'Encountered %d file entries; maximum supported is %d.';
  SErrMissingFileName = 'Missing filename in entry %d.';
  SErrMissingArchiveName = 'Missing archive filename in streamed entry %d.';
  SErrFileDoesNotExist = 'File "%s" does not exist.';
  SErrPosTooLarge = 'Position/offset %d is larger than maximum supported %d.';
  SErrNoFileName = 'No archive filename for examine operation.';
  SErrNoStream = 'No stream is opened.';
  SErrEncryptionNotSupported = 'Cannot unzip item "%s" : encryption is not supported.';
  SErrPatchSetNotSupported = 'Cannot unzip item "%s" : Patch sets are not supported.';

const
  DefaultInMemSize = 256 * 1024;    { entries bigger than this are compressed into a temporary file }
  DefaultBufSize = 16384;
  LFH_SIZE = 30;
  CFH_SIZE = 46;
  ECD_SIZE = 22;
  Z64ECD_SIZE = 56;
  Z64ECDL_SIZE = 20;
  EXT_SIZE = 4;
  Z64FLD_SIZE = 28;
  MAX32 = $FFFFFFFF;

{ ---- little-endian bytes ---- }

type
  TByteBuf = array[0..63] of Byte;

procedure Put16(var B: TByteBuf; At: Integer; V: Word);
begin
  B[At] := V and $FF;
  B[At + 1] := (V shr 8) and $FF;
end;

procedure Put32(var B: TByteBuf; At: Integer; V: LongWord);
begin
  B[At] := V and $FF;
  B[At + 1] := (V shr 8) and $FF;
  B[At + 2] := (V shr 16) and $FF;
  B[At + 3] := (V shr 24) and $FF;
end;

procedure Put64(var B: TByteBuf; At: Integer; V: QWord);
begin
  Put32(B, At, LongWord(V and $FFFFFFFF));
  Put32(B, At + 4, LongWord(V shr 32));
end;

function Get16(const B: TByteBuf; At: Integer): Word;
begin
  Result := Word(B[At]) or (Word(B[At + 1]) shl 8);
end;

function Get32(const B: TByteBuf; At: Integer): LongWord;
begin
  Result := LongWord(B[At]) or (LongWord(B[At + 1]) shl 8) or (LongWord(B[At + 2]) shl 16) or
    (LongWord(B[At + 3]) shl 24);
end;

function Get64(const B: TByteBuf; At: Integer): QWord;
begin
  Result := QWord(Get32(B, At)) or (QWord(Get32(B, At + 4)) shl 32);
end;

procedure WriteLFH(S: TStream; const H: Local_File_Header_Type);
var
  B: TByteBuf;
begin
  Put32(B, 0, LongWord(H.Signature));
  Put16(B, 4, H.Extract_Version_Reqd);
  Put16(B, 6, H.Bit_Flag);
  Put16(B, 8, H.Compress_Method);
  Put16(B, 10, H.Last_Mod_Time);
  Put16(B, 12, H.Last_Mod_Date);
  Put32(B, 14, H.Crc32);
  Put32(B, 18, H.Compressed_Size);
  Put32(B, 22, H.Uncompressed_Size);
  Put16(B, 26, H.Filename_Length);
  Put16(B, 28, H.Extra_Field_Length);
  S.WriteBuffer(B, LFH_SIZE);
end;

procedure ReadLFH(S: TStream; out H: Local_File_Header_Type);
var
  B: TByteBuf;
begin
  S.ReadBuffer(B, LFH_SIZE);
  H.Signature := LongInt(Get32(B, 0));
  H.Extract_Version_Reqd := Get16(B, 4);
  H.Bit_Flag := Get16(B, 6);
  H.Compress_Method := Get16(B, 8);
  H.Last_Mod_Time := Get16(B, 10);
  H.Last_Mod_Date := Get16(B, 12);
  H.Crc32 := Get32(B, 14);
  H.Compressed_Size := Get32(B, 18);
  H.Uncompressed_Size := Get32(B, 22);
  H.Filename_Length := Get16(B, 26);
  H.Extra_Field_Length := Get16(B, 28);
end;

procedure WriteCFH(S: TStream; const H: Central_File_Header_Type);
var
  B: TByteBuf;
begin
  Put32(B, 0, LongWord(H.Signature));
  Put16(B, 4, H.MadeBy_Version);
  Put16(B, 6, H.Extract_Version_Reqd);
  Put16(B, 8, H.Bit_Flag);
  Put16(B, 10, H.Compress_Method);
  Put16(B, 12, H.Last_Mod_Time);
  Put16(B, 14, H.Last_Mod_Date);
  Put32(B, 16, H.Crc32);
  Put32(B, 20, H.Compressed_Size);
  Put32(B, 24, H.Uncompressed_Size);
  Put16(B, 28, H.Filename_Length);
  Put16(B, 30, H.Extra_Field_Length);
  Put16(B, 32, H.File_Comment_Length);
  Put16(B, 34, H.Starting_Disk_Num);
  Put16(B, 36, H.Internal_Attributes);
  Put32(B, 38, H.External_Attributes);
  Put32(B, 42, H.Local_Header_Offset);
  S.WriteBuffer(B, CFH_SIZE);
end;

procedure ReadCFH(S: TStream; out H: Central_File_Header_Type);
var
  B: TByteBuf;
begin
  S.ReadBuffer(B, CFH_SIZE);
  H.Signature := LongInt(Get32(B, 0));
  H.MadeBy_Version := Get16(B, 4);
  H.Extract_Version_Reqd := Get16(B, 6);
  H.Bit_Flag := Get16(B, 8);
  H.Compress_Method := Get16(B, 10);
  H.Last_Mod_Time := Get16(B, 12);
  H.Last_Mod_Date := Get16(B, 14);
  H.Crc32 := Get32(B, 16);
  H.Compressed_Size := Get32(B, 20);
  H.Uncompressed_Size := Get32(B, 24);
  H.Filename_Length := Get16(B, 28);
  H.Extra_Field_Length := Get16(B, 30);
  H.File_Comment_Length := Get16(B, 32);
  H.Starting_Disk_Num := Get16(B, 34);
  H.Internal_Attributes := Get16(B, 36);
  H.External_Attributes := Get32(B, 38);
  H.Local_Header_Offset := Get32(B, 42);
end;

procedure DecodeECD(const B: TByteBuf; out H: End_of_Central_Dir_Type);
begin
  H.Signature := LongInt(Get32(B, 0));
  H.Disk_Number := Get16(B, 4);
  H.Central_Dir_Start_Disk := Get16(B, 6);
  H.Entries_This_Disk := Get16(B, 8);
  H.Total_Entries := Get16(B, 10);
  H.Central_Dir_Size := Get32(B, 12);
  H.Start_Disk_Offset := Get32(B, 16);
  H.ZipFile_Comment_Length := Get16(B, 20);
end;

procedure WriteECD(S: TStream; const H: End_of_Central_Dir_Type);
var
  B: TByteBuf;
begin
  Put32(B, 0, LongWord(H.Signature));
  Put16(B, 4, H.Disk_Number);
  Put16(B, 6, H.Central_Dir_Start_Disk);
  Put16(B, 8, H.Entries_This_Disk);
  Put16(B, 10, H.Total_Entries);
  Put32(B, 12, H.Central_Dir_Size);
  Put32(B, 16, H.Start_Disk_Offset);
  Put16(B, 20, H.ZipFile_Comment_Length);
  S.WriteBuffer(B, ECD_SIZE);
end;

procedure WriteZ64ECD(S: TStream; const H: Zip64_End_of_Central_Dir_type);
var
  B: TByteBuf;
begin
  Put32(B, 0, LongWord(H.Signature));
  Put64(B, 4, H.Record_Size);
  Put16(B, 12, H.Version_Made_By);
  Put16(B, 14, H.Extract_Version_Reqd);
  Put32(B, 16, H.Disk_Number);
  Put32(B, 20, H.Central_Dir_Start_Disk);
  Put64(B, 24, H.Entries_This_Disk);
  Put64(B, 32, H.Total_Entries);
  Put64(B, 40, H.Central_Dir_Size);
  Put64(B, 48, H.Start_Disk_Offset);
  S.WriteBuffer(B, Z64ECD_SIZE);
end;

procedure ReadZ64ECD(S: TStream; out H: Zip64_End_of_Central_Dir_type);
var
  B: TByteBuf;
begin
  S.ReadBuffer(B, Z64ECD_SIZE);
  H.Signature := LongInt(Get32(B, 0));
  H.Record_Size := Get64(B, 4);
  H.Version_Made_By := Get16(B, 12);
  H.Extract_Version_Reqd := Get16(B, 14);
  H.Disk_Number := Get32(B, 16);
  H.Central_Dir_Start_Disk := Get32(B, 20);
  H.Entries_This_Disk := Get64(B, 24);
  H.Total_Entries := Get64(B, 32);
  H.Central_Dir_Size := Get64(B, 40);
  H.Start_Disk_Offset := Get64(B, 48);
end;

procedure WriteZ64ECDL(S: TStream; const H: Zip64_End_of_Central_Dir_Locator_type);
var
  B: TByteBuf;
begin
  Put32(B, 0, LongWord(H.Signature));
  Put32(B, 4, H.Zip64_EOCD_Start_Disk);
  Put64(B, 8, H.Central_Dir_Zip64_EOCD_Offset);
  Put32(B, 16, H.Total_Disks);
  S.WriteBuffer(B, Z64ECDL_SIZE);
end;

procedure ReadZ64ECDL(S: TStream; out H: Zip64_End_of_Central_Dir_Locator_type);
var
  B: TByteBuf;
begin
  S.ReadBuffer(B, Z64ECDL_SIZE);
  H.Signature := LongInt(Get32(B, 0));
  H.Zip64_EOCD_Start_Disk := Get32(B, 4);
  H.Central_Dir_Zip64_EOCD_Offset := Get64(B, 8);
  H.Total_Disks := Get32(B, 16);
end;

{ the Zip64 extra field as Free Pascal writes it: its header and all four values }
procedure WriteZip64Field(S: TStream; const F: Zip64_Extended_Info_Field_Type);
var
  B: TByteBuf;
begin
  Put16(B, 0, ZIP64_HEADER_ID);
  Put16(B, 2, Z64FLD_SIZE);
  Put64(B, 4, F.Original_Size);
  Put64(B, 12, F.Compressed_Size);
  Put64(B, 20, F.Relative_Hdr_Offset);
  Put32(B, 28, F.Disk_Start_Number);
  S.WriteBuffer(B, EXT_SIZE + Z64FLD_SIZE);
end;

procedure ReadExtHdr(S: TStream; out H: Extensible_Data_Field_Header_Type);
var
  B: TByteBuf;
begin
  S.ReadBuffer(B, EXT_SIZE);
  H.Header_ID := Get16(B, 0);
  H.Data_Size := Get16(B, 2);
end;

{ a Zip64 extra field's data (DataSize bytes): Free Pascal's 28 bytes hold all four values (0: not given);
  other tools write only the values whose 32-bit field is $FFFFFFFF, in APPNOTE's order }
procedure ReadZip64Field(S: TStream; DataSize: Word; USize, CSize, Offset: LongWord;
  out F: Zip64_Extended_Info_Field_Type);
var
  B: TByteBuf;
  At: Integer;
begin
  FillChar(F, SizeOf(F), 0);
  if DataSize > SizeOf(B) then
  begin
    S.ReadBuffer(B, SizeOf(B));
    S.Seek(DataSize - SizeOf(B), soCurrent);
    DataSize := SizeOf(B);
  end
  else if DataSize > 0 then
    S.ReadBuffer(B, DataSize);
  if DataSize = Z64FLD_SIZE then
  begin
    F.Original_Size := Get64(B, 0);
    F.Compressed_Size := Get64(B, 8);
    F.Relative_Hdr_Offset := Get64(B, 16);
    F.Disk_Start_Number := Get32(B, 24);
    Exit;
  end;
  At := 0;
  if (USize = MAX32) and (At + 8 <= DataSize) then
  begin
    F.Original_Size := Get64(B, At);
    Inc(At, 8);
  end;
  if (CSize = MAX32) and (At + 8 <= DataSize) then
  begin
    F.Compressed_Size := Get64(B, At);
    Inc(At, 8);
  end;
  if (Offset = MAX32) and (At + 8 <= DataSize) then
    F.Relative_Hdr_Offset := Get64(B, At);
end;

{ ---- dates, attributes, CRC-32 ---- }

procedure DateTimeToZipDateTime(DT: TDateTime; out ZD, ZT: Word);
var
  Y, M, D, H, N, S, MS: Word;
begin
  DecodeDate(DT, Y, M, D);
  DecodeTime(DT, H, N, S, MS);
  if Y < 1980 then
  begin
    { before DOS's dates: the first one }
    Y := 0;
    M := 1;
    D := 1;
    H := 0;
    N := 0;
    S := 0;
  end
  else
    Y := Y - 1980;
  ZD := D + 32 * M + 512 * Y;
  ZT := S div 2 + 32 * N + 2048 * H;
end;

function DaysOfMonth(Y, M: Word): Word;
const
  Days: array[1..12] of Word = (31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31);
begin
  Result := Days[M];
  if (M = 2) and IsLeapYear(Y) then
    Result := 29;
end;

procedure ZipDateTimeToDateTime(ZD, ZT: Word; out DT: TDateTime);
var
  Y, M, D, H, N, S: Word;
  ADate, ATime: TDateTime;
begin
  S := (ZT and 31) shl 1;
  N := (ZT shr 5) and 63;
  H := ZT shr 11;
  D := ZD and 31;
  M := (ZD shr 5) and 15;
  Y := ((ZD shr 9) and 127) + 1980;
  { out-of-range fields brought into range; what still won't encode is today or now }
  if M < 1 then
    M := 1;
  if M > 12 then
    M := 12;
  if D < 1 then
    D := 1;
  if D > DaysOfMonth(Y, M) then
    D := DaysOfMonth(Y, M);
  if not TryEncodeDate(Y, M, D, ADate) then
    ADate := Date;
  if not TryEncodeTime(H, N, S, 0, ATime) then
    ATime := Time;
  DT := ADate + ATime;
end;

function ZipUnixAttrsToFatAttrs(const Name: string; Attrs: LongInt): LongInt;
begin
  Result := faArchive;
  if (Pos('.', Name) = 1) and (Name <> '.') and (Name <> '..') then
    Result := Result + faHidden;
  case Attrs and UNIX_MASK of
    UNIX_DIR: Result := Result + faDirectory;
    UNIX_LINK: Result := Result + faSymLink;
    UNIX_FIFO, UNIX_CHAR, UNIX_BLK, UNIX_SOCK: Result := Result + faSysFile;
  end;
  if Attrs and UNIX_WUSR = 0 then
    Result := Result + faReadOnly;
end;

function ZipFatAttrsToUnixAttrs(Attrs: LongInt): LongInt;
begin
  Result := UNIX_DEFAULT;
  if faReadOnly and Attrs <> 0 then
    Result := Result and not UNIX_WUSR;
  if faSymLink and Attrs <> 0 then
    Result := Result or UNIX_LINK
  else if faDirectory and Attrs <> 0 then
    Result := Result or UNIX_DIR
  else
    Result := Result or UNIX_FILE;
end;

function CRC32Str(const S: RawByteString): LongWord;
begin
  if S = '' then
    Result := 0
  else
    Result := paszlib.crc32(0, PChar(S), Length(S));
end;

{ the CRC-32 register (inverted, as UpdC32 keeps it) taken on by N bytes }
function CrcRun(Reg: LongWord; Buf: PByte; N: Integer): LongWord;
begin
  if N <= 0 then
    Exit(Reg);
  Result := not paszlib.crc32(not Reg, PChar(Buf), N);
end;

{ ---- TCompressor, TDeCompressor ---- }

constructor TCompressor.Create(AInFile, AOutFile: TStream; ABufSize: LongWord);
begin
  inherited Create;
  FInFile := AInFile;
  FOutFile := AOutFile;
  FBufferSize := ABufSize;
  FCrc32Val := $FFFFFFFF;
end;

procedure TCompressor.UpdC32(Octet: Byte);
begin
  FCrc32Val := Crc_32_Tab[Byte(FCrc32Val xor Octet)] xor (FCrc32Val shr 8);
end;

procedure TCompressor.Terminate;
begin
  FTerminated := True;
end;

constructor TDeCompressor.Create(AInFile, AOutFile: TStream; ABufSize: LongWord);
begin
  inherited Create;
  FInFile := AInFile;
  FOutFile := AOutFile;
  FBufferSize := ABufSize;
  FCrc32Val := $FFFFFFFF;
end;

procedure TDeCompressor.UpdC32(Octet: Byte);
begin
  FCrc32Val := Crc_32_Tab[Byte(FCrc32Val xor Octet)] xor (FCrc32Val shr 8);
end;

procedure TDeCompressor.Terminate;
begin
  FTerminated := True;
end;

{ ---- TDeflater ---- }

constructor TDeflater.Create(AInFile, AOutFile: TStream; ABufSize: LongWord);
begin
  inherited Create(AInFile, AOutFile, ABufSize);
  FCompressionLevel := cldefault;
end;

procedure TDeflater.Compress;
var
  Buf: PByte;
  Count: Integer;
  C: TCompressionStream;
  BytesNow, NextMark, OnBytes, FSize: Int64;
begin
  FCrc32Val := $FFFFFFFF;
  GetMem(Buf, FBufferSize);
  if FOnPercent = 0 then
    FOnPercent := 1;
  FSize := FInFile.Size;
  OnBytes := Round((FSize * FOnPercent) / 100);
  BytesNow := 0;
  NextMark := OnBytes;
  try
    C := TCompressionStream.Create(FCompressionLevel, FOutFile, True);
    try
      if Assigned(FOnProgress) then
        FOnProgress(Self, 0);
      repeat
        Count := FInFile.Read(Buf^, FBufferSize);
        FCrc32Val := CrcRun(FCrc32Val, Buf, Count);
        if Count > 0 then
          C.WriteBuffer(Buf^, Count);
        Inc(BytesNow, Count);
        if BytesNow > NextMark then
        begin
          if (FSize > 0) and Assigned(FOnProgress) then
            FOnProgress(Self, 100 * (BytesNow / FSize));
          Inc(NextMark, OnBytes);
        end;
      until (Count = 0) or Terminated;
    finally
      C.Free;
    end;
  finally
    FreeMem(Buf);
  end;
  if Assigned(FOnProgress) then
    FOnProgress(Self, 100.0);
  FCrc32Val := not FCrc32Val;
end;

class function TDeflater.ZipID: Word;
begin
  Result := 8;
end;

class function TDeflater.ZipVersionReqd: Word;
begin
  Result := 20;
end;

{ APPNOTE's bits 1 and 2 for deflate: the level used }
function TDeflater.ZipBitFlag: Word;
begin
  case FCompressionLevel of
    clnone: Result := 6;
    clfastest: Result := 4;
    clmax: Result := 2;
  else
    Result := 0;
  end;
end;

{ ---- TInflater ---- }

constructor TInflater.Create(AInFile, AOutFile: TStream; ABufSize: LongWord);
begin
  inherited Create(AInFile, AOutFile, ABufSize);
end;

procedure TInflater.DeCompress;
var
  Buf: PByte;
  Count: Integer;
  C: TDecompressionStream;
  BytesNow, NextMark, OnBytes, FSize: Int64;
begin
  FCrc32Val := $FFFFFFFF;
  if FOnPercent = 0 then
    FOnPercent := 1;
  FSize := FInFile.Size;
  OnBytes := Round((FSize * FOnPercent) / 100);
  BytesNow := 0;
  NextMark := OnBytes;
  if Assigned(FOnProgress) then
    FOnProgress(Self, 0);
  GetMem(Buf, FBufferSize);
  try
    C := TDecompressionStream.Create(FInFile, True);
    try
      repeat
        Count := C.Read(Buf^, FBufferSize);
        FCrc32Val := CrcRun(FCrc32Val, Buf, Count);
        if Count > 0 then
          FOutFile.WriteBuffer(Buf^, Count);
        Inc(BytesNow, Count);
        if BytesNow > NextMark then
        begin
          if (FSize > 0) and Assigned(FOnProgress) then
            FOnProgress(Self, 100 * (BytesNow / FSize));
          if Assigned(FOnProgressEx) then
            FOnProgressEx(Self, FTotPos + BytesNow, FTotSize);
          Inc(NextMark, OnBytes);
        end;
      until (Count = 0) or Terminated;
      FTotPos := FTotPos + BytesNow;
    finally
      C.Free;
    end;
  finally
    FreeMem(Buf);
  end;
  if Assigned(FOnProgress) then
    FOnProgress(Self, 100.0);
  if Assigned(FOnProgressEx) then
    FOnProgressEx(Self, FTotPos, FTotSize);
  FCrc32Val := not FCrc32Val;
end;

class function TInflater.ZipID: Word;
begin
  Result := 8;
end;

{ ---- TZipFileEntry ---- }

constructor TZipFileEntry.Create(ACollection: TCollection);
begin
{$IFDEF UNIX}
  FOS := OS_UNIX;
{$ELSE}
  FOS := OS_FAT;
{$ENDIF}
  FCompressionLevel := cldefault;
  FDateTime := Now;
  FNeedsZip64 := False;
  FAttributes := 0;
  inherited Create(ACollection);
end;

function TZipFileEntry.GetArchiveFileName: string;
begin
  Result := FArchiveFileName;
  if Result = '' then
    Result := FDiskFileName;
end;

function TZipFileEntry.GetUTF8ArchiveFileName: UTF8String;
begin
  Result := FUTF8FileName;
  if Result = '' then
    Result := ArchiveFileName;
end;

function TZipFileEntry.GetUTF8DiskFileName: UTF8String;
begin
  Result := FUTF8DiskFileName;
  if Result = '' then
    Result := DiskFileName;
end;

{ a zip's names have '/' between folders, whatever the system }
procedure TZipFileEntry.SetArchiveFileName(const AValue: string);
begin
  if FArchiveFileName = AValue then
    Exit;
  if DirectorySeparator = '/' then
    FArchiveFileName := AValue
  else
    FArchiveFileName := StringReplace(AValue, DirectorySeparator, '/', [rfReplaceAll]);
end;

{ and a file on disk the system's separator }
procedure TZipFileEntry.SetDiskFileName(const AValue: string);
begin
  if FDiskFileName = AValue then
    Exit;
  if DirectorySeparator = '/' then
    FDiskFileName := AValue
  else
    FDiskFileName := StringReplace(AValue, '/', DirectorySeparator, [rfReplaceAll]);
end;

{ (gxPascal's strings are UTF-8 already: no conversion) }
procedure TZipFileEntry.SetUTF8ArchiveFileName(AValue: UTF8String);
begin
  FUTF8FileName := AValue;
  if ArchiveFileName = '' then
    ArchiveFileName := AValue;
end;

procedure TZipFileEntry.SetUTF8DiskFileName(AValue: UTF8String);
begin
  FUTF8DiskFileName := AValue;
  if DiskFileName = '' then
    DiskFileName := AValue;
end;

function TZipFileEntry.IsDirectory: Boolean;
begin
  Result := (DiskFileName <> '') and (DiskFileName[Length(DiskFileName)] = DirectorySeparator);
  if Attributes <> 0 then
    case OS of
      OS_FAT: Result := faDirectory and Attributes <> 0;
      OS_UNIX: Result := Attributes and UNIX_MASK = UNIX_DIR;
    end;
end;

function TZipFileEntry.IsLink: Boolean;
begin
  Result := False;
  if Attributes <> 0 then
    case OS of
      OS_FAT: Result := faSymLink and Attributes <> 0;
      OS_UNIX: Result := Attributes and UNIX_MASK = UNIX_LINK;
    end;
end;

procedure TZipFileEntry.Assign(Source: TPersistent);
var
  Z: TZipFileEntry;
begin
  if Source is TZipFileEntry then
  begin
    Z := TZipFileEntry(Source);
    FArchiveFileName := Z.FArchiveFileName;
    FDiskFileName := Z.FDiskFileName;
    FSize := Z.FSize;
    FDateTime := Z.FDateTime;
    FStream := Z.FStream;
    FOS := Z.OS;
    FAttributes := Z.Attributes;
  end
  else
    inherited Assign(Source);
end;

{ ---- TZipFileEntries, TFullZipFileEntries ---- }

function TZipFileEntries.GetZ(AIndex: Integer): TZipFileEntry;
begin
  Result := TZipFileEntry(Items[AIndex]);
end;

procedure TZipFileEntries.SetZ(AIndex: Integer; const AValue: TZipFileEntry);
begin
  Items[AIndex] := AValue;
end;

function TZipFileEntries.AddFileEntry(const ADiskFileName: string): TZipFileEntry;
begin
  Result := TZipFileEntry(Add);
  Result.DiskFileName := ADiskFileName;
end;

function TZipFileEntries.AddFileEntry(const ADiskFileName, AArchiveFileName: string): TZipFileEntry;
begin
  Result := AddFileEntry(ADiskFileName);
  Result.ArchiveFileName := AArchiveFileName;
end;

function TZipFileEntries.AddFileEntry(const AStream: TStream; const AArchiveFileName: string): TZipFileEntry;
begin
  Result := TZipFileEntry(Add);
  Result.Stream := AStream;
  Result.ArchiveFileName := AArchiveFileName;
end;

procedure TZipFileEntries.AddFileEntries(const List: TStrings);
var
  I: Integer;
begin
  for I := 0 to List.Count - 1 do
    AddFileEntry(List[I]);
end;

function TFullZipFileEntries.GetFZ(AIndex: Integer): TFullZipFileEntry;
begin
  Result := TFullZipFileEntry(Items[AIndex]);
end;

procedure TFullZipFileEntries.SetFZ(AIndex: Integer; const AValue: TFullZipFileEntry);
begin
  Items[AIndex] := AValue;
end;

{ ---- TZipper ---- }

constructor TZipper.Create;
begin
  inherited Create;
  FBufSize := DefaultBufSize;
  FInMemSize := DefaultInMemSize;
  FFiles := TStringList.Create;
  FEntries := TZipFileEntries.Create(TZipFileEntry);
  FOnPercent := 1;
  FZipFileNeedsZip64 := False;
  LocalZip64ExtHdr.Header_ID := ZIP64_HEADER_ID;
  LocalZip64ExtHdr.Data_Size := Z64FLD_SIZE;
end;

destructor TZipper.Destroy;
begin
  Clear;
  FreeAndNil(FEntries);
  FreeAndNil(FFiles);
  inherited Destroy;
end;

procedure TZipper.Clear;
begin
  FEntries.Clear;
  FFiles.Clear;
end;

procedure TZipper.Terminate;
begin
  FTerminated := True;
  if Assigned(FCurrentCompressor) then
    FCurrentCompressor.Terminate;
end;

procedure TZipper.SetEntries(const AValue: TZipFileEntries);
begin
  if FEntries = AValue then
    Exit;
  FEntries.Assign(AValue);
end;

procedure TZipper.SetBufSize(Value: LongWord);
begin
  if FZipping then
    raise EZipError.Create(SErrBufsizeChange);
  if Value >= DefaultBufSize then
    FBufSize := Value;
end;

procedure TZipper.SetFileName(Value: RawByteString);
begin
  if FZipping then
    raise EZipError.Create(SErrFileChange);
  FFileName := Value;
end;

{ the (deprecated) Files list added to Entries; Zip64 if there are too many }
function TZipper.CheckEntries: Integer;
var
  I: Integer;
begin
  for I := 0 to FFiles.Count - 1 do
    FEntries.AddFileEntry(FFiles[I]);
  if FEntries.Count >= $FFFF then
    FZipFileNeedsZip64 := True;
  if not FZipFileNeedsZip64 then
    for I := 0 to FEntries.Count - 1 do
      if FEntries[I].FNeedsZip64 then
      begin
        FZipFileNeedsZip64 := True;
        Break;
      end;
  Result := FEntries.Count;
end;

{ each entry's size, date and attributes: a file's from the disk, a stream's from the stream }
procedure TZipper.GetFileInfo;
var
  F: TZipFileEntry;
  Info: TSearchRec;
  I: Integer;
begin
  for I := 0 to FEntries.Count - 1 do
  begin
    F := FEntries[I];
    if F.Stream = nil then
    begin
      if F.DiskFileName = '' then
        raise EZipError.CreateFmt(SErrMissingFileName, [I]);
      if FindFirst(F.DiskFileName, faAnyFile, Info) = 0 then
        try
          if Info.Attr and faDirectory <> 0 then
            F.Size := 0
          else
            F.Size := Info.Size;
          F.DateTime := FileDateToDateTime(Info.Time);
{$IFDEF UNIX}
          F.Attributes := ZipFatAttrsToUnixAttrs(Info.Attr);
{$ELSE}
          F.Attributes := Info.Attr;
{$ENDIF}
        finally
          FindClose(Info);
        end
      else
        raise EZipError.CreateFmt(SErrFileDoesNotExist, [F.DiskFileName]);
    end
    else
    begin
      if F.ArchiveFileName = '' then
        raise EZipError.CreateFmt(SErrMissingArchiveName, [I]);
      F.Size := F.Stream.Size;
      if F.Attributes = 0 then
{$IFDEF UNIX}
        F.Attributes := UNIX_FILE or UNIX_DEFAULT;
{$ELSE}
        F.Attributes := faArchive;
{$ENDIF}
    end;
  end;
end;

function TZipper.OpenInput(Item: TZipFileEntry): Boolean;
begin
  if Item.Stream <> nil then
    FInFile := Item.Stream
  else if Item.IsDirectory then
    FInFile := TStringStream.Create('')
  else
    FInFile := TFileStream.Create(Item.DiskFileName, fmOpenRead);
  Result := True;
  if Assigned(FOnStartFile) then
    FOnStartFile(Self, Item.ArchiveFileName);
end;

procedure TZipper.CloseInput(Item: TZipFileEntry);
begin
  if FInFile <> Item.Stream then
    FreeAndNil(FInFile)
  else
    FInFile := nil;
  DoEndOfFile;
end;

procedure TZipper.StartZipFile(Item: TZipFileEntry);
begin
  FillChar(LocalHdr, SizeOf(LocalHdr), 0);
  FillChar(LocalZip64Fld, SizeOf(LocalZip64Fld), 0);
  LocalHdr.Signature := LOCAL_FILE_HEADER_SIGNATURE;
  LocalHdr.Extract_Version_Reqd := 20;
  LocalHdr.Compress_Method := 1;
  DateTimeToZipDateTime(Item.DateTime, LocalHdr.Last_Mod_Date, LocalHdr.Last_Mod_Time);
  if Item.Size >= MAX32 then
  begin
    LocalHdr.Uncompressed_Size := MAX32;
    LocalZip64Fld.Original_Size := Item.Size;
  end
  else
    LocalHdr.Uncompressed_Size := Item.Size;
  if LocalZip64Fld.Original_Size > 0 then
    LocalHdr.Extra_Field_Length := EXT_SIZE + Z64FLD_SIZE;
end;

{ the local header written: the entry deflated (FZip holds it) unless it is empty or clnone, then stored;
  False when stored }
function TZipper.UpdateZipHeader(Item: TZipFileEntry; FZip: TStream; ACRC: LongWord; AMethod: Word;
  AZipVersionReqd: Word; AZipBitFlag: Word): Boolean;
var
  IsZip64: Boolean;
  ZFileName: RawByteString;
  W: ^TZipWritten;
  Big: Int64;
begin
  ZFileName := Item.ArchiveFileName;
  IsZip64 := False;
  if FUseLanguageEncoding then
    LocalHdr.Bit_Flag := LocalHdr.Bit_Flag or EFS_LANGUAGE_ENCODING_FLAG;
  LocalHdr.Filename_Length := Length(ZFileName);
  LocalHdr.Crc32 := ACRC;
  Big := LocalZip64Fld.Original_Size;
  if Big > 0 then
    Result := not (FZip.Size >= Big)
  else
    Result := LocalHdr.Uncompressed_Size > 0;
  if Item.CompressionLevel = clnone then
    Result := False;
  if not Result then
  begin
    LocalHdr.Compress_Method := 0;
    if LocalZip64Fld.Original_Size > 0 then
    begin
      IsZip64 := True;
      LocalHdr.Compressed_Size := MAX32;
      LocalZip64Fld.Compressed_Size := LocalZip64Fld.Original_Size;
    end
    else
    begin
      LocalHdr.Compressed_Size := LocalHdr.Uncompressed_Size;
      LocalZip64Fld.Compressed_Size := 0;
    end;
  end
  else
  begin
    LocalHdr.Compress_Method := AMethod;
    LocalHdr.Bit_Flag := LocalHdr.Bit_Flag or AZipBitFlag;
    if FZip.Size >= MAX32 then
    begin
      IsZip64 := True;
      LocalHdr.Compressed_Size := MAX32;
      LocalZip64Fld.Compressed_Size := FZip.Size;
    end
    else
    begin
      LocalHdr.Compressed_Size := FZip.Size;
      LocalZip64Fld.Compressed_Size := 0;
      if LocalZip64Fld.Original_Size > 0 then
        IsZip64 := True;
    end;
    if AZipVersionReqd > LocalHdr.Extract_Version_Reqd then
      LocalHdr.Extract_Version_Reqd := AZipVersionReqd;
  end;
  if IsZip64 and (LocalHdr.Extract_Version_Reqd < 45) then
    LocalHdr.Extract_Version_Reqd := 45;
  if IsZip64 then
    LocalHdr.Extra_Field_Length := EXT_SIZE + Z64FLD_SIZE;
  { kept for the central directory }
  if FWrittenCount >= Length(FWritten) then
    SetLength(FWritten, FWrittenCount * 2 + 8);
  W := @FWritten[FWrittenCount];
  Inc(FWrittenCount);
  W^.Hdr := LocalHdr;
  W^.Name := ZFileName;
  W^.Pos := FOutStream.Position;
  if IsZip64 then
    W^.Zip64 := LocalZip64Fld
  else
    FillChar(W^.Zip64, SizeOf(W^.Zip64), 0);
  WriteLFH(FOutStream, LocalHdr);
  if ZFileName <> '' then
    FOutStream.WriteBuffer(PChar(ZFileName)^, Length(ZFileName));
  if IsZip64 then
    WriteZip64Field(FOutStream, LocalZip64Fld);
end;

{ the central directory (a header for each entry written) and the end records, Zip64's when needed }
procedure TZipper.BuildZipDirectory;
var
  I: Integer;
  CenDirPos, HdrPos: Int64;
  IsZip64: Boolean;
  MinReqdVersion: Word;
  Fld: Zip64_Extended_Info_Field_Type;
  Zip64ECD: Zip64_End_of_Central_Dir_type;
  Zip64ECDL: Zip64_End_of_Central_Dir_Locator_type;
  ACount: Int64;
begin
  MinReqdVersion := 0;
  CenDirPos := FOutStream.Position;
  for I := 0 to FWrittenCount - 1 do
  begin
    LocalHdr := FWritten[I].Hdr;
    HdrPos := FWritten[I].Pos;
    IsZip64 := (LocalHdr.Compressed_Size = MAX32) or (LocalHdr.Uncompressed_Size = MAX32) or (HdrPos >= MAX32);
    if IsZip64 then
      Fld := FWritten[I].Zip64
    else
      FillChar(Fld, SizeOf(Fld), 0);
    FillChar(CentralHdr, SizeOf(CentralHdr), 0);
    CentralHdr.Signature := CENTRAL_FILE_HEADER_SIGNATURE;
    CentralHdr.MadeBy_Version := LocalHdr.Extract_Version_Reqd;
    if IsZip64 and (CentralHdr.MadeBy_Version < 45) then
      CentralHdr.MadeBy_Version := 45;
{$IFDEF UNIX}
  {$IFDEF DARWIN}
    CentralHdr.MadeBy_Version := CentralHdr.MadeBy_Version or (OS_OSX shl 8);
  {$ELSE}
    CentralHdr.MadeBy_Version := CentralHdr.MadeBy_Version or (OS_UNIX shl 8);
  {$ENDIF}
{$ENDIF}
    CentralHdr.Extract_Version_Reqd := LocalHdr.Extract_Version_Reqd;
    if IsZip64 and (CentralHdr.Extract_Version_Reqd < 45) then
      CentralHdr.Extract_Version_Reqd := 45;
    if CentralHdr.Extract_Version_Reqd > MinReqdVersion then
      MinReqdVersion := CentralHdr.Extract_Version_Reqd;
    CentralHdr.Bit_Flag := LocalHdr.Bit_Flag;
    CentralHdr.Compress_Method := LocalHdr.Compress_Method;
    CentralHdr.Last_Mod_Time := LocalHdr.Last_Mod_Time;
    CentralHdr.Last_Mod_Date := LocalHdr.Last_Mod_Date;
    CentralHdr.Crc32 := LocalHdr.Crc32;
    CentralHdr.Compressed_Size := LocalHdr.Compressed_Size;
    CentralHdr.Uncompressed_Size := LocalHdr.Uncompressed_Size;
    CentralHdr.Filename_Length := LocalHdr.Filename_Length;
{$IFDEF UNIX}
    CentralHdr.External_Attributes := FEntries[I].Attributes shl 16;
{$ELSE}
    CentralHdr.External_Attributes := FEntries[I].Attributes;
{$ENDIF}
    if HdrPos >= MAX32 then
    begin
      FZipFileNeedsZip64 := True;
      IsZip64 := True;
      CentralHdr.Local_Header_Offset := MAX32;
      Fld.Relative_Hdr_Offset := HdrPos;
    end
    else
      CentralHdr.Local_Header_Offset := HdrPos;
    if IsZip64 then
      CentralHdr.Extra_Field_Length := EXT_SIZE + Z64FLD_SIZE
    else
      CentralHdr.Extra_Field_Length := 0;
    WriteCFH(FOutStream, CentralHdr);
    if FWritten[I].Name <> '' then
      FOutStream.WriteBuffer(PChar(FWritten[I].Name)^, Length(FWritten[I].Name));
    if IsZip64 then
      WriteZip64Field(FOutStream, Fld);
  end;
  ACount := FWrittenCount;
  FillChar(EndHdr, SizeOf(EndHdr), 0);
  FillChar(Zip64ECD, SizeOf(Zip64ECD), 0);
  FillChar(Zip64ECDL, SizeOf(Zip64ECDL), 0);
  Zip64ECD.Signature := ZIP64_END_OF_CENTRAL_DIR_SIGNATURE;
  Zip64ECDL.Signature := ZIP64_END_OF_CENTRAL_DIR_LOCATOR_SIGNATURE;
  Zip64ECDL.Total_Disks := 1;
  EndHdr.Signature := END_OF_CENTRAL_DIR_SIGNATURE;
  Zip64ECD.Entries_This_Disk := ACount;
  Zip64ECD.Total_Entries := ACount;
  if ACount > $FFFF then
  begin
    FZipFileNeedsZip64 := True;
    EndHdr.Entries_This_Disk := $FFFF;
    EndHdr.Total_Entries := $FFFF;
  end
  else
  begin
    EndHdr.Entries_This_Disk := ACount;
    EndHdr.Total_Entries := ACount;
  end;
  Zip64ECD.Central_Dir_Size := FOutStream.Position - CenDirPos;
  if Zip64ECD.Central_Dir_Size > MAX32 then
  begin
    FZipFileNeedsZip64 := True;
    EndHdr.Central_Dir_Size := MAX32;
  end
  else
    EndHdr.Central_Dir_Size := Zip64ECD.Central_Dir_Size;
  Zip64ECD.Start_Disk_Offset := CenDirPos;
  if CenDirPos > MAX32 then
  begin
    FZipFileNeedsZip64 := True;
    EndHdr.Start_Disk_Offset := MAX32;
  end
  else
    EndHdr.Start_Disk_Offset := CenDirPos;
  EndHdr.ZipFile_Comment_Length := Length(FFileComment);
  if FZipFileNeedsZip64 then
  begin
    if MinReqdVersion < 45 then
      MinReqdVersion := 45;
    Zip64ECD.Extract_Version_Reqd := MinReqdVersion;
    Zip64ECD.Version_Made_By := MinReqdVersion;
    Zip64ECD.Record_Size := Z64ECD_SIZE - 12;
    Zip64ECDL.Central_Dir_Zip64_EOCD_Offset := FOutStream.Position;
    WriteZ64ECD(FOutStream, Zip64ECD);
    WriteZ64ECDL(FOutStream, Zip64ECDL);
  end;
  WriteECD(FOutStream, EndHdr);
  if FFileComment <> '' then
    FOutStream.WriteBuffer(PChar(FFileComment)^, Length(FFileComment));
end;

function TZipper.CreateCompressor(Item: TZipFileEntry; AInFile, AZipStream: TStream): TCompressor;
begin
  Result := TDeflater.Create(AInFile, AZipStream, FBufSize);
  TDeflater(Result).CompressionLevel := Item.CompressionLevel;
  FCurrentCompressor := Result;
end;

procedure TZipper.DoEndOfFile;
var
  ComprPct: Double;
  U, C: Int64;
begin
  if FZipFileNeedsZip64 and (LocalZip64Fld.Original_Size > 0) then
  begin
    U := LocalZip64Fld.Original_Size;
    C := LocalZip64Fld.Compressed_Size;
  end
  else
  begin
    U := LocalHdr.Uncompressed_Size;
    C := LocalHdr.Compressed_Size;
  end;
  if U > 0 then
    ComprPct := (100.0 * (U - C)) / U
  else
    ComprPct := 0;
  if Assigned(FOnEndOfFile) then
    FOnEndOfFile(Self, ComprPct);
end;

{ one entry: compressed into memory (or a temporary file beside the zip when bigger than InMemSize), then its
  header and the compressed data, or the data itself when stored }
procedure TZipper.ZipOneFile(Item: TZipFileEntry);
var
  CRC: LongWord;
  ZMethod, ZVersionReqd, ZBitFlag: Word;
  ZipStream: TStream;
  TmpFileName, Start: string;
  I: Integer;
  C: TCompressor;
begin
  TmpFileName := '';
  OpenInput(Item);
  try
    StartZipFile(Item);
    if FInFile.Size <= FInMemSize then
      ZipStream := TMemoryStream.Create
    else
    begin
      Start := ChangeFileExt(FFileName, '');
      I := 0;
      repeat
        TmpFileName := Format('%s%.5d.tmp', [Start, I]);
        Inc(I);
      until not FileExists(TmpFileName);
      ZipStream := TFileStream.Create(TmpFileName, fmCreate);
    end;
    try
      C := CreateCompressor(Item, FInFile, ZipStream);
      try
        C.OnProgress := FOnProgress;
        C.OnPercent := FOnPercent;
        C.Compress;
        CRC := C.Crc32Val;
        ZMethod := C.ZipID;
        ZVersionReqd := C.ZipVersionReqd;
        ZBitFlag := C.ZipBitFlag;
      finally
        FCurrentCompressor := nil;
        C.Free;
      end;
      if UpdateZipHeader(Item, ZipStream, CRC, ZMethod, ZVersionReqd, ZBitFlag) then
        FOutStream.CopyFrom(ZipStream, 0)
      else
      begin
        FInFile.Seek(0, soBeginning);
        if FInFile.Size > 0 then
          FOutStream.CopyFrom(FInFile, FInFile.Size);
      end;
    finally
      ZipStream.Free;
      if TmpFileName <> '' then
        DeleteFile(TmpFileName);
    end;
  finally
    CloseInput(Item);
  end;
end;

procedure TZipper.SaveToStream(AStream: TStream);
var
  I: Integer;
begin
  FTerminated := False;
  FOutStream := AStream;
  if CheckEntries = 0 then
    Exit;
  FZipping := True;
  FWrittenCount := 0;
  SetLength(FWritten, 0);
  try
    GetFileInfo;
    I := 0;
    while (I < FEntries.Count) and not Terminated do
    begin
      ZipOneFile(FEntries[I]);
      Inc(I);
    end;
    if (FEntries.Count > 0) and not Terminated then
      BuildZipDirectory;
  finally
    FZipping := False;
    SetLength(FWritten, 0);
    FWrittenCount := 0;
    { the entries CheckEntries added from Files taken away again }
    for I := 0 to FFiles.Count - 1 do
      FEntries.Delete(FEntries.Count - 1);
  end;
end;

procedure TZipper.SaveToFile(const AFileName: RawByteString);
var
  S: TFileStream;
begin
  FFileName := AFileName;
  S := TFileStream.Create(FFileName, fmCreate);
  try
    SaveToStream(S);
  finally
    S.Free;
  end;
end;

procedure TZipper.ZipAllFiles;
begin
  SaveToFile(FileName);
end;

procedure TZipper.ZipFile(const aFileToBeZipped: RawByteString);
begin
  ZipFiles([aFileToBeZipped]);
end;

procedure TZipper.ZipFile(const AZipFileName, aFileToBeZipped: RawByteString);
begin
  FileName := AZipFileName;
  ZipFile(aFileToBeZipped);
end;

procedure TZipper.ZipFiles(const AZipFileName: RawByteString; FileList: TStrings);
begin
  FFileName := AZipFileName;
  ZipFiles(FileList);
end;

procedure TZipper.ZipFiles(const AZipFileName: RawByteString; const FileList: array of RawByteString);
begin
  FileName := AZipFileName;
  ZipFiles(FileList);
end;

procedure TZipper.ZipFiles(const aFileList: array of RawByteString);
var
  L: TStringList;
  I: Integer;
begin
  L := TStringList.Create;
  try
    for I := 0 to High(aFileList) do
      L.Add(aFileList[I]);
    ZipFiles(L);
  finally
    L.Free;
  end;
end;

procedure TZipper.ZipFiles(FileList: TStrings);
begin
  FFiles.Assign(FileList);
  ZipAllFiles;
end;

procedure TZipper.ZipFiles(const AZipFileName: RawByteString; Entries: TZipFileEntries);
begin
  FFileName := AZipFileName;
  ZipFiles(Entries);
end;

procedure TZipper.ZipFiles(Entries: TZipFileEntries);
begin
  FEntries.Assign(Entries);
  ZipAllFiles;
end;

class procedure TZipper.Zip(const AZipFileName: RawByteString; const aFileToBeZipped: RawByteString);
var
  Z: TZipper;
begin
  Z := Create;
  try
    Z.ZipFile(AZipFileName, aFileToBeZipped);
  finally
    Z.Free;
  end;
end;

class procedure TZipper.Zip(const AZipFileName: RawByteString; aFileList: array of RawByteString);
var
  Z: TZipper;
begin
  Z := Create;
  try
    Z.ZipFiles(AZipFileName, aFileList);
  finally
    Z.Free;
  end;
end;

class procedure TZipper.Zip(const AZipFileName: RawByteString; aFileList: TStrings);
var
  Z: TZipper;
begin
  Z := Create;
  try
    Z.ZipFiles(AZipFileName, aFileList);
  finally
    Z.Free;
  end;
end;

{ ---- TUnZipper ---- }

constructor TUnZipper.Create;
begin
  inherited Create;
  FBufSize := DefaultBufSize;
  FFiles := TStringList.Create;
  TStringList(FFiles).Sorted := True;
  FEntries := TFullZipFileEntries.Create(TFullZipFileEntry);
  FOnPercent := 1;
end;

destructor TUnZipper.Destroy;
begin
  Clear;
  FreeAndNil(FFiles);
  FreeAndNil(FEntries);
  inherited Destroy;
end;

procedure TUnZipper.Clear;
begin
  FFiles.Clear;
  FEntries.Clear;
end;

procedure TUnZipper.Terminate;
begin
  FTerminated := True;
  if Assigned(FCurrentDecompressor) then
    FCurrentDecompressor.Terminate;
end;

procedure TUnZipper.SetBufSize(Value: LongWord);
begin
  if FUnZipping then
    raise EZipError.Create(SErrBufsizeChange);
  if Value >= DefaultBufSize then
    FBufSize := Value;
end;

procedure TUnZipper.SetFileName(Value: RawByteString);
begin
  if FUnZipping then
    raise EZipError.Create(SErrFileChange);
  FFileName := Value;
end;

procedure TUnZipper.SetOutputPath(Value: RawByteString);
begin
  if FUnZipping then
    raise EZipError.Create(SErrFileChange);
  FOutputPath := Value;
  if (FOutputPath <> '') and (FOutputPath[Length(FOutputPath)] <> DirectorySeparator) then
    FOutputPath := FOutputPath + DirectorySeparator;
end;

procedure TUnZipper.OpenInput;
begin
  if Assigned(FOnOpenInputStream) then
    FOnOpenInputStream(Self, FZipStream);
  if FZipStream = nil then
    FZipStream := TFileStream.Create(FFileName, fmOpenRead or fmShareDenyWrite);
end;

procedure TUnZipper.CloseInput;
begin
  if Assigned(FOnCloseInputStream) then
    FOnCloseInputStream(Self, FZipStream);
  FreeAndNil(FZipStream);
end;

{ where an entry goes: the program's stream (OnCreateStream), else a file (its folders made) }
function TUnZipper.OpenOutput(OutFileName: RawByteString; out OutStream: TStream; Item: TFullZipFileEntry): Boolean;
var
  Path: RawByteString;
begin
  Path := ExtractFilePath(OutFileName);
  OutStream := nil;
  if Assigned(FOnCreateStream) then
    FOnCreateStream(Self, OutStream, Item);
  if (OutStream = nil) and not Item.IsDirectory then
  begin
    if Path <> '' then
      ForceDirectories(Path);
    OutStream := TFileStream.Create(OutFileName, fmCreate);
  end;
  Result := True;
  if Assigned(FOnStartFile) then
    FOnStartFile(Self, OutFileName);
end;

procedure TUnZipper.CloseOutput(Item: TFullZipFileEntry; var OutStream: TStream);
begin
  if Assigned(FOnDoneStream) then
  begin
    FOnDoneStream(Self, OutStream, Item);
    OutStream := nil;
  end
  else if Assigned(OutStream) then
    FreeAndNil(OutStream);
  DoEndOfFile;
end;

{ the extra fields after a header's name: Zip64's sizes and offset, Info-ZIP's UTF-8 name }
procedure ReadExtras(S: TStream; Len: Word; const Name: RawByteString; USize, CSize, Offset: LongWord;
  var Z64: Zip64_Extended_Info_Field_Type; var Found64: Boolean; var UName: RawByteString);
var
  Start: Int64;
  E: Extensible_Data_Field_Header_Type;
  B: TByteBuf;
  U: RawByteString;
begin
  Start := S.Position;
  while S.Position + EXT_SIZE <= Start + Len do
  begin
    ReadExtHdr(S, E);
    if E.Header_ID = ZIP64_HEADER_ID then
    begin
      ReadZip64Field(S, E.Data_Size, USize, CSize, Offset, Z64);
      Found64 := True;
    end
    else if (E.Header_ID = INFOZIP_UNICODE_PATH_ID) and (E.Data_Size >= 5) then
    begin
      S.ReadBuffer(B, 5);
      if (B[0] = 1) and (Get32(B, 1) = CRC32Str(Name)) then
      begin
        SetLength(U, E.Data_Size - 5);
        if U <> '' then
          S.ReadBuffer(U[1], Length(U));
        UName := U;
      end
      else
        S.Seek(E.Data_Size - 5, soCurrent);
    end
    else
      S.Seek(E.Data_Size, soCurrent);
  end;
  S.Seek(Start + Len, soBeginning);
end;

function ReadName(S: TStream; Len: Word): RawByteString;
begin
  SetLength(Result, Len);
  if Len > 0 then
    S.ReadBuffer(Result[1], Len);
end;

{ an entry's local header (the data follows it); AMethod its compression method }
procedure TUnZipper.ReadZipHeader(Item: TFullZipFileEntry; out AMethod: Word);
var
  S, U: RawByteString;
  D: TDateTime;
  Found64: Boolean;
begin
  FZipStream.Seek(Item.HdrPos, soBeginning);
  ReadLFH(FZipStream, LocalHdr);
  FillChar(LocalZip64Fld, SizeOf(LocalZip64Fld), 0);
  Item.FBitFlags := LocalHdr.Bit_Flag;
  S := ReadName(FZipStream, LocalHdr.Filename_Length);
  Item.ArchiveFileName := S;
  Item.DiskFileName := S;
  U := '';
  Found64 := False;
  if LocalHdr.Extra_Field_Length > 0 then
    ReadExtras(FZipStream, LocalHdr.Extra_Field_Length, S, LocalHdr.Uncompressed_Size, LocalHdr.Compressed_Size, 0,
      LocalZip64Fld, Found64, U);
  if U <> '' then
  begin
    Item.UTF8ArchiveFileName := U;
    Item.UTF8DiskFileName := U;
  end;
  if (LocalHdr.Uncompressed_Size = MAX32) and (LocalZip64Fld.Original_Size > 0) then
    Item.Size := LocalZip64Fld.Original_Size
  else
    Item.Size := LocalHdr.Uncompressed_Size;
  ZipDateTimeToDateTime(LocalHdr.Last_Mod_Date, LocalHdr.Last_Mod_Time, D);
  Item.DateTime := D;
  if LocalHdr.Crc32 <> 0 then
    Item.CRC32 := LocalHdr.Crc32;
  AMethod := LocalHdr.Compress_Method;
end;

{ the end of central directory record, found from the end of the file (a comment may follow it), and Zip64's
  records before it if there are any; positions 0 when not found }
procedure TUnZipper.FindEndHeaders(out AEndHdr: End_of_Central_Dir_Type; out AEndHdrPos: Int64;
  out AEndZip64Hdr: Zip64_End_of_Central_Dir_type; out AEndZip64HdrPos: Int64);
var
  Size, Start: Int64;
  Buf: array of Byte;
  N, I: Integer;
  B: TByteBuf;
  Loc: Zip64_End_of_Central_Dir_Locator_type;
  C: RawByteString;
begin
  FillChar(AEndHdr, SizeOf(AEndHdr), 0);
  FillChar(AEndZip64Hdr, SizeOf(AEndZip64Hdr), 0);
  AEndHdrPos := 0;
  AEndZip64HdrPos := 0;
  FFileComment := '';
  Size := FZipStream.Size;
  if Size < ECD_SIZE then
    Exit;
  { the last 64 KB and a bit: a comment is at most 65535 bytes }
  N := 65536 + ECD_SIZE + 128;
  if N > Size then
    N := Size;
  Start := Size - N;
  SetLength(Buf, N);
  FZipStream.Seek(Start, soBeginning);
  FZipStream.ReadBuffer(Buf[0], N);
  for I := N - ECD_SIZE downto 0 do
    if (Buf[I] = $50) and (Buf[I + 1] = $4B) and (Buf[I + 2] = 5) and (Buf[I + 3] = 6) then
    begin
      Move(Buf[I], B, ECD_SIZE);
      DecodeECD(B, AEndHdr);
      if I + ECD_SIZE + AEndHdr.ZipFile_Comment_Length <= N then
      begin
        AEndHdrPos := Start + I;
        SetLength(C, AEndHdr.ZipFile_Comment_Length);
        if C <> '' then
          Move(Buf[I + ECD_SIZE], C[1], Length(C));
        FFileComment := C;
        Break;
      end;
    end;
  if AEndHdrPos = 0 then
  begin
    FillChar(AEndHdr, SizeOf(AEndHdr), 0);
    Exit;
  end;
  if AEndHdrPos >= Z64ECDL_SIZE then
  begin
    FZipStream.Seek(AEndHdrPos - Z64ECDL_SIZE, soBeginning);
    ReadZ64ECDL(FZipStream, Loc);
    if Loc.Signature = ZIP64_END_OF_CENTRAL_DIR_LOCATOR_SIGNATURE then
    begin
      AEndZip64HdrPos := Loc.Central_Dir_Zip64_EOCD_Offset;
      if AEndZip64HdrPos < 0 then
        raise EZipError.CreateFmt(SErrPosTooLarge, [AEndZip64HdrPos, High(Int64)]);
      FZipStream.Seek(AEndZip64HdrPos, soBeginning);
      ReadZ64ECD(FZipStream, AEndZip64Hdr);
      if AEndZip64Hdr.Signature <> ZIP64_END_OF_CENTRAL_DIR_SIGNATURE then
      begin
        AEndHdrPos := 0;
        FillChar(AEndHdr, SizeOf(AEndHdr), 0);
        AEndZip64HdrPos := 0;
        FillChar(AEndZip64Hdr, SizeOf(AEndZip64Hdr), 0);
      end;
    end;
  end;
end;

{ Entries from the central directory }
procedure TUnZipper.ReadZipDirectory;
var
  EndHdr: End_of_Central_Dir_Type;
  EndZip64Hdr: Zip64_End_of_Central_Dir_type;
  EndHdrPos, EndZip64HdrPos, CenDirPos: Int64;
  EntriesThisDisk: Int64;
  I: Integer;
  NewNode: TFullZipFileEntry;
  D: TDateTime;
  S, U: RawByteString;
  Z64: Zip64_Extended_Info_Field_Type;
  Found64: Boolean;
  Big: Int64;
begin
  FindEndHeaders(EndHdr, EndHdrPos, EndZip64Hdr, EndZip64HdrPos);
  if EndHdrPos = 0 then
    raise EZipError.CreateFmt(SErrCorruptZIP, [FileName]);
  if (EndZip64HdrPos > 0) and (EndZip64Hdr.Start_Disk_Offset > 0) then
  begin
    CenDirPos := EndZip64Hdr.Start_Disk_Offset;
    if CenDirPos < 0 then
      raise EZipError.CreateFmt(SErrPosTooLarge, [CenDirPos, High(Int64)]);
  end
  else
    CenDirPos := EndHdr.Start_Disk_Offset;
  FZipStream.Seek(CenDirPos, soBeginning);
  FEntries.Clear;
  if (EndZip64HdrPos > 0) and (EndZip64Hdr.Entries_This_Disk > 0) then
  begin
    EntriesThisDisk := EndZip64Hdr.Entries_This_Disk;
    if EndZip64Hdr.Entries_This_Disk <> EndZip64Hdr.Total_Entries then
      raise EZipError.Create(SErrUnsupportedMultipleDisksCD);
  end
  else
  begin
    EntriesThisDisk := EndHdr.Entries_This_Disk;
    if EndHdr.Entries_This_Disk <> EndHdr.Total_Entries then
      raise EZipError.Create(SErrUnsupportedMultipleDisksCD);
  end;
  if EntriesThisDisk > MaxInt then
    raise EZipError.CreateFmt(SErrMaxEntries, [EntriesThisDisk, MaxInt]);
  for I := 0 to Integer(EntriesThisDisk) - 1 do
  begin
    ReadCFH(FZipStream, CentralHdr);
    if CentralHdr.Signature <> CENTRAL_FILE_HEADER_SIGNATURE then
      raise EZipError.CreateFmt(SErrCorruptZIP, [FileName]);
    NewNode := TFullZipFileEntry(FEntries.Add);
    NewNode.HdrPos := CentralHdr.Local_Header_Offset;
    NewNode.FBitFlags := CentralHdr.Bit_Flag;
    NewNode.FCompressMethod := CentralHdr.Compress_Method;
    S := ReadName(FZipStream, CentralHdr.Filename_Length);
    NewNode.ArchiveFileName := S;
    NewNode.Size := CentralHdr.Uncompressed_Size;
    NewNode.FCompressedSize := CentralHdr.Compressed_Size;
    NewNode.CRC32 := CentralHdr.Crc32;
    NewNode.OS := CentralHdr.MadeBy_Version shr 8;
    if NewNode.OS = OS_UNIX then
      NewNode.Attributes := CentralHdr.External_Attributes shr 16
    else
      NewNode.Attributes := CentralHdr.External_Attributes;
    ZipDateTimeToDateTime(CentralHdr.Last_Mod_Date, CentralHdr.Last_Mod_Time, D);
    NewNode.DateTime := D;
    if CentralHdr.Extra_Field_Length > 0 then
    begin
      FillChar(Z64, SizeOf(Z64), 0);
      Found64 := False;
      U := '';
      ReadExtras(FZipStream, CentralHdr.Extra_Field_Length, S, CentralHdr.Uncompressed_Size,
        CentralHdr.Compressed_Size, CentralHdr.Local_Header_Offset, Z64, Found64, U);
      if Found64 then
      begin
        if Z64.Compressed_Size > 0 then
          NewNode.FCompressedSize := Z64.Compressed_Size;
        if Z64.Original_Size > 0 then
          NewNode.Size := Z64.Original_Size;
        if Z64.Relative_Hdr_Offset <> 0 then
        begin
          Big := Z64.Relative_Hdr_Offset;
          if Big < 0 then
            raise EZipError.CreateFmt(SErrPosTooLarge, [Big, High(Int64)]);
          NewNode.HdrPos := Big;
        end;
      end;
      if U <> '' then
        NewNode.UTF8ArchiveFileName := U;
    end;
    if CentralHdr.File_Comment_Length > 0 then
      FZipStream.Seek(CentralHdr.File_Comment_Length, soCurrent);
  end;
end;

function TUnZipper.CreateDeCompressor(Item: TZipFileEntry; AMethod: Word; AZipFile, AOutFile: TStream):
  TDeCompressor;
begin
  case AMethod of
    8: Result := TInflater.Create(AZipFile, AOutFile, FBufSize);
  else
    raise EZipError.CreateFmt(SErrUnsupportedCompressionFormat, [AMethod]);
  end;
  FCurrentDecompressor := Result;
end;

{ one entry's data (the zip stream at it) into Dest: stored ones copied, deflated ones inflated and their CRC-32
  checked }
procedure UnzipData(Z: TUnZipper; Item: TFullZipFileEntry; ZMethod: Word; Dest: TStream);
var
  D: TDeCompressor;
begin
  if ZMethod = 0 then
  begin
    if Z.LocalHdr.Compressed_Size <> 0 then
    begin
      if Z.LocalZip64Fld.Compressed_Size > 0 then
        Dest.CopyFrom(Z.FZipStream, Z.LocalZip64Fld.Compressed_Size)
      else
        Dest.CopyFrom(Z.FZipStream, Z.LocalHdr.Compressed_Size);
    end;
    Exit;
  end;
  D := Z.CreateDeCompressor(Item, ZMethod, Z.FZipStream, Dest);
  try
    D.FTotPos := Z.FTotPos;
    D.FTotSize := Z.FTotSize;
    D.OnProgress := Z.FOnProgress;
    D.OnProgressEx := Z.FOnProgressEx;
    D.OnPercent := Z.FOnPercent;
    D.DeCompress;
    Z.FTotPos := D.FTotPos;
    if Item.CRC32 <> D.Crc32Val then
      raise EZipError.CreateFmt(SErrInvalidCRC, [Item.ArchiveFileName]);
  finally
    Z.FCurrentDecompressor := nil;
    D.Free;
  end;
end;

procedure TUnZipper.UnZipOneFile(Item: TFullZipFileEntry);
var
  ZMethod: Word;
  OutputFileName: RawByteString;
  OutStream: TStream;
  IsCustomStream: Boolean;
begin
  ReadZipHeader(Item, ZMethod);
  if Item.BitFlags and 1 <> 0 then
    raise EZipError.CreateFmt(SErrEncryptionNotSupported, [Item.ArchiveFileName]);
  if Item.BitFlags and (1 shl 5) <> 0 then
    raise EZipError.CreateFmt(SErrPatchSetNotSupported, [Item.ArchiveFileName]);
  IsCustomStream := Assigned(FOnCreateStream);
  { the file's name on this system }
  if UseUTF8 then
    OutputFileName := Item.UTF8DiskFileName
  else
    OutputFileName := Item.DiskFileName;
  if DirectorySeparator <> '/' then
    OutputFileName := StringReplace(OutputFileName, '/', DirectorySeparator, [rfReplaceAll]);
  if not IsCustomStream then
  begin
    if Flat then
      OutputFileName := ExtractFileName(OutputFileName);
    if FOutputPath <> '' then
      OutputFileName := FOutputPath + OutputFileName;
  end;
  OutStream := nil;
  if IsCustomStream then
  begin
    try
      OpenOutput(OutputFileName, OutStream, Item);
      if not Item.IsLink and not Item.IsDirectory then
        UnzipData(Self, Item, ZMethod, OutStream);
    finally
      CloseOutput(Item, OutStream);
    end;
  end
  else if Item.IsDirectory then
  begin
    if not Flat then
      ForceDirectories(OutputFileName);
  end
  else
  begin
    { (a symbolic link becomes a file holding the link's target) }
    try
      OpenOutput(OutputFileName, OutStream, Item);
      UnzipData(Self, Item, ZMethod, OutStream);
    finally
      CloseOutput(Item, OutStream);
    end;
  end;
end;

function TUnZipper.IsMatch(I: TFullZipFileEntry): Boolean;
begin
  if UseUTF8 then
    Result := FFiles.IndexOf(I.UTF8ArchiveFileName) <> -1
  else
    Result := FFiles.IndexOf(I.ArchiveFileName) <> -1;
end;

function TUnZipper.CalcTotalSize(AllFiles: Boolean): Int64;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to FEntries.Count - 1 do
    if AllFiles or IsMatch(FEntries[I]) then
      Result := Result + FEntries[I].Size;
end;

procedure TUnZipper.UnZipAllFiles;
var
  I: Integer;
  AllFiles: Boolean;
begin
  FTerminated := False;
  FUnZipping := True;
  try
    AllFiles := FFiles.Count = 0;
    OpenInput;
    try
      ReadZipDirectory;
      FTotPos := 0;
      FTotSize := CalcTotalSize(AllFiles);
      I := 0;
      while (I < FEntries.Count) and not Terminated do
      begin
        if AllFiles or IsMatch(FEntries[I]) then
          UnZipOneFile(FEntries[I]);
        Inc(I);
      end;
      if Assigned(FOnProgressEx) and not Terminated then
        FOnProgressEx(Self, FTotPos, FTotSize);
    finally
      CloseInput;
    end;
  finally
    FUnZipping := False;
  end;
end;

procedure TUnZipper.UnZipAllFiles(const AZipFileName: RawByteString);
begin
  FFileName := AZipFileName;
  UnZipAllFiles;
end;

procedure TUnZipper.UnZipFile(const aExtractFileName: RawByteString);
begin
  UnZipFile(FFileName, aExtractFileName);
end;

procedure TUnZipper.UnZipFile(const AZipFileName, aExtractFileName: RawByteString);
var
  L: TStringList;
begin
  FFileName := AZipFileName;
  L := TStringList.Create;
  try
    L.Add(aExtractFileName);
    UnZipFiles(L);
  finally
    L.Free;
  end;
end;

procedure TUnZipper.UnZipFiles(const AZipFileName: RawByteString; FileList: TStrings);
begin
  FFileName := AZipFileName;
  UnZipFiles(FileList);
end;

procedure TUnZipper.UnZipFiles(const AZipFileName: RawByteString; aFileList: array of RawByteString);
var
  L: TStringList;
  I: Integer;
begin
  L := TStringList.Create;
  try
    for I := 0 to High(aFileList) do
      L.Add(aFileList[I]);
    UnZipFiles(AZipFileName, L);
  finally
    L.Free;
  end;
end;

procedure TUnZipper.UnZipFiles(aFileList: TStrings);
begin
  FFiles.Assign(aFileList);
  UnZipAllFiles;
end;

class procedure TUnZipper.Unzip(const AZipFileName: RawByteString);
var
  U: TUnZipper;
begin
  U := Create;
  try
    U.FileName := AZipFileName;
    U.UnZipAllFiles;
  finally
    U.Free;
  end;
end;

class procedure TUnZipper.Unzip(const AZipFileName: RawByteString; aExtractFileName: RawByteString);
var
  U: TUnZipper;
begin
  U := Create;
  try
    U.UnZipFile(AZipFileName, aExtractFileName);
  finally
    U.Free;
  end;
end;

class procedure TUnZipper.Unzip(const AZipFileName: RawByteString; aFileList: array of RawByteString);
var
  U: TUnZipper;
begin
  U := Create;
  try
    U.UnZipFiles(AZipFileName, aFileList);
  finally
    U.Free;
  end;
end;

class procedure TUnZipper.Unzip(const AZipFileName: RawByteString; aFileList: TStrings);
var
  U: TUnZipper;
begin
  U := Create;
  try
    U.UnZipFiles(AZipFileName, aFileList);
  finally
    U.Free;
  end;
end;

procedure TUnZipper.DoEndOfFile;
var
  ComprPct: Double;
  Uncompressed, Compressed: Int64;
begin
  if LocalZip64Fld.Original_Size > 0 then
    Uncompressed := LocalZip64Fld.Original_Size
  else
    Uncompressed := LocalHdr.Uncompressed_Size;
  if LocalZip64Fld.Compressed_Size > 0 then
    Compressed := LocalZip64Fld.Compressed_Size
  else
    Compressed := LocalHdr.Compressed_Size;
  if (Compressed > 0) and (Uncompressed > 0) then
    ComprPct := (100.0 * (Uncompressed - Compressed)) / Uncompressed
  else
    ComprPct := 0;
  if Assigned(FOnEndOfFile) then
    FOnEndOfFile(Self, ComprPct);
end;

procedure TUnZipper.Examine;
begin
  if not Assigned(FOnOpenInputStream) and (FFileName = '') then
    raise EZipError.Create(SErrNoFileName);
  OpenInput;
  if FZipStream = nil then
    raise EZipError.Create(SErrNoStream);
  try
    ReadZipDirectory;
  finally
    CloseInput;
  end;
end;

end.
