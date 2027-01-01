program netencode;
{ TNetEncoding: Base64, URL, HTML }
uses System.SysUtils, System.Classes, System.NetEncoding;
var
  S: string;
  A, B: TStringStream;
  E: TBase64Encoding;
begin
  S := StringOfChar('x', 60);
  WriteLn(TNetEncoding.Base64.Encode(S));
  WriteLn(TNetEncoding.Base64String.Encode(S), ' ', TNetEncoding.Base64.Decode(TNetEncoding.Base64.Encode(S)) = S);
  WriteLn(TNetEncoding.Base64.Encode('a'), ' ', TNetEncoding.Base64.Encode('ab'), ' ', TNetEncoding.Base64URL.Encode('a?>~ÿ'), ' ', TNetEncoding.Base64.Encode('a?>~ÿ'));
  WriteLn(TNetEncoding.Base64URL.Decode('YT8-fsO_'), ' ', Length(TNetEncoding.Base64.DecodeStringToBytes('AAEC'#13#10'Aw==')), ' [', TNetEncoding.Base64.Encode(''), ']');
  WriteLn(TNetEncoding.Base64.EncodeBytesToString(TBytes.Create(1, 2, 3)));
  WriteLn(TNetEncoding.URL.Encode('a b+c/d?é=100%&x*-._~'), ' ', TNetEncoding.URL.Decode('a+b%2Bc%2Fd%C3%A9'));
  WriteLn(TNetEncoding.URL.EncodePath('/my dir/ü.txt'), ' ', TNetEncoding.URL.EncodeQuery('a b&c'), ' ', TURLEncoding.URLDecode('a+b', False));
  WriteLn(TNetEncoding.HTML.Encode('<a href="x">&''é'), ' ', TNetEncoding.HTML.Decode('&lt;b&gt; &amp;&nbsp;&eacute;&#233;&#x3A9; &euro;&bad; & &quot;&#39;'));
  A := TStringStream.Create('stream');
  B := TStringStream.Create('');
  WriteLn(TNetEncoding.Base64.Encode(A, B), ' ', B.DataString);
  A.Free;
  B.Free;
  E := TBase64Encoding.Create(8, '|');
  WriteLn(E.Encode('0123456789abcdef'));
  E.Free;
  try
    TNetEncoding.URL.Decode('%zz');
  except
    on X: Exception do WriteLn(X.ClassName, ': ', X.Message);
  end;
end.
