program overbare;
{ A call without arguments finds an ancestor's overload }
{$MODE DELPHI}{$H+}
type
  TN = procedure(Sender: TObject) of object;
  TA = class
    procedure Go; overload; virtual;
    procedure Go(N: Integer); overload; virtual;
    procedure Stop;
    function F: Integer; overload;
  end;
  TB = class(TA)
    procedure Go(N: Integer); overload; override;
    procedure Stop(Sender: TObject);
    function F(N: Integer): Integer; overload;
    procedure Test;
  end;
procedure TA.Go; begin WriteLn('A.Go'); Go(0); end;
procedure TA.Go(N: Integer); begin WriteLn('A.Go ', N); end;
procedure TA.Stop; begin WriteLn('A.Stop'); end;
function TA.F: Integer; begin Result := 1; end;
procedure TB.Go(N: Integer); begin WriteLn('B.Go ', N); inherited Go(N + 1); end;
procedure TB.Stop(Sender: TObject); begin WriteLn('B.Stop'); inherited Stop; end;
function TB.F(N: Integer): Integer; begin Result := F * 10 + N; end;
procedure TB.Test; var E: TN; begin Go; Go(5); E := Stop; E(nil); WriteLn(F, F(3)); end;
var B: TB;
begin
  B := TB.Create; B.Go; B.Go(7); B.Test; WriteLn(B.F); B.Free;
end.
