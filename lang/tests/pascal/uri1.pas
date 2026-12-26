program uri1;

{ URIParser: addresses taken apart, put together, and relative ones resolved. As Free Pascal }

uses
  SysUtils, URIParser;

procedure Show(const S: string);
var
  U: TURI;
begin
  U := ParseURI(S);
  WriteLn(S);
  WriteLn('  ', U.Protocol, '|', U.Username, '|', U.Password, '|', U.Host, '|', U.Port, '|', U.Path, '|', U.Document,
    '|', U.Params, '|', U.Bookmark, '|', U.HasAuthority);
  WriteLn('  ', EncodeURI(U), ' ', IsAbsoluteURI(S));
end;

procedure Join(const A, B: string);
var
  R: string;
begin
  if ResolveRelativeURI(A, B, R) then
    WriteLn(B, ' -> ', R)
  else
    WriteLn(B, ' -> nothing');
end;

const
  Base = 'http://me:pw@host:81/a/b/c.html?q=1#mark';
var
  U: TURI;
  F: string;
begin
  Show('http://www.example.com/');
  Show('HTTPS://user:pass@www.example.com:8080/some/path/doc.html?x=1&y=2#here');
  Show('http://host');
  Show('ftp://me@host/%7Ename/a%20b');
  Show('http://[::1]:80/x');
  Show('mailto:someone@example.com');
  Show('/just/a/path');
  Show('doc');
  Show('../up/..');
  Show('');
  U := ParseURI('//host/x%20y', 'http', 80, False);
  WriteLn(U.Protocol, ' ', U.Port, ' ', U.Document);
  Join(Base, 'd.html');
  Join(Base, './d/e?z');
  Join(Base, '../d');
  Join(Base, '../../../d');
  Join(Base, '/d');
  Join(Base, '//other/d');
  Join(Base, '?q=2');
  Join(Base, '#there');
  Join(Base, 'ftp://x/y');
  Join('a/b', 'c');
  WriteLn(FilenameToURI('dir' + PathDelim + 'a b.txt'));
  WriteLn(URIToFilename('file:dir/a%20b.txt', F), ' ', F = 'dir' + PathDelim + 'a b.txt');
  WriteLn(URIToFilename('http://x/y', F));
end.
