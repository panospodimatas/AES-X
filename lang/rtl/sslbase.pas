unit sslbase;

{ gxPascal's RTL: Free Pascal's SSLBase unit -- what a TLS connection is given: certificates and keys, in files or in
  memory. Left out: making certificates (TX509Certificate). Written from Free Pascal's declarations. }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, SysUtils;

type
  { stAny: what the system thinks best, TLS 1.2 at least. SSL 2 and 3 are broken, and no system has them any more }
  TSSLType = (stAny, stSSLv2, stSSLv3, stTLSv1, stTLSv1_1, stTLSv1_2, stTLSv1_3);

  { A certificate or key: a file's name, or (first) the bytes themselves }
  TSSLData = class(TPersistent)
  private
    FFileName: string;
    FValue: TBytes;
  public
    function Empty: Boolean;
    procedure Assign(Source: TPersistent); override;
    property FileName: string read FFileName write FFileName;
    property Value: TBytes read FValue write FValue;
  end;

const
  SSLDataCount = 4;             { (from 0) }
  StrDataCount = 2;

type
  TCertificateData = class(TPersistent)
  private
    FStrData: array[0..StrDataCount] of string;
    FCertData: array[0..SSLDataCount] of TSSLData;
    function GetSSLData(AIndex: Integer): TSSLData;
    procedure SetSSLData(AIndex: Integer; AValue: TSSLData);
    function GetString(AIndex: Integer): string;
    procedure SetString(AIndex: Integer; AValue: string);
  public
    constructor Create;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    function NeedCertificateData: Boolean;
  published
    property KeyPassword: string index 0 read GetString write SetString;
    { OpenSSL's names; Windows has its own list }
    property CipherList: string index 1 read GetString write SetString;
    property HostName: string index 2 read GetString write SetString;
    property Certificate: TSSLData index 0 read GetSSLData write SetSSLData;
    { Trusted besides the system's: PEM (any number in one file) or DER }
    property TrustedCertificate: TSSLData index 1 read GetSSLData write SetSSLData;
    property PrivateKey: TSSLData index 2 read GetSSLData write SetSSLData;
    property PFX: TSSLData index 3 read GetSSLData write SetSSLData;
    property CertCA: TSSLData index 4 read GetSSLData write SetSSLData;
  end;

implementation

{ ---- TSSLData ---- }

function TSSLData.Empty: Boolean;
begin
  Result := (FFileName = '') and (Length(FValue) = 0);
end;

procedure TSSLData.Assign(Source: TPersistent);
begin
  if Source is TSSLData then
  begin
    FFileName := TSSLData(Source).FFileName;
    FValue := TSSLData(Source).FValue;
  end
  else
    inherited Assign(Source);
end;

{ ---- TCertificateData ---- }

constructor TCertificateData.Create;
var
  I: Integer;
begin
  inherited Create;
  CipherList := 'DEFAULT';
  HostName := 'localhost';
  for I := 0 to SSLDataCount do
    FCertData[I] := TSSLData.Create;
end;

destructor TCertificateData.Destroy;
var
  I: Integer;
begin
  for I := 0 to SSLDataCount do
    FreeAndNil(FCertData[I]);
  inherited Destroy;
end;

procedure TCertificateData.Assign(Source: TPersistent);
var
  From: TCertificateData;
  I: Integer;
begin
  if Source is TCertificateData then
  begin
    From := TCertificateData(Source);
    for I := 0 to StrDataCount do
      FStrData[I] := From.FStrData[I];
    for I := 0 to SSLDataCount do
      FCertData[I].Assign(From.FCertData[I]);
  end
  else
    inherited Assign(Source);
end;

function TCertificateData.NeedCertificateData: Boolean;
begin
  Result := PFX.Empty and Certificate.Empty;
end;

function TCertificateData.GetSSLData(AIndex: Integer): TSSLData;
begin
  Result := FCertData[AIndex];
end;

procedure TCertificateData.SetSSLData(AIndex: Integer; AValue: TSSLData);
begin
  FCertData[AIndex].Assign(AValue);
end;

function TCertificateData.GetString(AIndex: Integer): string;
begin
  Result := FStrData[AIndex];
  if (Result = '') and (AIndex = 2) then
    Result := 'localhost';
end;

procedure TCertificateData.SetString(AIndex: Integer; AValue: string);
begin
  FStrData[AIndex] := AValue;
end;

end.
