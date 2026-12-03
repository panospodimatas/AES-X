program ExceptTest;
{ exceptions: raise, try except on, try finally, raise again, Exit through finally, strings released }

type
  EMyError = class(Exception)
    Code: Integer;
    constructor Create(const Msg: string; ACode: Integer);
  end;
  EOther = class(Exception);

constructor EMyError.Create(const Msg: string; ACode: Integer);
begin
  inherited Create(Msg);
  Code := ACode;
end;

procedure Fail(N: Integer);
var
  S: string;
begin
  S := 'failing ';
  S := S + 'now';
  if N = 1 then
    raise EMyError.Create('my error', 42);
  if N = 2 then
    raise EOther.Create('other error');
  WriteLn('no error');
end;

function Guarded(N: Integer): string;
begin
  Result := 'start';
  try
    try
      Fail(N);
      Result := Result + ' ok';
    finally
      Result := Result + ' finally';
    end;
  except
    on E: EMyError do
      Result := Result + ' my(' + E.Message + ')';
    on E: Exception do
      Result := Result + ' any(' + E.ClassName + ': ' + E.Message + ')';
  end;
end;

function EarlyExit(N: Integer): Integer;
begin
  Result := 0;
  try
    if N > 0 then
    begin
      Result := 1;
      Exit;
    end;
    Result := 2;
  finally
    WriteLn('finally of EarlyExit(', N, ')');
  end;
end;

procedure Again;
begin
  try
    Fail(2);
  except
    on E: EOther do
    begin
      WriteLn('again: ', E.Message);
      raise;
    end;
  end;
end;

var
  I, Count: Integer;
begin
  WriteLn(Guarded(0));
  WriteLn(Guarded(1));
  WriteLn(Guarded(2));
  WriteLn(EarlyExit(1), ' ', EarlyExit(0));
  try
    Again;
  except
    on E: Exception do
      WriteLn('outer: ', E.ClassName);
  end;
  Count := 0;
  for I := 1 to 5 do
  begin
    try
      if Odd(I) then
        raise EMyError.Create('odd', I);
      Inc(Count);
    except
      on E: EMyError do
      begin
        Inc(Count, 10);
        if E.Code = 5 then
          Break;
      end;
    end;
  end;
  WriteLn('count ', Count);
  try
    raise Exception.Create('plain');
  except
    WriteLn('caught without on');
  end;
end.
