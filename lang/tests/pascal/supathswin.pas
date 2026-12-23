program supathswin;
// not: linux freebsd netbsd web gemx tos (Windows's paths: drives, \\server\share, backslashes)
{ SysUtils' paths with drives and UNC names, as on Windows }
uses SysUtils;

begin
  WriteLn('relative ', ExtractRelativePath('C:\a\b\c\x.txt', 'C:\a\d\y.txt'));
  WriteLn('relative ', ExtractRelativePath('C:\a\b\', 'C:\a\b\c\y.txt'));
  WriteLn('relative ', ExtractRelativePath('C:\a\b\', 'D:\y.txt'));
  WriteLn('drive ', ExtractFileDrive('C:\x\y'), ' ', ExtractFileDrive('\\srv\share\x'), ' [', ExtractFileDrive('x\y'), ']');
  WriteLn('lead ', IncludeLeadingPathDelimiter('a'), ' ', ExcludeLeadingPathDelimiter('\a'), ' ', IsPathDelimiter('a\b', 2));
  WriteLn('concat ', ConcatPaths(['a', 'b\', '\c']));
  WriteLn('mixed ', IsPathDelimiter('a/b', 2), ' ', ExtractFileName('C:\x/y.txt'));
end.
