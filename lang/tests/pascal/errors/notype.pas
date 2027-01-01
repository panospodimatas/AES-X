// error: 8: unknown type 'TNone'
program NoType;

type
  TA = class
    Name: string;
    procedure R;
    procedure S(A: TNone; B: Integer);
  end;

procedure TA.R;
begin
  Name := 'x';
end;

procedure TA.S(A: TNone; B: Integer);
begin
  WriteLn(A.Text, Name);
end;

begin
end.
