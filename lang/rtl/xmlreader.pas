unit xmlreader;

{ gxPascal's RTL: Free Pascal's xmlreader unit -- the types that go with reading XML: the error, where the text comes
  from, the options.

  Not here: TXMLReader (reading a document piece by piece); xmlread's functions read it into a TXMLDocument. }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, SysUtils, xmlutils;

type
  TErrorSeverity = (esWarning, esError, esFatal);

  { esFatal: the text is no XML. esError: it is not valid (it does not keep to its DTD; TXMLReaderSettings.Validate) }
  EXMLReadError = class(Exception)
  private
    FSeverity: TErrorSeverity;
    FErrorMessage: string;
    FLine: Integer;
    FLinePos: Integer;
  public
    constructor Create(Sev: TErrorSeverity; const AMsg: string; ALine, ALinePos: Integer; const Uri: string); overload;
    constructor Create(const AMsg: string); overload;
    property Severity: TErrorSeverity read FSeverity;
    property ErrorMessage: string read FErrorMessage;       { Message has the place too }
    property Line: Integer read FLine;
    property LinePos: Integer read FLinePos;                { in 16-bit units, from 1 }
  end;

  TXMLErrorEvent = procedure(E: EXMLReadError) of object;

  TXMLReadState = (rsInitial, rsInteractive, rsError, rsEndOfFile, rsClosed);

  { the text: a stream (it stays yours), a string (its bytes, as in a file), or SystemID: the address of a file }
  TXMLInputSource = class(TObject)
  private
    FStream: TStream;
    FStringData: string;
    FBaseURI: XMLString;
    FSystemID: XMLString;
    FPublicID: XMLString;
  public
    constructor Create(AStream: TStream); overload;
    constructor Create(const AStringData: string); overload;
    property Stream: TStream read FStream;
    property StringData: string read FStringData;
    property BaseURI: XMLString read FBaseURI write FBaseURI;
    property SystemID: XMLString read FSystemID write FSystemID;
    property PublicID: XMLString read FPublicID write FPublicID;
  end;

  TConformanceLevel = (clAuto, clFragment, clDocument);

  TXMLReaderSettings = class(TObject)
  private
    FNameTable: THashTable;
    FValidate: Boolean;
    FPreserveWhitespace: Boolean;
    FExpandEntities: Boolean;
    FIgnoreComments: Boolean;
    FCDSectionsAsText: Boolean;
    FNamespaces: Boolean;
    FDisallowDoctype: Boolean;
    FCanonical: Boolean;
    FMaxChars: Cardinal;
    FOnError: TXMLErrorEvent;
    FConformance: TConformanceLevel;
    function GetCanonical: Boolean;
    procedure SetCanonical(AValue: Boolean);
  public
    property NameTable: THashTable read FNameTable write FNameTable;                 { (not used here) }
    { OnError is told what does not keep to the DTD }
    property Validate: Boolean read FValidate write FValidate;
    { False: no text nodes that are only blanks, no blanks after a start tag }
    property PreserveWhitespace: Boolean read FPreserveWhitespace write FPreserveWhitespace;
    { False: a TDOMEntityReference for &name; }
    property ExpandEntities: Boolean read FExpandEntities write FExpandEntities;
    property IgnoreComments: Boolean read FIgnoreComments write FIgnoreComments;
    property CDSectionsAsText: Boolean read FCDSectionsAsText write FCDSectionsAsText;
    property Namespaces: Boolean read FNamespaces write FNamespaces;
    property DisallowDoctype: Boolean read FDisallowDoctype write FDisallowDoctype;
    { 0: any; more characters, those of the entities too, are an error }
    property MaxChars: Cardinal read FMaxChars write FMaxChars;
    { as the canonical form of XML wants the tree }
    property CanonicalForm: Boolean read GetCanonical write SetCanonical;
    property OnError: TXMLErrorEvent read FOnError write FOnError;
    property ConformanceLevel: TConformanceLevel read FConformance write FConformance;
  end;

implementation

constructor EXMLReadError.Create(Sev: TErrorSeverity; const AMsg: string; ALine, ALinePos: Integer; const Uri: string);
begin
  inherited CreateFmt('In ''%s'' (line %d pos %d): %s', [Uri, ALine, ALinePos, AMsg]);
  FSeverity := Sev;
  FErrorMessage := AMsg;
  FLine := ALine;
  FLinePos := ALinePos;
end;

constructor EXMLReadError.Create(const AMsg: string);
begin
  inherited Create(AMsg);
  FSeverity := esFatal;
  FErrorMessage := AMsg;
end;

constructor TXMLInputSource.Create(AStream: TStream);
begin
  inherited Create;
  FStream := AStream;
end;

constructor TXMLInputSource.Create(const AStringData: string);
begin
  inherited Create;
  FStringData := AStringData;
end;

function TXMLReaderSettings.GetCanonical: Boolean;
begin
  Result := FCanonical and FExpandEntities and FCDSectionsAsText and FNamespaces and FPreserveWhitespace;
end;

procedure TXMLReaderSettings.SetCanonical(AValue: Boolean);
begin
  FCanonical := AValue;
  if not AValue then
    Exit;
  FExpandEntities := True;
  FCDSectionsAsText := True;
  FNamespaces := True;
  FPreserveWhitespace := True;
end;

end.
