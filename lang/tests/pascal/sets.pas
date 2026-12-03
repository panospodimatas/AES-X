program Sets;
type
  TDay = (Mon, Tue, Wed, Thu, Fri, Sat, Sun);
  TDays = set of TDay;
var
  Week, WeekEnd, Work: TDays;
  D: TDay;
  Vowels: set of Char;
  C: Char;
  N: Integer;
begin
  Week := [Mon..Sun];
  WeekEnd := [Sat, Sun];
  Work := Week - WeekEnd;
  for D := Mon to Sun do
    if D in Work then Write(Ord(D));
  WriteLn;
  Include(Work, Sat);
  Exclude(Work, Mon);
  for D := Mon to Sun do
    if D in Work then Write(Ord(D));
  WriteLn;
  WriteLn(WeekEnd <= Week, ' ', Week <= WeekEnd, ' ', WeekEnd * Work = [Sat]);
  Vowels := ['a', 'e', 'i', 'o', 'u'];
  N := 0;
  for C := 'a' to 'z' do
    if C in Vowels then Inc(N);
  WriteLn(N);
  if not (5 in [1..4, 6]) then WriteLn('no five');
  N := 3;
  if N in [1, N + 1, 3] then WriteLn('three');
end.
