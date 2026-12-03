// error: 8: unknown name 'Inner'
program InlineScope;

begin
  begin
    var Inner := 1;
  end;
  WriteLn(Inner);
end.
