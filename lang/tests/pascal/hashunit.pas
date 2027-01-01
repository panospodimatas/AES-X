program hashunit;
{ THashMD5, THashSHA1, THashSHA2, HMAC, FNV, lookup3; the values are another language's }
uses System.SysUtils, System.Classes, System.Hash;
var
  H: THashSHA2;
  M: THashMD5;
  V: THashSHA2.TSHA2Version;
  S: TStringStream;
  I: Integer;
begin
  WriteLn(THashMD5.GetHashString('abc'), ' ', THashMD5.GetHashString(''));
  WriteLn(THashSHA1.GetHashString('abc'));
  for V := Low(V) to High(V) do
    WriteLn(THashSHA2.GetHashString('abc', V));
  WriteLn(THashSHA2.GetHashString('abc') = THashSHA2.GetHashString('abc', THashSHA2.TSHA2Version.SHA256));
  H := THashSHA2.Create(THashSHA2.TSHA2Version.SHA512);
  M := THashMD5.Create;
  for I := 1 to 1000 do
  begin
    H.Update('0123456789é');
    M.Update('0123456789é');
  end;
  WriteLn(H.HashAsString, ' ', H.GetBlockSize, ' ', H.GetHashSize);
  WriteLn(M.HashAsString);
  S := TStringStream.Create(StringOfChar('a', 1000));
  WriteLn(THashSHA1.GetHashString(S));
  S.Free;
  WriteLn(THashMD5.GetHMAC('what do ya want for nothing?', 'Jefe'));
  WriteLn(THashSHA2.GetHMAC('what do ya want for nothing?', 'Jefe'));
  WriteLn(THash.DigestAsString(THashSHA2.GetHMACAsBytes('x', StringOfChar('k', 200), THashSHA2.TSHA2Version.SHA384)));
  WriteLn(THash.DigestAsStringGUID(THashMD5.GetHashBytes('abc')));
  WriteLn(THashBobJenkins.GetHashString('Four score and seven years ago'), ' ', THashBobJenkins.GetHashString(''));
  WriteLn(THashFNV1a32.GetHashString('foobar'), ' ', THashFNV1a64.GetHashString('foobar'), ' ', Length(THash.GetRandomString(40)), ' ', THash.ToBigEndian(Cardinal($01020304)) = NtoBE(Cardinal($01020304)));
end.
