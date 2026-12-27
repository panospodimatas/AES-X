program rtlgap5;
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$MODESWITCH ADVANCEDRECORDS}{$ENDIF}
{ What came with fppdf: variables of a routine with a value, a property's getter among routines of one name, byte
  orders, RPos, seeking with Free Pascal's constants, times in other zones, FormatFloat's parts, the program's name }
uses SysUtils, Classes, StrUtils, DateUtils;

type
  TPair = class
  private
    function Get(const AName: string): Integer; overload;
    function Get(AIndex: Integer): Integer; overload;
  public
    property ByIndex[AIndex: Integer]: Integer read Get;
    property ByName[const AName: string]: Integer read Get;
  end;

function TPair.Get(const AName: string): Integer;
begin
  Result := Length(AName);
end;

function TPair.Get(AIndex: Integer): Integer;
begin
  Result := -AIndex;
end;

procedure Counted;
var
  N: Integer = 5;
  S: string = 'five';
  D: Double = 0.5;
begin
  Write(N, S, D:0:1, ' ');
  Inc(N);
  S := S + '!';
end;

function MyName: string;
begin
  Result := 'mine';
end;

const
  Formats: array[0..14] of string = ('0.####', '#.##', '0.00##', '#,##0.##', '0', '#', '.##', '0.#%',
    '0.00;(0.##);nil', '"x"0.0" y"', '(000) 000-0000', '0.00E+00', '#.##e-0', '''a.b''#', '');
  Values: array[0..7] of Double = (1, 0, 1.5, -0.6, 12345.678, 999.995, 123456789012.5, -9876543.21);
var
  P: TPair;
  M: TMemoryStream;
  W: Word;
  L: LongInt;
  Q: Int64;
  D: TDateTime;
  U: array[0..3] of WideChar;
  I, J: Integer;
begin
  Counted;
  Counted;
  WriteLn;
  P := TPair.Create;
  WriteLn(P.ByIndex[7], ' ', P.ByName['seven']);
  P.Free;

  W := $1234;
  L := -2;
  Q := 5;
  WriteLn(NtoBE(BEtoN(W)), ' ', LEtoN(NtoLE(L)), ' ', BEtoN(NtoBE(Q)), ' ', BEtoN(W) + LEtoN(W) = W + Swap(W));
  M := TMemoryStream.Create;
  W := NtoBE(Word($0102));
  L := NtoLE(LongInt($03040506));
  M.WriteBuffer(W, 2);
  M.WriteBuffer(L, 4);
  M.Position := 0;
  for I := 1 to 6 do
    Write(M.ReadByte);
  WriteLn;
  WriteLn(M.Seek(-1, soFromEnd), ' ', M.Seek(-2, soFromCurrent), ' ', M.Seek(1, soFromBeginning), ' ',
    M.Seek(0, soEnd));
  M.Free;

  WriteLn(RPos('a', 'banana'), ' ', RPos('an', 'banana'), ' ', RPos('x', 'banana'), ' ', RPosEx('an', 'banana', 4), ' ',
    RPosEx('n', 'banana', 4));
  U[0] := 'a';
  U[1] := 'b';
  U[2] := 'c';
  U[3] := #0;
  WriteLn(UnicodeCharToString(@U[0]), ' ', WideCharLenToString(@U[0], 2));

  D := EncodeDate(2020, 1, 2);
  WriteLn(FormatDateTime('yyyy-mm-dd hh:nn', LocalTimeToUniversal(D, -120)), ' ',
    FormatDateTime('yyyy-mm-dd hh:nn', UniversalTimeToLocal(D, 90)));
  WriteLn(Abs(UniversalTimeToLocal(LocalTimeToUniversal(D)) - D) < 1e-6, ' ', Abs(GetLocalTimeOffset) <= 14 * 60);

  DefaultFormatSettings.DecimalSeparator := '.';
  DefaultFormatSettings.ThousandSeparator := ',';
  for I := 0 to High(Formats) do
  begin
    Write(Formats[I], ':');
    for J := 0 to High(Values) do
      Write(' ', FormatFloat(Formats[I], Values[J]));
    WriteLn;
  end;
  OnGetApplicationName := @MyName;
  WriteLn(ApplicationName, ' ', VendorName = '');
end.
