program unichars;
{ the Character unit: Unicode's kinds, cases, TCharHelper }
uses System.SysUtils, System.Character;
const
  W = 'Ab9 é Ω ж 中 😀 ½';
var
  I, N: Integer;
  C: Char;
  U: WideChar;
begin
  I := 1;
  while I <= Length(W) do
  begin
    Write(LongInt(ConvertToUtf32(W, I, N)), ':', Ord(TCharacter.GetUnicodeCategory(W, I)), ' ');
    Inc(I, N);
  end;
  WriteLn;
  WriteLn(TCharacter.ToUpper('straße éλж ǆ ÿ'), ' ', TCharacter.ToLower('ÀÉΩЖ Ǆ Ÿ'));
  C := 'x';
  WriteLn(C.IsLetter, ' ', C.IsDigit, ' ', C.ToUpper, ' ', C.IsInArray(['a', 'x']), ' ', #9.IsWhiteSpace, ' ', C.IsUpper);
  WriteLn(Char.IsLetter('é', 1), ' ', Char.IsPunctuation('a!', 2), ' ', '7'.IsDigit, ' ', 'a'.IsNumber);
  U := WideChar($3A9);
  WriteLn(U.IsUpper, ' ', Ord(U.ToLower), ' ', IsLetterOrDigit(U), ' ', U.IsSymbol);
  WriteLn(GetNumericValue('½', 1):0:2, ' ', GetNumericValue('Ⅷ', 1):0:0, ' ', '5'.GetNumericValue:0:0, ' ', TCharacter.GetNumericValue('a', 1):0:0, ' ', GetNumericValue('٣', 1):0:0);
  WriteLn(ConvertFromUtf32(UCS4Char($1F600)) = '😀', ' ', TUnicodeCategory.ucMathSymbol = TCharacter.GetUnicodeCategory('+', 1));
  WriteLn(TCharacter.ConvertToUtf32(WideChar($D83D), WideChar($DE00)) = $1F600);
  try
    TCharacter.IsLetter('abc', 4);
  except
    on E: EArgumentOutOfRangeException do WriteLn(E.Message);
  end;
end.
