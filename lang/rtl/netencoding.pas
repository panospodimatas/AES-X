unit NetEncoding;
{ gxPascal's RTL: Delphi's System.NetEncoding -- text and bytes as Base64, as a URL's parts (%20) and as HTML (&amp;),
  and back: TNetEncoding.Base64.Encode(S), TNetEncoding.URL.Decode(S) ...  A string's bytes are its UTF-8.  Written from
  Delphi's documentation, RFC 4648, RFC 3986 and HTML 4's list of names. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes;

type
  ENetEncodingException = class(Exception);

  TURLEncoding = class;

  TNetEncoding = class
  private
    class function GetBase64: TNetEncoding; static;
    class function GetBase64String: TNetEncoding; static;
    class function GetBase64URL: TNetEncoding; static;
    class function GetHTML: TNetEncoding; static;
    class function GetURL: TURLEncoding; static;
  protected
    function DoEncode(const Input: TBytes): TBytes; overload; virtual; abstract;
    function DoDecode(const Input: TBytes): TBytes; overload; virtual; abstract;
  public
    function Decode(const Input, Output: TStream): Integer; overload;
    function Decode(const Input: TBytes): TBytes; overload;
    function Decode(const Input: string): string; overload;
    function DecodeStringToBytes(const Input: string): TBytes;
    function Encode(const Input, Output: TStream): Integer; overload;
    function Encode(const Input: TBytes): TBytes; overload;
    function Encode(const Input: string): string; overload;
    function EncodeBytesToString(const Input: TBytes): string; overload;
    function EncodeBytesToString(const Input: Pointer; Size: Integer): string; overload;
    { lines of 76 characters }
    class property Base64: TNetEncoding read GetBase64;
    { one line }
    class property Base64String: TNetEncoding read GetBase64String;
    { one line, - and _ for + and /, no = at the end }
    class property Base64URL: TNetEncoding read GetBase64URL;
    class property HTML: TNetEncoding read GetHTML;
    class property URL: TURLEncoding read GetURL;
  end;

  TBase64Encoding = class(TNetEncoding)
  private
    FPerLine: Integer;
    FSeparator: string;
    FPad: Boolean;
    FURL: Boolean;
  protected
    function DoEncode(const Input: TBytes): TBytes; override;
    function DoDecode(const Input: TBytes): TBytes; override;
  public
    constructor Create; overload;
    constructor Create(CharsPerLine: Integer); overload;
    constructor Create(CharsPerLine: Integer; LineSeparator: string; WithPadding: Boolean = True); overload;
  end;

  TBase64StringEncoding = class(TBase64Encoding)
  public
    constructor Create;
  end;

  TBase64URLEncoding = class(TBase64Encoding)
  public
    constructor Create;
  end;

  TURLEncoding = class(TNetEncoding)
  public type
{$SCOPEDENUMS ON}
    TEncodeOption = (SpacesAsPlus, EncodePercent);
    TDecodeOption = (PlusAsSpaces);
{$SCOPEDENUMS OFF}
    TEncodeOptions = set of TEncodeOption;
    TDecodeOptions = set of TDecodeOption;
    TUnsafeChar = 0..127;
    TUnsafeChars = set of TUnsafeChar;
  protected
    function DoEncode(const Input: TBytes): TBytes; override;
    function DoDecode(const Input: TBytes): TBytes; override;
  public
    { these of ASCII's as %XX (what is no ASCII, always) }
    function Encode(const AValue: string; const AUnsafeChars: TUnsafeChars; const AOptions: TEncodeOptions): string; overload;
    function Decode(const AValue: string; const AOptions: TDecodeOptions): string; overload;
    { a path: its / stay }
    function EncodePath(const APath: string; const AExtraUnsafeChars: TUnsafeChars = []): string;
    { a name or a value of the part after ? }
    function EncodeQuery(const AValue: string; const AExtraUnsafeChars: TUnsafeChars = []): string;
    function EncodeAuth(const AAuth: string; const AExtraUnsafeChars: TUnsafeChars = []): string;
    { a form's name or value: a space is + }
    function EncodeForm(const AValue: string; const AExtraUnsafeChars: TUnsafeChars = []): string;
    function FormDecode(const AValue: string): string;
    class function URLDecode(const AValue: string; PlusAsSpaces: Boolean = True): string; static;
  end;

  THTMLEncoding = class(TNetEncoding)
  protected
    function DoEncode(const Input: TBytes): TBytes; override;
    function DoDecode(const Input: TBytes): TBytes; override;
  end;

implementation

uses
  Character;

const
  Names =
    'nbsp 160 iexcl 161 cent 162 pound 163 curren 164 yen 165 brvbar 166 sect 167 uml 168 copy 169 ordf 170 ' +
    'laquo 171 not 172 shy 173 reg 174 macr 175 deg 176 plusmn 177 sup2 178 sup3 179 acute 180 micro 181 ' +
    'para 182 middot 183 cedil 184 sup1 185 ordm 186 raquo 187 frac14 188 frac12 189 frac34 190 iquest 191 ' +
    'Agrave 192 Aacute 193 Acirc 194 Atilde 195 Auml 196 Aring 197 AElig 198 Ccedil 199 Egrave 200 ' +
    'Eacute 201 Ecirc 202 Euml 203 Igrave 204 Iacute 205 Icirc 206 Iuml 207 ETH 208 Ntilde 209 Ograve 210 ' +
    'Oacute 211 Ocirc 212 Otilde 213 Ouml 214 times 215 Oslash 216 Ugrave 217 Uacute 218 Ucirc 219 Uuml 220 ' +
    'Yacute 221 THORN 222 szlig 223 agrave 224 aacute 225 acirc 226 atilde 227 auml 228 aring 229 aelig 230 ' +
    'ccedil 231 egrave 232 eacute 233 ecirc 234 euml 235 igrave 236 iacute 237 icirc 238 iuml 239 eth 240 ' +
    'ntilde 241 ograve 242 oacute 243 ocirc 244 otilde 245 ouml 246 divide 247 oslash 248 ugrave 249 ' +
    'uacute 250 ucirc 251 uuml 252 yacute 253 thorn 254 yuml 255 OElig 338 oelig 339 Scaron 352 scaron 353 ' +
    'Yuml 376 fnof 402 circ 710 tilde 732 Alpha 913 Beta 914 Gamma 915 Delta 916 Epsilon 917 Zeta 918 ' +
    'Eta 919 Theta 920 Iota 921 Kappa 922 Lambda 923 Mu 924 Nu 925 Xi 926 Omicron 927 Pi 928 Rho 929 ' +
    'Sigma 931 Tau 932 Upsilon 933 Phi 934 Chi 935 Psi 936 Omega 937 alpha 945 beta 946 gamma 947 delta 948 ' +
    'epsilon 949 zeta 950 eta 951 theta 952 iota 953 kappa 954 lambda 955 mu 956 nu 957 xi 958 omicron 959 ' +
    'pi 960 rho 961 sigmaf 962 sigma 963 tau 964 upsilon 965 phi 966 chi 967 psi 968 omega 969 thetasym 977 ' +
    'upsih 978 piv 982 ensp 8194 emsp 8195 thinsp 8201 zwnj 8204 zwj 8205 lrm 8206 rlm 8207 ndash 8211 ' +
    'mdash 8212 lsquo 8216 rsquo 8217 sbquo 8218 ldquo 8220 rdquo 8221 bdquo 8222 dagger 8224 Dagger 8225 ' +
    'bull 8226 hellip 8230 permil 8240 prime 8242 Prime 8243 lsaquo 8249 rsaquo 8250 oline 8254 frasl 8260 ' +
    'euro 8364 image 8465 weierp 8472 real 8476 trade 8482 alefsym 8501 larr 8592 uarr 8593 rarr 8594 ' +
    'darr 8595 harr 8596 crarr 8629 lArr 8656 uArr 8657 rArr 8658 dArr 8659 hArr 8660 forall 8704 part 8706 ' +
    'exist 8707 empty 8709 nabla 8711 isin 8712 notin 8713 ni 8715 prod 8719 sum 8721 minus 8722 lowast 8727 ' +
    'radic 8730 prop 8733 infin 8734 ang 8736 and 8743 or 8744 cap 8745 cup 8746 int 8747 there4 8756 ' +
    'sim 8764 cong 8773 asymp 8776 ne 8800 equiv 8801 le 8804 ge 8805 sub 8834 sup 8835 nsub 8836 sube 8838 ' +
    'supe 8839 oplus 8853 otimes 8855 perp 8869 sdot 8901 lceil 8968 rceil 8969 lfloor 8970 rfloor 8971 ' +
    'lang 9001 rang 9002 loz 9674 spades 9824 clubs 9827 hearts 9829 diams 9830 ';

var
  OneBase64, OneBase64String, OneBase64URL, OneHTML: TNetEncoding;
  OneURL: TURLEncoding;

{ one of each, made when it is first asked for }
class function TNetEncoding.GetBase64: TNetEncoding;
begin
  if OneBase64 = nil then
    OneBase64 := TBase64Encoding.Create;
  Result := OneBase64;
end;

class function TNetEncoding.GetBase64String: TNetEncoding;
begin
  if OneBase64String = nil then
    OneBase64String := TBase64StringEncoding.Create;
  Result := OneBase64String;
end;

class function TNetEncoding.GetBase64URL: TNetEncoding;
begin
  if OneBase64URL = nil then
    OneBase64URL := TBase64URLEncoding.Create;
  Result := OneBase64URL;
end;

class function TNetEncoding.GetHTML: TNetEncoding;
begin
  if OneHTML = nil then
    OneHTML := THTMLEncoding.Create;
  Result := OneHTML;
end;

class function TNetEncoding.GetURL: TURLEncoding;
begin
  if OneURL = nil then
    OneURL := TURLEncoding.Create;
  Result := OneURL;
end;

function Text(const B: TBytes): string;
begin
  SetLength(Result, Length(B));
  if Length(B) > 0 then
    Move(B[0], Result[1], Length(B));
end;

function Bytes(const S: string): TBytes;
begin
  SetLength(Result, Length(S));
  if S <> '' then
    Move(S[1], Result[0], Length(S));
end;

function ReadAll(Input: TStream): TBytes;
var
  N, K: Integer;
begin
  N := 0;
  SetLength(Result, 4096);
  repeat
    if N = Length(Result) then
      SetLength(Result, N * 2);
    K := Input.Read(Result[N], Length(Result) - N);
    if K > 0 then
      Inc(N, K);
  until K <= 0;
  SetLength(Result, N);
end;

function TNetEncoding.Decode(const Input, Output: TStream): Integer;
var
  B: TBytes;
begin
  B := DoDecode(ReadAll(Input));
  Result := Length(B);
  if Result > 0 then
    Output.WriteBuffer(B[0], Result);
end;

function TNetEncoding.Decode(const Input: TBytes): TBytes;
begin
  Result := DoDecode(Input);
end;

function TNetEncoding.Decode(const Input: string): string;
begin
  Result := Text(DoDecode(Bytes(Input)));
end;

function TNetEncoding.DecodeStringToBytes(const Input: string): TBytes;
begin
  Result := DoDecode(Bytes(Input));
end;

function TNetEncoding.Encode(const Input, Output: TStream): Integer;
var
  B: TBytes;
begin
  B := DoEncode(ReadAll(Input));
  Result := Length(B);
  if Result > 0 then
    Output.WriteBuffer(B[0], Result);
end;

function TNetEncoding.Encode(const Input: TBytes): TBytes;
begin
  Result := DoEncode(Input);
end;

function TNetEncoding.Encode(const Input: string): string;
begin
  Result := Text(DoEncode(Bytes(Input)));
end;

function TNetEncoding.EncodeBytesToString(const Input: TBytes): string;
begin
  Result := Text(DoEncode(Input));
end;

function TNetEncoding.EncodeBytesToString(const Input: Pointer; Size: Integer): string;
var
  B: TBytes;
begin
  SetLength(B, Size);
  if Size > 0 then
    Move(Input^, B[0], Size);
  Result := Text(DoEncode(B));
end;

{ Base64 }

constructor TBase64Encoding.Create;
begin
  Create(76, #13#10);
end;

constructor TBase64Encoding.Create(CharsPerLine: Integer);
begin
  Create(CharsPerLine, #13#10);
end;

constructor TBase64Encoding.Create(CharsPerLine: Integer; LineSeparator: string; WithPadding: Boolean);
begin
  inherited Create;
  FPerLine := CharsPerLine;
  FSeparator := LineSeparator;
  FPad := WithPadding;
end;

constructor TBase64StringEncoding.Create;
begin
  inherited Create(0, '');
end;

constructor TBase64URLEncoding.Create;
begin
  inherited Create(0, '', False);
  FURL := True;
end;

function TBase64Encoding.DoEncode(const Input: TBytes): TBytes;
const
  Signs: array[Boolean] of string = ('ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/',
    'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_');
var
  S: string;
  I, N, K, Line, V: Integer;

  procedure Put(B: Byte);
  var
    J: Integer;
  begin
    if (FPerLine > 0) and (Line = FPerLine) then
    begin
      for J := 1 to Length(FSeparator) do
      begin
        Result[N] := Ord(FSeparator[J]);
        Inc(N);
      end;
      Line := 0;
    end;
    Result[N] := B;
    Inc(N);
    Inc(Line);
  end;

begin
  S := Signs[FURL];
  K := (Length(Input) + 2) div 3 * 4;
  if FPerLine > 0 then
    K := K + K div FPerLine * Length(FSeparator);
  SetLength(Result, K);
  N := 0;
  Line := 0;
  I := 0;
  while I < Length(Input) do
  begin
    K := Length(Input) - I;
    V := Input[I] shl 16;
    if K > 1 then
      V := V or (Input[I + 1] shl 8);
    if K > 2 then
      V := V or Input[I + 2];
    Put(Ord(S[V shr 18 + 1]));
    Put(Ord(S[(V shr 12) and 63 + 1]));
    if K > 1 then
      Put(Ord(S[(V shr 6) and 63 + 1]))
    else if FPad then
      Put(Ord('='));
    if K > 2 then
      Put(Ord(S[V and 63 + 1]))
    else if FPad then
      Put(Ord('='));
    Inc(I, 3);
  end;
  SetLength(Result, N);
end;

function TBase64Encoding.DoDecode(const Input: TBytes): TBytes;
var
  I, N, V, Bits: Integer;
begin
  SetLength(Result, Length(Input) div 4 * 3 + 3);
  N := 0;
  Bits := 0;
  V := 0;
  for I := 0 to High(Input) do
  begin
    { what is no sign of Base64's (a line's end) is passed over, = ends it; either alphabet }
    case Chr(Input[I]) of
      'A'..'Z': V := (V shl 6) or (Input[I] - Ord('A'));
      'a'..'z': V := (V shl 6) or (Input[I] - Ord('a') + 26);
      '0'..'9': V := (V shl 6) or (Input[I] - Ord('0') + 52);
      '+', '-': V := (V shl 6) or 62;
      '/', '_': V := (V shl 6) or 63;
      '=': Break;
    else
      Continue;
    end;
    V := V and $FFFFFF;
    Inc(Bits, 6);
    if Bits >= 8 then
    begin
      Dec(Bits, 8);
      Result[N] := Byte(V shr Bits);
      Inc(N);
    end;
  end;
  SetLength(Result, N);
end;

{ URL }

const
  HexSigns = '0123456789ABCDEF';
  { ASCII's that are no letter, digit or one of these }
  PathUnsafe = [0..32, Ord('"'), Ord('#'), Ord('<'), Ord('>'), Ord('?'), Ord('^'), Ord('`'), Ord('{'), Ord('|'), Ord('}'), Ord('\'),
    Ord('['), Ord(']'), 127];
  QueryUnsafe = [0..32, Ord('"'), Ord('#'), Ord('<'), Ord('>'), Ord('&'), Ord('+'), Ord('='), Ord(''''), Ord('^'), Ord('`'), Ord('{'),
    Ord('|'), Ord('}'), Ord('\'), 127];
  AuthUnsafe = [0..32, Ord('"'), Ord(''''), Ord(':'), Ord(';'), Ord('<'), Ord('='), Ord('>'), Ord('@'), Ord('['), Ord(']'), Ord('^'),
    Ord('`'), Ord('{'), Ord('}'), Ord('|'), Ord('/'), Ord('\'), Ord('?'), Ord('#'), 127];
  FormUnsafe = [0..127] - [Ord('A')..Ord('Z'), Ord('a')..Ord('z'), Ord('0')..Ord('9'), Ord('*'), Ord('-'), Ord('.'), Ord('_')];

function TURLEncoding.Encode(const AValue: string; const AUnsafeChars: TUnsafeChars; const AOptions: TEncodeOptions): string;
var
  I, N, B: Integer;
begin
  SetLength(Result, Length(AValue) * 3);
  N := 0;
  for I := 1 to Length(AValue) do
  begin
    B := Ord(AValue[I]);
    if (B = 32) and (TEncodeOption.SpacesAsPlus in AOptions) then
      B := Ord('+')
    else if (B >= 128) or (B in AUnsafeChars) or ((B = Ord('%')) and (TEncodeOption.EncodePercent in AOptions)) then
    begin
      Result[N + 1] := '%';
      Result[N + 2] := HexSigns[B shr 4 + 1];
      B := Ord(HexSigns[B and 15 + 1]);
      Inc(N, 2);
    end;
    Inc(N);
    Result[N] := Chr(B);
  end;
  SetLength(Result, N);
end;

function HexValue(C: Char): Integer;
begin
  case C of
    '0'..'9': Result := Ord(C) - Ord('0');
    'A'..'F': Result := Ord(C) - Ord('A') + 10;
    'a'..'f': Result := Ord(C) - Ord('a') + 10;
  else
    Result := -1;
  end;
end;

class function TURLEncoding.URLDecode(const AValue: string; PlusAsSpaces: Boolean): string;
var
  I, N: Integer;
  C: Char;
begin
  SetLength(Result, Length(AValue));
  N := 0;
  I := 1;
  while I <= Length(AValue) do
  begin
    C := AValue[I];
    if (C = '+') and PlusAsSpaces then
      C := ' '
    else if C = '%' then
    begin
      if (I + 2 > Length(AValue)) or (HexValue(AValue[I + 1]) < 0) or (HexValue(AValue[I + 2]) < 0) then
        raise EConvertError.Create('Invalid URL encoded character');
      C := Chr(HexValue(AValue[I + 1]) * 16 + HexValue(AValue[I + 2]));
      Inc(I, 2);
    end;
    Inc(N);
    Result[N] := C;
    Inc(I);
  end;
  SetLength(Result, N);
end;

function TURLEncoding.Decode(const AValue: string; const AOptions: TDecodeOptions): string;
begin
  Result := URLDecode(AValue, TDecodeOption.PlusAsSpaces in AOptions);
end;

function TURLEncoding.DoEncode(const Input: TBytes): TBytes;
begin
  Result := Bytes(Encode(Text(Input), FormUnsafe, [TEncodeOption.SpacesAsPlus, TEncodeOption.EncodePercent]));
end;

function TURLEncoding.DoDecode(const Input: TBytes): TBytes;
begin
  Result := Bytes(URLDecode(Text(Input), True));
end;

function TURLEncoding.EncodePath(const APath: string; const AExtraUnsafeChars: TUnsafeChars): string;
begin
  Result := Encode(APath, PathUnsafe + AExtraUnsafeChars, [TEncodeOption.EncodePercent]);
end;

function TURLEncoding.EncodeQuery(const AValue: string; const AExtraUnsafeChars: TUnsafeChars): string;
begin
  Result := Encode(AValue, QueryUnsafe + AExtraUnsafeChars, [TEncodeOption.EncodePercent]);
end;

function TURLEncoding.EncodeAuth(const AAuth: string; const AExtraUnsafeChars: TUnsafeChars): string;
begin
  Result := Encode(AAuth, AuthUnsafe + AExtraUnsafeChars, [TEncodeOption.EncodePercent]);
end;

function TURLEncoding.EncodeForm(const AValue: string; const AExtraUnsafeChars: TUnsafeChars): string;
begin
  Result := Encode(AValue, FormUnsafe + AExtraUnsafeChars, [TEncodeOption.SpacesAsPlus, TEncodeOption.EncodePercent]);
end;

function TURLEncoding.FormDecode(const AValue: string): string;
begin
  Result := URLDecode(AValue, True);
end;

{ HTML }

function THTMLEncoding.DoEncode(const Input: TBytes): TBytes;
var
  I: Integer;
  B: TStringBuilder;
begin
  B := TStringBuilder.Create;
  try
    for I := 0 to High(Input) do
      case Chr(Input[I]) of
        '&': B.Append('&amp;');
        '<': B.Append('&lt;');
        '>': B.Append('&gt;');
        '"': B.Append('&quot;');
        '''': B.Append('&#39;');
      else
        B.Append(Chr(Input[I]));
      end;
    Result := Bytes(B.ToString);
  finally
    B.Free;
  end;
end;

{ the character of &Name; or -1 }
function Entity(const Name: string): Integer;
var
  P, V, D, I: Integer;
begin
  Result := -1;
  if Name = 'amp' then
    Exit(38);
  if Name = 'lt' then
    Exit(60);
  if Name = 'gt' then
    Exit(62);
  if Name = 'quot' then
    Exit(34);
  if Name = 'apos' then
    Exit(39);
  if (Length(Name) > 1) and (Name[1] = '#') then
  begin
    V := 0;
    if Name[2] in ['x', 'X'] then
    begin
      if Length(Name) < 3 then
        Exit;
      for I := 3 to Length(Name) do
      begin
        D := HexValue(Name[I]);
        if (D < 0) or (V > $10FFFF) then
          Exit;
        V := V * 16 + D;
      end;
    end
    else
      for I := 2 to Length(Name) do
      begin
        if not (Name[I] in ['0'..'9']) or (V > $10FFFF) then
          Exit;
        V := V * 10 + Ord(Name[I]) - 48;
      end;
    if (V > 0) and (V <= $10FFFF) and not ((V >= $D800) and (V <= $DFFF)) then
      Result := V;
    Exit;
  end;
  P := Pos(' ' + Name + ' ', ' ' + Names);
  if (P > 0) and not (Name[1] in ['0'..'9']) then
  begin
    Inc(P, Length(Name) + 1);
    Result := 0;
    while Names[P] <> ' ' do
    begin
      Result := Result * 10 + Ord(Names[P]) - 48;
      Inc(P);
    end;
  end;
end;

function THTMLEncoding.DoDecode(const Input: TBytes): TBytes;
var
  S: string;
  I, J, C: Integer;
  B: TStringBuilder;
begin
  S := Text(Input);
  B := TStringBuilder.Create;
  try
    I := 1;
    while I <= Length(S) do
    begin
      if S[I] = '&' then
      begin
        J := I + 1;
        while (J <= Length(S)) and (S[J] in ['#', '0'..'9', 'A'..'Z', 'a'..'z']) and (J - I < 12) do
          Inc(J);
        C := -1;
        if (J <= Length(S)) and (S[J] = ';') and (J > I + 1) then
          C := Entity(Copy(S, I + 1, J - I - 1));
        if C >= 0 then
        begin
          B.Append(ConvertFromUtf32(UCS4Char(C)));
          I := J + 1;
          Continue;
        end;
      end;
      B.Append(S[I]);
      Inc(I);
    end;
    Result := Bytes(B.ToString);
  finally
    B.Free;
  end;
end;

initialization

finalization
  OneBase64.Free;
  OneBase64String.Free;
  OneBase64URL.Free;
  OneHTML.Free;
  OneURL.Free;
end.
