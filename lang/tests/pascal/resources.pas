program resources;
{ the program's resources: a .rc's data, strings and own types, found by name and by number; TResourceStream }
{$R *.res}
{$R resources.rc}
{$R resbin.res}
uses
  SysUtils, Classes, Types;

var
  R: TResourceStream;
  L: TStringList;
  H: THandle;
  P: PByte;
  I: Integer;
  S: string;
begin
  R := TResourceStream.Create(HInstance, 'hello', RT_RCDATA);
  L := TStringList.Create;
  L.LoadFromStream(R);
  WriteLn(L.Count, ' ', L[0], '|', L[1], ' ', R.Size);
  R.Free;
  L.Free;
  R := TResourceStream.CreateFromID(HInstance, 12, RT_RCDATA);
  P := R.Memory;
  for I := 0 to R.Size - 1 do
    Write(IntToHex(P[I], 2), ' ');
  WriteLn;
  try
    R.Write(I, 4);
  except
    on E: EStreamError do WriteLn('not written to');
  end;
  R.Free;
  R := TResourceStream.Create(HInstance, 'PALETTE', 'mytype');
  SetString(S, PChar(R.Memory), R.Size);
  WriteLn(S);
  R.Free;
  H := FindResource(HInstance, '#12', RT_RCDATA);
  WriteLn(H <> 0, ' ', SizeofResource(HInstance, H), ' ', Char(PByte(LockResource(LoadResource(HInstance, H)))^));
  WriteLn(FindResource(HInstance, 'NONE', RT_RCDATA) = 0, ' ', FindResource(0, 'HELLO', RT_BITMAP) = 0);
  try
    R := TResourceStream.Create(HInstance, 'NONE', RT_RCDATA);
  except
    on E: EResNotFound do WriteLn(E.Message);
  end;
  WriteLn(FmtLoadStr(1, ['you']));
  WriteLn(LoadStr(2));
  WriteLn(LoadStr(70), ' [', LoadStr(3), ']', ' [', LoadStr(700), ']');
  R := TResourceStream.Create(HInstance, 'BIN', RT_RCDATA);
  WriteLn(R.Size, ' ', LoadStr(33));
  R.Free;
end.
