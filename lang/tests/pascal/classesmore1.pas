program classesmore1;

{ What the HTTP client's units needed of SysUtils and Classes: exceptions with a help context, TStrings.GetNameValue,
  TRawByteStringStream, a TStringStream from nothing. As Free Pascal }

uses
  SysUtils, Classes;

type
  EMine = class(Exception);

var
  L: TStringList;
  R: TRawByteStringStream;
  S: TStringStream;
  N, V: string;
  I: Integer;
begin
  try
    raise EMine.CreateHelp('with help', 42);
  except
    on E: Exception do
      WriteLn(E.ClassName, ' ', E.Message, ' ', E.HelpContext);
  end;
  try
    raise EMine.CreateFmtHelp('%s and %d', ['text', 7], 43);
  except
    on E: Exception do
    begin
      E.HelpContext := E.HelpContext + 1;
      WriteLn(E.Message, ' ', E.HelpContext);
    end;
  end;
  L := TStringList.Create;
  L.Add('name=value=more');
  L.Add('nothing');
  L.Add('=empty');
  L.Add('');
  for I := 0 to L.Count - 1 do
  begin
    L.GetNameValue(I, N, V);
    WriteLn('[', N, '] [', V, ']');
  end;
  L.Free;
  R := TRawByteStringStream.Create('some bytes');
  WriteLn(R.Size, ' ', R.Position, ' ', R.DataString);
  R.Position := 5;
  WriteLn(R.ReadString(3), ' ', R.Position, ' ', R.ReadString(100), ' ', R.Position);
  R.WriteString(' and more');
  WriteLn(R.DataString, ' ', R.Size);
  R.Free;
  R := TRawByteStringStream.Create;
  WriteLn(R.Size, ' [', R.DataString, ']');
  R.Free;
  S := TStringStream.Create;
  S.WriteString('text');
  WriteLn(S.DataString, ' ', S.Size);
  S.Free;
end.
