program hashes;

{ Free Pascal's base64, md5, sha1 and crc units: the RFCs' and FIPS's test vectors, strings and streams,
  strict and MIME decoding, a file's hash }

uses
  SysUtils, Classes, base64, md5, sha1, crc;

const
  Vectors: array[0..6] of string = ('', 'a', 'abc', 'message digest', 'abcdefghijklmnopqrstuvwxyz',
    'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789',
    '12345678901234567890123456789012345678901234567890123456789012345678901234567890');

var
  I: Integer;
  S, T: string;
  Mem: TStringStream;
  Enc: TBase64EncodingStream;
  Dec: TBase64DecodingStream;
  Buf: array[0..63] of Char;
  N: Integer;
  C32: Cardinal;
  C64: QWord;
  Ctx: TMD5Context;
  D: TMD5Digest;
  SCtx: TSHA1Context;
  SD: TSHA1Digest;
  F: TFileStream;
  Big: string;

begin
  { base64 }
  for I := 0 to 6 do
    WriteLn('b64 "', Copy(Vectors[I], 1, 12), '" ', EncodeStringBase64(Vectors[I]));
  for I := 1 to 6 do
  begin
    S := Copy('foobar', 1, I);
    T := EncodeStringBase64(S);
    WriteLn('rfc4648 ', S, ' ', T, ' ', DecodeStringBase64(T) = S, ' ', DecodeStringBase64(T, True) = S);
  end;
  WriteLn('mime "', DecodeStringBase64('Zm9v' + #13#10 + 'YmFy'), '"');
  WriteLn('mime junk "', DecodeStringBase64('Zm9v!!YmFy'), '"');
  WriteLn('mime pad "', DecodeStringBase64('Zm8=Zm9v'), '"');
  try
    DecodeStringBase64('Zm9v!!YmFy', True);
    WriteLn('strict junk: no exception');
  except
    on E: EBase64DecodingException do WriteLn('strict junk: EBase64DecodingException');
  end;
  try
    DecodeStringBase64('Zm9vY', True);
    WriteLn('strict short: no exception');
  except
    on E: EBase64DecodingException do WriteLn('strict short: EBase64DecodingException');
  end;
  Big := '';
  for I := 0 to 255 do
    Big := Big + Chr(I);
  WriteLn('all bytes back ', DecodeStringBase64(EncodeStringBase64(Big)) = Big);
  WriteLn('utf8 ', EncodeStringBase64('Καλημέρα'));

  { the streams }
  Mem := TStringStream.Create('');
  Enc := TBase64EncodingStream.Create(Mem);
  Enc.Write(PChar('Hello, ')^, 7);
  Enc.Write(PChar('world')^, 5);
  Enc.Free;
  WriteLn('enc stream ', Mem.DataString);
  Mem.Position := 0;
  Dec := TBase64DecodingStream.Create(Mem, bdmStrict);
  N := Dec.Read(Buf, SizeOf(Buf));
  SetString(T, PChar(@Buf[0]), N);
  WriteLn('dec stream ', N, ' "', T, '" ', Dec.EOF);
  Dec.Free;
  Mem.Free;

  { md5, md4, md2 (RFC 1321, 1320, 1319) }
  for I := 0 to 6 do
    WriteLn('md5 "', Copy(Vectors[I], 1, 12), '" ', MD5Print(MD5String(Vectors[I])));
  for I := 0 to 6 do
    WriteLn('md4 "', Copy(Vectors[I], 1, 12), '" ', MD4Print(MD4String(Vectors[I])));
  for I := 0 to 6 do
    WriteLn('md2 "', Copy(Vectors[I], 1, 12), '" ', MD2Print(MD2String(Vectors[I])));
  MD5Init(Ctx);
  S := 'The quick brown fox ';
  MD5Update(Ctx, PChar(S)^, Length(S));
  S := 'jumps over the lazy dog';
  MD5Update(Ctx, PChar(S)^, Length(S));
  MD5Final(Ctx, D);
  WriteLn('md5 parts ', MD5Print(D), ' ', MD5Match(D, MD5String('The quick brown fox jumps over the lazy dog')));
  WriteLn('md5 utf8 ', MD5Print(MD5String('Καλημέρα')));
  WriteLn('md5 256 ', MD5Print(MD5String(Big)));

  { sha1 (FIPS 180) }
  for I := 0 to 6 do
    WriteLn('sha1 "', Copy(Vectors[I], 1, 12), '" ', SHA1Print(SHA1String(Vectors[I])));
  WriteLn('sha1 448 ', SHA1Print(SHA1String('abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq')));
  SHA1Init(SCtx);
  for I := 1 to 1000 do
  begin
    S := StringOfChar('a', 1000);
    SHA1Update(SCtx, PChar(S)^, Length(S));
  end;
  SHA1Final(SCtx, SD);
  WriteLn('sha1 million a ', SHA1Print(SD));
  WriteLn('sha1 match ', SHA1Match(SHA1String('abc'), SHA1String('abc')), ' ', SHA1Match(SHA1String('abc'), SHA1String('abd')));

  { crc32, crc64 }
  C32 := crc32(0, nil, 0);
  WriteLn('crc32 start ', C32);
  S := '123456789';
  WriteLn('crc32 check ', IntToHex(crc32(C32, PByte(PChar(S)), Length(S)), 8));
  C32 := crc32(0, nil, 0);
  C32 := crc32(C32, PByte(PChar(S)), 4);
  C32 := crc32(C32, PByte(PChar(S)) + 4, 5);
  WriteLn('crc32 parts ', IntToHex(C32, 8));
  WriteLn('crc32 table ', IntToHex(get_crc32_table[1], 8), ' ', IntToHex(get_crc32_table[255], 8));
  C64 := crc64(0, nil, 0);
  WriteLn('crc64 start ', IntToHex(C64, 16));
  WriteLn('crc64 check ', IntToHex(crc64(C64, PByte(PChar(S)), Length(S)), 16));
  WriteLn('crc64 table ', IntToHex(get_crc64_table[1], 16));

  { a file }
  F := TFileStream.Create('hashes.tmp', fmCreate);
  F.WriteBuffer(PChar(Big)^, Length(Big));
  F.Free;
  WriteLn('md5 file ', MD5Print(MD5File('hashes.tmp')), ' ', MD5Match(MD5File('hashes.tmp'), MD5String(Big)));
  WriteLn('sha1 file ', SHA1Print(SHA1File('hashes.tmp', 100)), ' ', SHA1Match(SHA1File('hashes.tmp'), SHA1String(Big)));
  DeleteFile('hashes.tmp');
end.
