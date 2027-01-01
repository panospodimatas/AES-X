program syntax13;
{ Delphi 12's and 13's newest: texts over several lines, if as an expression, not in, is not, NameOf }
{$MODE DELPHI}
uses SysUtils, Classes;
{$TEXTBLOCK LF}
type
  TBase = class
    FText: string;
    constructor Create(const AText: string);
    destructor Destroy; override;
  end;
  TOne = class(TBase) end;
  TTwo = class(TBase) end;
  TRec = record S: string; N: Integer; end;
const
  Long = '''
    begin
      it's "here" { no comment } 'quoted' // nor this

        deeper''
    end
    ''';
  Five = '''''
    a ''' inside
    ''''';
  Empty = '''
  ''';
  C1 = if 2 > 1 then 'yes' else 'no';
var
  Live: Integer = 0;
  Calls: Integer = 0;

constructor TBase.Create(const AText: string);
begin
  FText := AText; Inc(Live);
end;

destructor TBase.Destroy;
begin
  Dec(Live); inherited;
end;

function Told(const S: string): string;
begin
  Inc(Calls); Result := S + '!';
end;

function Rec(N: Integer): TRec;
begin
  Inc(Calls); Result.S := 'rec' + IntToStr(N); Result.N := N;
end;

procedure Show(const S: string);
begin
  WriteLn('[', S, ']');
end;

function Sign(N: Integer): Integer;
begin
  Result := if N < 0 then -1 else if N > 0 then 1 else 0;
end;

function Arr(N: Integer): TArray<string>;
begin
  SetLength(Result, N);
  if N > 0 then Result[N - 1] := 'last' + IntToStr(N);
end;

var
  I: Integer; B: Boolean; S: string; O: TBase; D: Double; C: Char; P: PInteger; R: TRec; A: TArray<string>; F: TFunc<Integer, string>; U: IUnknown; E: Extended;
begin
  for S in Long.Split([#10]) do Show(S);
  Show(Five); Show(Empty);
  Show('a' + '''
      one
      two
      ''' + 'b'#33);
  {$TEXTBLOCK CRLF}
  WriteLn(Length('''
    x
    y
    '''));
  {$IFDEF NOTHING}
  S := '''
    it's { open
    ''';
  {$ENDIF}
  WriteLn(C1);
  for I := -2 to 2 do Write(Sign(I), ' ');
  WriteLn;
  B := True;
  for I := 1 to 2 do
  begin
    S := if B then Told('a' + IntToStr(I)) else Told('b'); Show(S);
    Show(if B then S else Told('never'));
    D := if B then 1 else 2.5; WriteLn(D:0:2);
    C := if B then 'x' else 'y'; WriteLn(C, if B then 'long' else 'c');
    R := if B then Rec(1) else Rec(2); WriteLn(R.S, ' ', (if B then Rec(3) else Rec(4)).S);
    A := if B then Arr(2) else nil; WriteLn(Length(A), Length(if B then nil else Arr(3)));
    P := if B then @I else nil; WriteLn(Assigned(P));
    O := if B then TOne.Create('one') else TTwo.Create('two'); WriteLn(O.ClassName, ' ', O.FText, ' ', O is not TOne, ' ', not (O is not TTwo)); O.Free;
    U := if B then TInterfacedObject.Create else nil; WriteLn(U = nil); U := nil;
    F := function(N: Integer): string begin Result := if N > 1 then IntToStr(N) + ' files' else 'a file'; end; WriteLn(F(1), ', ', F(I + 1));
    B := False;
  end;
  WriteLn('calls ', Calls, ' live ', Live);
  for I := 1 to 6 do if I not in [2, 4, 5] then Write(I, ' ');
  WriteLn(3 not in [1, 2], ' ', 'b' not in ['a'..'c']);
  WriteLn(NameOf(S), ' ', NameOf(TBase.FText), ' ', NameOf(SysUtils.IntToStr), ' ', NameOf(TOne));
  E := 1_000.25; WriteLn(E:0:2, ' ', 1_000_000, ' ', $FF_FF, ' ', %1010_1010);
  WriteLn(1 + (if E > 1 then 10 else 20) * 2, ' ', if E > 1 then 10 else 20 * 2);
  case if B then 1 else 2 of 1: WriteLn('one'); 2: WriteLn('two') end;
end.
