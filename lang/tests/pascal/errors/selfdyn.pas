// error: 4: the type 'TTest' cannot be used inside its own declaration (only ^TTest can)
type
  TTest = record
    F: array of TTest;
  end;
begin
end.
