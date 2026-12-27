program fpttf1;
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
{ TrueType fonts: what a font's file says, a font of only some characters, and the list of fonts }
uses SysUtils, Classes, fpTTFEncodings, fpParseTTF, fpFontTextMapping, fpTTFSubsetter, fpTTF;

{$I tinyfont.inc}

procedure Show(const FileName: string);
const
  Codes: array[0..8] of Word = (32, 65, 66, 67, $C1, $3B1, $20AC, $2000, $FFFF);
var
  F: TTFFileInfo;
  I: Integer;
begin
  F := TTFFileInfo.Create;
  try
    F.LoadFromFile(FileName);
    WriteLn('[', F.PostScriptName, '] [', F.FamilyName, '] [', F.HumanFriendlyName, '] ', F.Bold, ' ', F.Embeddable);
    WriteLn(F.Head.UnitsPerEm, ' ', F.Ascender, ' ', F.Descender, ' ', F.Leading, ' ', F.CapHeight, ' ', F.StemV, ' ',
      F.Flags, ' ', F.ItalicAngle:0:1, ' [', F.BBox, '] ', F.MaxP.numGlyphs, ' ', F.HHead.numberOfHMetrics);
    for I := 0 to High(Codes) do
      Write(F.GetGlyphIndex(Codes[I]), ':', F.GetAdvanceWidth(F.GetGlyphIndex(Codes[I])), ' ');
    WriteLn;
  finally
    F.Free;
  end;
end;

procedure Subset;
var
  F: TTFFileInfo;
  L: TTextMappingList;
  S: TFontSubsetter;
  I: Integer;
begin
  F := TTFFileInfo.Create;
  L := TTextMappingList.Create;
  F.LoadFromFile('tiny1.ttf');
  L.Add($20AC, F.GetGlyphIndex($20AC));
  L.Add($C1, F.GetGlyphIndex($C1));
  WriteLn(L.Add($20AC, 9), ' ', L.Count, ' ', L.Contains(5), ' ', L.ContainsCharID(65), ' ', L.GetMaxGlyphID);
  S := TFontSubsetter.Create(F, L);
  S.SaveToFile('tiny2.ttf');
  S.Free;
  for I := 0 to L.Count - 1 do
    Write(L[I].CharID, ':', L[I].GlyphID, ':', L[I].NewGlyphID, ' ');
  WriteLn;
  L.Free;
  F.Free;
end;

procedure SubsetTables;
var
  F: TTFFileInfo;
  E: TTableDirectoryEntry;
begin
  F := TTFFileInfo.Create;
  F.LoadFromFile('tiny2.ttf');
  WriteLn(F.MaxP.numGlyphs, ' ', F.HHead.numberOfHMetrics, ' ', F.GetTableDirEntry('glyf', E), ' ',
    F.GetTableDirEntry('name', E));
  { .notdef, the accented A, its two parts, the euro }
  WriteLn(F.GetAdvanceWidth(0), ' ', F.GetAdvanceWidth(1), ' ', F.GetAdvanceWidth(2), ' ', F.GetAdvanceWidth(3), ' ',
    F.GetAdvanceWidth(4));
  F.Free;
end;

procedure Encodings;
var
  F: TTFFileInfo;
  N: PTTFEncodingNames;
  V: PTTFEncodingValues;
begin
  WriteLn(Ord(GetEncoding('CP1252')), ' ', Ord(GetEncoding('iso_8859_7')), ' ', Ord(GetEncoding('nothing')));
  GetEncodingTables(tecp1253, N, V);
  WriteLn(N^[65], ' ', V^[65], ' ', N^[$E1], ' ', V^[$E1], ' ', N^[$80], ' ', V^[$80]);
  GetEncodingTables(teUnknown, N, V);
  WriteLn(N = nil, ' ', V = nil);
  F := TTFFileInfo.Create;
  F.LoadFromFile('tiny1.ttf');
  F.PrepareFontDefinition('cp1253', True);
  WriteLn(F.CharWidth[32], ' ', F.CharWidth[65], ' ', F.CharWidth[$80], ' ', F.CharWidth[$E1], ' ', F.CharWidth[90], ' ',
    F.MissingWidth);
  F.Free;
end;

procedure Fonts;
var
  C: TFPFontCacheList;
  I: TFPFontCacheItem;
  D: Single;
begin
  C := TFPFontCacheList.Create;
  C.Add(TFPFontCacheItem.Create('tiny1.ttf'));
  C.Add(TFPFontCacheItem.Create('tiny3.ttf'));
  WriteLn(C.Count, ' ', C.DPI, ' ', C.PointSizeInPixels(72):0:2);
  I := C.Find('Tiny Test', True, True);
  WriteLn(I.PostScriptName, ' ', I.IsBold, ' ', I.IsItalic, ' ', I.IsRegular);
  WriteLn(C.Find('TinyTest').FileName, ' ', C.Find('nothing') = nil, ' ', C.Find('Tiny Test', True, False) = nil);
  WriteLn(C.FindPostScriptFontName('TinyTest', True, True));
  I := C.Items[0];
  WriteLn(I.TextWidth('AB', 0):0:1, ' ', I.TextWidth('AB', 12):0:3);
  WriteLn(I.TextHeight('A', 12, D):0:3, ' ', D:0:3);
  C.Free;
end;

begin
  MakeFont('tiny1.ttf', 'Tiny Test', '', 64);
  MakeFont('tiny3.ttf', 'Tiny Test', 'Bold Italic', 33);
  Show('tiny1.ttf');
  Show('tiny3.ttf');
  Subset;
  SubsetTables;
  Encodings;
  Fonts;
  try
    Show('fpttf1.pas');
  except
    on E: Exception do
      WriteLn(E.ClassName = 'EFOpenError', ' ', E is ETTF);
  end;
  DeleteFile('tiny1.ttf');
  DeleteFile('tiny2.ttf');
  DeleteFile('tiny3.ttf');
end.
