program ctorself;
{ A virtual constructor called from another one runs the descendant's; a body without its header is the overload
  without parameters; the published methods come in the order they are declared }
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
uses SysUtils, Classes, TestUtils;
type
  {$M+}
  TBase = class
  public
    N: Integer;
    constructor Create(I: Integer); overload; virtual;
    constructor Create(const S: string); overload; virtual;
    constructor Create; overload; virtual;
    constructor Other(I: Integer);
  published
    procedure Mm; virtual;
    procedure Zz;
    procedure Aa;
    procedure Bb;
  end;
  TNext = class(TBase)
  public
    constructor Create; override;
  published
    procedure Yy;
    procedure Mm; override;
    procedure Aa;
  end;

constructor TBase.Create; begin WriteLn('base'); end;
constructor TBase.Create(I: Integer); begin Create; WriteLn('base ', I); end;
constructor TBase.Create(const S: string); begin Create(); WriteLn('base ', S); end;
constructor TBase.Other(I: Integer); begin Create; WriteLn('other ', I); end;
constructor TNext.Create; begin inherited Create; N := 5; WriteLn('next'); end;
procedure TBase.Mm; begin end;
procedure TBase.Zz; begin end;
procedure TBase.Aa; begin end;
procedure TBase.Bb; begin end;
procedure TNext.Yy; begin end;
procedure TNext.Mm; begin end;
procedure TNext.Aa; begin end;

procedure P(N: Integer); overload; forward;
procedure P; overload; forward;
procedure P; begin WriteLn('none'); end;
procedure P(N: Integer); begin WriteLn(N); end;

procedure Show(B: TBase);
var
  L: TStringList;
begin
  L := TStringList.Create;
  GetMethodList(B, L);
  WriteLn(B.N, ' ', L.CommaText, ' ', L.Objects[0] = TObject(B.MethodAddress(L[0])));
  L.Free;
  B.Free;
end;

begin
  Show(TNext.Create('s'));
  Show(TNext.Create(1));
  Show(TNext.Other(3));
  Show(TBase.Create(2));
  P;
  P(3);
end.
