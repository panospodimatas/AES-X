unit uriparser;

{ gxPascal's RTL: Free Pascal's URIParser unit -- an address taken apart and put together.

  Better than Free Pascal's where that one loses something: the query begins at the first '?' (RFC 3986), not the
  last; and ResolveRelativeURI leaves the %XX in both addresses as they are (there '%26' in a query becomes a '&',
  another query). Written from the RFC and Free Pascal's documentation. }

{$MODE OBJFPC}
{$H+}

interface

type
  TURI = record
    Protocol: string;
    Username: string;
    Password: string;
    Host: string;
    Port: Word;
    Path: string;               { up to and with the last '/' }
    Document: string;           { what is after it }
    Params: string;             { after '?' }
    Bookmark: string;           { after '#' }
    HasAuthority: Boolean;      { there is a '//' }
  end;

function EncodeURI(const URI: TURI): string;
function ParseURI(const URI: string; Decode: Boolean = True): TURI; overload;
function ParseURI(const URI, DefaultProtocol: string; DefaultPort: Word; Decode: Boolean = True): TURI; overload;
{ (Free Pascal has it for UnicodeString too: that is string here) }
function ResolveRelativeURI(const BaseUri, RelUri: string; out ResultUri: string): Boolean;
function URIToFilename(const URI: string; out Filename: string): Boolean;
function FilenameToURI(const Filename: string; Encode: Boolean = True): string;
function IsAbsoluteURI(const UriReference: string): Boolean;

implementation

uses
  SysUtils;

type
  TChars = set of Char;

const
  Letters = ['A'..'Z', 'a'..'z'];
  Digits = ['0'..'9'];
  HexDigits = ['0'..'9', 'A'..'F', 'a'..'f'];
  SchemeChars = Letters + Digits + ['+', '-', '.'];
  { may stand for themselves in a path (and in a query and a bookmark) }
  PathChars = Letters + Digits + ['-', '.', '_', '~', '!', '$', '&', '''', '(', ')', '*', '+', ',', ';', '=', '@',
    ':', '/'];

{ %XX for every other character. KeepCodes: a %XX that is there stays }
function Escape(const S: string; const Allowed: TChars; KeepCodes: Boolean): string;
const
  Hex: array[0..15] of Char = '0123456789ABCDEF';
var
  I, N: Integer;
begin
  SetLength(Result, Length(S) * 3);
  N := 0;
  for I := 1 to Length(S) do
    if (S[I] in Allowed) or KeepCodes and (S[I] = '%') and (I + 2 <= Length(S)) and (S[I + 1] in HexDigits)
      and (S[I + 2] in HexDigits) then
    begin
      Inc(N);
      Result[N] := S[I];
    end
    else
    begin
      Result[N + 1] := '%';
      Result[N + 2] := Hex[Ord(S[I]) shr 4];
      Result[N + 3] := Hex[Ord(S[I]) and 15];
      Inc(N, 3);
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
    Result := 0;
  end;
end;

{ (a '%' without two characters behind it stays) }
function Unescape(const S: string): string;
var
  I, N: Integer;
begin
  SetLength(Result, Length(S));
  I := 1;
  N := 0;
  while I <= Length(S) do
  begin
    Inc(N);
    if (S[I] = '%') and (I + 2 <= Length(S)) then
    begin
      Result[N] := Chr(HexValue(S[I + 1]) shl 4 or HexValue(S[I + 2]));
      Inc(I, 3);
    end
    else
    begin
      Result[N] := S[I];
      Inc(I);
    end;
  end;
  SetLength(Result, N);
end;

function Join(const URI: TURI; const Allowed, QueryAllowed: TChars; KeepCodes: Boolean): string;
begin
  Result := '';
  if URI.Protocol <> '' then
    Result := LowerCase(URI.Protocol) + ':';
  if URI.HasAuthority then
  begin
    Result := Result + '//';
    if URI.Username <> '' then
    begin
      Result := Result + URI.Username;
      if URI.Password <> '' then
        Result := Result + ':' + URI.Password;
      Result := Result + '@';
    end;
    Result := Result + URI.Host;
  end;
  if URI.Port <> 0 then
    Result := Result + ':' + IntToStr(URI.Port);
  Result := Result + Escape(URI.Path, Allowed, KeepCodes);
  if URI.Document <> '' then
  begin
    if (URI.Path <> '') and (Result[Length(Result)] <> '/') then
      Result := Result + '/';
    Result := Result + Escape(URI.Document, Allowed, KeepCodes);
  end;
  if URI.Params <> '' then
    Result := Result + '?' + Escape(URI.Params, QueryAllowed, KeepCodes);
  if URI.Bookmark <> '' then
    Result := Result + '#' + Escape(URI.Bookmark, QueryAllowed, KeepCodes);
end;

function EncodeURI(const URI: TURI): string;
begin
  Result := Join(URI, PathChars, PathChars, False);
end;

function ParseURI(const URI: string; Decode: Boolean = True): TURI;
begin
  Result := ParseURI(URI, '', 0, Decode);
end;

{ How many characters the scheme has ('http' 4): -1 none }
function SchemeLength(const S: string): Integer;
var
  I: Integer;
begin
  for I := 1 to Length(S) do
    if S[I] = ':' then
      Exit(I - 1)
    else if not (S[I] in SchemeChars) then
      Break;
  Result := -1;
end;

function ParseURI(const URI, DefaultProtocol: string; DefaultPort: Word; Decode: Boolean = True): TURI;

  function Plain(const S: string): string;
  begin
    if Decode then
      Result := Unescape(S)
    else
      Result := S;
  end;

  function AllDigits(const S: string): Boolean;
  var
    I: Integer;
  begin
    Result := S <> '';
    for I := 1 to Length(S) do
      if not (S[I] in Digits) then
        Result := False;
  end;

var
  S, Authority, Last: string;
  I, N: Integer;
begin
  Result := Default(TURI);
  Result.Protocol := LowerCase(DefaultProtocol);
  Result.Port := DefaultPort;
  S := URI;
  N := SchemeLength(S);
  if N >= 0 then
  begin
    Result.Protocol := Copy(S, 1, N);
    Delete(S, 1, N + 1);
  end;
  I := Pos('#', S);
  if I > 0 then
  begin
    Result.Bookmark := Plain(Copy(S, I + 1, MaxInt));
    SetLength(S, I - 1);
  end;
  I := Pos('?', S);
  if I > 0 then
  begin
    Result.Params := Plain(Copy(S, I + 1, MaxInt));
    SetLength(S, I - 1);
  end;
  Authority := '';
  if Copy(S, 1, 2) = '//' then
  begin
    Result.HasAuthority := True;
    Delete(S, 1, 2);
    I := Pos('/', S);
    if I = 0 then
      I := Length(S) + 1;
    Authority := Copy(S, 1, I - 1);
    Delete(S, 1, I - 1);
  end;
  { the document: after the last '/' (without one, all of it, unless there is a ':') }
  I := Length(S);
  while (I > 0) and not (S[I] in ['/', ':']) do
    Dec(I);
  if (I = 0) or (S[I] = '/') then
  begin
    Last := Plain(Copy(S, I + 1, MaxInt));
    if (Last <> '.') and (Last <> '..') then
    begin
      Result.Document := Last;
      SetLength(S, I);
    end;
  end;
  Result.Path := Plain(S);
  { user:password@host:port }
  I := Length(Authority);
  while (I > 0) and not (Authority[I] in [':', '@']) do
    Dec(I);
  if (I > 0) and (Authority[I] = ':') and AllDigits(Copy(Authority, I + 1, MaxInt)) then
  begin
    N := StrToIntDef(Copy(Authority, I + 1, MaxInt), -1);
    if (N < 0) or (N > 65535) then
      raise EConvertError.CreateFmt('"%s" is no port', [Copy(Authority, I + 1, MaxInt)]);
    Result.Port := N;
    SetLength(Authority, I - 1);
  end;
  I := Pos('@', Authority);
  Result.Host := Copy(Authority, I + 1, MaxInt);
  if I > 0 then
  begin
    SetLength(Authority, I - 1);
    I := Pos(':', Authority);
    if I = 0 then
      Result.Username := Authority
    else
    begin
      Result.Username := Copy(Authority, 1, I - 1);
      Result.Password := Copy(Authority, I + 1, MaxInt);
    end;
  end;
end;

{ '/a/./b/../c' -> '/a/c' }
procedure RemoveDotSegments(var S: string);
var
  Start, Stop, Back: Integer;
  Part: string;
begin
  Start := Pos('/', S);
  while (Start > 0) and (Start < Length(S)) do
  begin
    Stop := Start + 1;
    while (Stop <= Length(S)) and (S[Stop] <> '/') do
      Inc(Stop);
    Part := Copy(S, Start + 1, Stop - Start - 1);
    if Part = '.' then
      Delete(S, Start + 1, 2)
    else if Part = '..' then
    begin
      Back := Start - 1;
      while (Back > 0) and (S[Back] <> '/') do
        Dec(Back);
      if Back = 0 then
        Back := 1;
      Delete(S, Back + 1, Stop - Back);
      Start := Back;
    end
    else
      Start := Stop;
  end;
end;

function ResolveRelativeURI(const BaseUri, RelUri: string; out ResultUri: string): Boolean;
var
  Base, Rel: TURI;
begin
  ResultUri := '';
  Base := ParseURI(BaseUri, False);
  Rel := ParseURI(RelUri, False);
  Result := (Base.Protocol <> '') or (Rel.Protocol <> '');
  if not Result then
    Exit;
  if Rel.Protocol <> '' then
  begin
    ResultUri := RelUri;
    Exit;
  end;
  if (Rel.Path = '') and (Rel.Document = '') and (Rel.Host = '') then
  begin
    { only a query, a bookmark, or nothing }
    if Rel.Params <> '' then
      Base.Params := Rel.Params;
    Base.Bookmark := Rel.Bookmark;
    Rel := Base;
  end
  else
  begin
    Rel.Protocol := Base.Protocol;
    if Rel.Host = '' then
    begin
      Rel.Host := Base.Host;
      Rel.Port := Base.Port;
      Rel.Username := Base.Username;
      Rel.Password := Base.Password;
      Rel.HasAuthority := Base.HasAuthority;
      if (Rel.Path = '') or (Rel.Path[1] <> '/') then
      begin
        { (http://host and x: http://host/x) }
        if (Base.Path = '') and Base.HasAuthority then
          Base.Path := '/';
        Rel.Path := Base.Path + Rel.Path;
      end;
      RemoveDotSegments(Rel.Path);
    end;
  end;
  ResultUri := Join(Rel, PathChars, PathChars + ['?'], True);
end;

function Slashes(const S: string; Was, Now: Char): string;
var
  I: Integer;
begin
  Result := S;
  if Was <> Now then
    for I := 1 to Length(Result) do
      if Result[I] = Was then
        Result[I] := Now;
end;

function URIToFilename(const URI: string; out Filename: string): Boolean;
var
  U: TURI;
begin
  Filename := '';
  U := ParseURI(URI);
  Result := (U.Protocol = '') or SameText(U.Protocol, 'file');
  if not Result then
    Exit;
  Filename := U.Path + U.Document;
  { file:///C:/... }
  if (U.Protocol <> '') and (Length(U.Path) > 2) and (U.Path[1] = '/') and (U.Path[3] = ':') then
    Delete(Filename, 1, 1);
  Filename := Slashes(Filename, '/', PathDelim);
end;

function FilenameToURI(const Filename: string; Encode: Boolean = True): string;
var
  Name: string;
begin
  Result := 'file:';
  if (Filename <> '') and (Filename[1] = PathDelim) then
    Result := Result + '//'
  else if (Length(Filename) > 2) and (Filename[1] in Letters) and (Filename[2] = ':') then
    Result := Result + '///';
  Name := Slashes(Filename, PathDelim, '/');
  if Encode then
    Name := Escape(Name, PathChars, False);
  Result := Result + Name;
end;

function IsAbsoluteURI(const UriReference: string): Boolean;
begin
  Result := SchemeLength(UriReference) >= 0;
end;

end.
