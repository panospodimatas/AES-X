program inhprops;
{ inherited before a property: read, written, with an index }
{$MODE DELPHI}{$H+}
uses Classes;
type
  TA = class
  private
    FN: Integer; FV: array[0..3] of Integer;
    function GetV(I: Integer): Integer;
    procedure SetV(I: Integer; X: Integer);
  public
    property N: Integer read FN write FN;
    property V[I: Integer]: Integer read GetV write SetV;
    procedure Hello; virtual;
  end;
  TB = class(TA)
    procedure Hello; override;
    procedure SetAll(X: Integer);
  end;
  TC = class(TCollection)
    procedure Rename(const S: string);
  end;
  TI = class(TCollectionItem)
    destructor Destroy; override;
  end;
function TA.GetV(I: Integer): Integer; begin Result := FV[I]; end;
procedure TA.SetV(I: Integer; X: Integer); begin FV[I] := X; WriteLn('set ', I, ' ', X); end;
procedure TA.Hello; begin WriteLn('A'); end;
procedure TB.Hello; begin inherited; inherited Hello; WriteLn('B'); end;
procedure TB.SetAll(X: Integer);
begin
  inherited N := X; inherited V[1] := X + 1; inherited V[2] := inherited V[1] + inherited N;
end;
procedure TC.Rename(const S: string);
begin
  inherited Items[0].DisplayName := S;
  inherited Items[0].Free;
end;
destructor TI.Destroy; begin WriteLn('gone'); inherited Destroy; end;
var B: TB; C: TC;
begin
  B := TB.Create; B.SetAll(5); B.Hello; WriteLn(B.N, B.V[1], B.V[2]); B.Free;
  C := TC.Create(TI); C.Add; C.Rename('x'); WriteLn(C.Count); C.Free;
end.
