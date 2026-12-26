program xmlrd;
{ The xmlread unit: documents, entities, namespaces, the options, encodings, files, what is wrong and where }
{$APPTYPE CONSOLE}
{$MODE OBJFPC}
{$H+}
uses SysUtils, Classes, uriparser, dom, xmlread;

procedure Dump(N: TDOMNode; D: Integer);
var
  I: Integer; C: TDOMNode;
begin
  Write(StringOfChar(' ', D * 2), N.NodeType, ' ', N.NodeName, ' [', StringReplace(UTF8Encode(N.NodeValue), #10, '~', [rfReplaceAll]), ']');
  if N.NamespaceURI <> '' then
    Write(' {', N.NamespaceURI, '}');
  if N.HasAttributes then
    for I := 0 to N.Attributes.Length - 1 do
      Write(' ', N.Attributes[I].NodeName, '=', UTF8Encode(N.Attributes[I].NodeValue), BoolToStr(TDOMAttr(N.Attributes[I]).Specified, '', '(default)'));
  WriteLn;
  C := N.FirstChild;
  while C <> nil do
  begin
    Dump(C, D + 1);
    C := C.NextSibling;
  end;
end;

type
  TErrors = class
    procedure OnError(E: EXMLReadError);
  end;

procedure TErrors.OnError(E: EXMLReadError);
begin
  WriteLn('  error ', Ord(E.Severity), ' ', E.Line, ':', E.LinePos, ' ', E.ErrorMessage);
end;

{ W: V validate, P blanks, E entities, C no comments, T CDATA as text, N namespaces, D no doctype, X canonical }
procedure Read(const W, S: string; Max: Integer = 0);
var
  P: TDOMParser; I: TXMLInputSource; D: TXMLDocument; H: TErrors;
begin
  WriteLn('--- ', W);
  P := TDOMParser.Create; H := TErrors.Create; I := TXMLInputSource.Create(S); D := nil;
  P.OnError := @H.OnError;
  P.Options.Validate := Pos('V', W) > 0; P.Options.PreserveWhitespace := Pos('P', W) > 0;
  P.Options.ExpandEntities := Pos('E', W) > 0; P.Options.IgnoreComments := Pos('C', W) > 0;
  P.Options.CDSectionsAsText := Pos('T', W) > 0; P.Options.Namespaces := Pos('N', W) > 0;
  P.Options.DisallowDoctype := Pos('D', W) > 0; P.Options.MaxChars := Max;
  if Pos('X', W) > 0 then
    P.Options.CanonicalForm := True;
  try
    try
      P.Parse(I, D);
      Dump(D, 0);
      if (Pos('V', W) > 0) and (D.GetElementById('i1') <> nil) then
        WriteLn('i1: ', D.GetElementById('i1').NodeName);
    except
      on E: EXMLReadError do WriteLn(E.ClassName, ' ', E.Line);
    end;
  finally
    D.Free; I.Free; H.Free; P.Free;
  end;
end;

procedure Save(const Name, S: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(Name, fmCreate);
  F.WriteBuffer(S[1], Length(S));
  F.Free;
end;

{ (the web's tests on Windows: the folder's name is one that node cannot open) }
function Full(const Name: string): string;
begin
  Result := ExpandFileName(Name);
  if not FileExists(Result) then
    Result := Name;
end;

procedure Files;
var
  D: TXMLDocument; T: Text; E: TDOMElement; S: TStringStream; I: Integer; P: TDOMParser; Src: TXMLInputSource; N: TDOMNode;
begin
  WriteLn('=== files');
  Save('t.dtd', '<?xml version="1.0" encoding="utf-8"?>'#10'<!ELEMENT r (a|b)*><!ELEMENT a (#PCDATA|b)*><![INCLUDE[<!ENTITY x "from the DTD">]]>'#10
    + '<![IGNORE[<!ENTITY no "<![ x ]]>">]]><!ENTITY % pe "<!ELEMENT b EMPTY>">%pe;<!ATTLIST a f CDATA #FIXED "fx" id ID #IMPLIED><!NOTATION n SYSTEM "nn">');
  Save('t.ent', '<?xml encoding="iso-8859-1"?>caf'#$E9' <b/>');
  Save('t.xml', '<!DOCTYPE r SYSTEM "t.dtd" [<!ENTITY y SYSTEM "t.ent"><!ENTITY gif SYSTEM "t.gif" NDATA n>]>'#13#10'<r>'#13#10'<a id="q">&x;</a><a>&y;</a></r>');
  ReadXMLFile(D, Full('t.xml'));
  Dump(D, 0);
  for I := 0 to D.DocType.Entities.Length - 1 do
    Write(D.DocType.Entities[I].NodeName, ' ', TDOMEntity(D.DocType.Entities[I]).SystemID, ' ', TDOMEntity(D.DocType.Entities[I]).NotationName, '; ');
  WriteLn(D.DocType.Notations.Length, ' ', D.DocType.InternalSubset);
  E := D.DocumentElement;
  S := TStringStream.Create('two <c/> pieces');
  ReadXMLFragment(E, S);
  S.Free;
  WriteLn(E.ChildNodes.Count, ' ', E.LastChild.NodeValue);
  P := TDOMParser.Create;
  Src := TXMLInputSource.Create('<new/>tail');
  N := P.ParseWithContext(Src, E.FirstChild, xaInsertBefore);
  WriteLn(N.NodeName, ' ', E.FirstChild.NodeName);
  Src.Free; Src := TXMLInputSource.Create('<last/>');
  N := P.ParseWithContext(Src, E.LastChild, xaReplace);
  WriteLn(N.NodeName, ' ', E.LastChild.NodeName);
  N := P.ParseWithContext(Src, E, xaReplaceChildren);
  WriteLn(E.ChildNodes.Count, ' ', N.ParentNode = E);
  Src.Free;
  D.Free;
  P.ParseUri(FilenameToURI(Full('t.xml')), D);
  WriteLn(D.DocumentElement.NodeName);
  D.Free;
  P.Free;
  AssignFile(T, 't.xml'); Reset(T);
  ReadXMLFile(D, T);
  CloseFile(T);
  WriteLn(D.DocumentElement.ChildNodes.Count);
  D.Free;
  ReadDTDFile(D, Full('t.dtd'));
  WriteLn(D.DocType <> nil, ' ', D.DocumentElement = nil);
  D.Free;
  try
    ReadXMLFile(D, 'none.xml');
  except
    on X: EFOpenError do WriteLn(X.ClassName, ' ', D = nil);
  end;
  DeleteFile('t.dtd'); DeleteFile('t.ent'); DeleteFile('t.xml');
end;

{ an encoding of our own: each letter is the one after it }
function Rot(Context: Pointer; InBuf: PChar; var InCnt: Cardinal; OutBuf: PWideChar; var OutCnt: Cardinal): Integer; stdcall;
var
  I, N: Integer;
begin
  N := InCnt;
  if N > OutCnt then N := OutCnt;
  for I := 0 to N - 1 do
    if InBuf[I] in ['b'..'z'] then OutBuf[I] := WideChar(Ord(InBuf[I]) - 1) else OutBuf[I] := WideChar(Ord(InBuf[I]));
  Dec(InCnt, N); Dec(OutCnt, N);
  Result := N;
end;

function GetRot(const AEncoding: string; out Decoder: TDecoder): Boolean; stdcall;
begin
  Result := AEncoding = 'x-rot';
  if Result then
  begin
    Decoder.Context := nil; Decoder.Decode := @Rot; Decoder.Cleanup := nil;
  end;
end;

const
  Dtd = '<!DOCTYPE r ['#10'<!ELEMENT r (a+,(b|c)?,d*)><!ELEMENT a EMPTY><!ELEMENT b (#PCDATA)><!ELEMENT c (#PCDATA|a|b)*><!ELEMENT d (a?)>'#10
    + '<!ATTLIST a k (one|two) "one" i ID #REQUIRED ref IDREF #IMPLIED><!ATTLIST b t NMTOKEN #REQUIRED e ENTITY #IMPLIED>'#10
    + '<!NOTATION n1 SYSTEM "x"><!ENTITY pic SYSTEM "p.gif" NDATA n1>]>'#10;
  Ent = '<!DOCTYPE r [<!ENTITY e "ent <i>it</i> x"><!ENTITY f "&e; again"><!ENTITY g "g"><!ATTLIST r d CDATA "def &g;">]>'
    + '<r z="&g;&#32;q">&e; and &f; &g; &lt;&#65;&#x42;</r>';
  Ns = '<a xmlns="urn:1" xmlns:p="urn:2" p:x="1" x="2"> <p:b p:y="3"/> <c xmlns=""/><d xmlns:p="urn:3"><p:e/></d></a>';
  Bad: array[0..29] of string = ('', 'x', '<a>', '<a><b></a>', '<a/><b/>', '<a x="1" x="2"/>', '<a x=1/>', '<a>&nope;</a>', '<a>]]></a>',
    '<a b="<"/>', '<a>'#10'  <!-- x', '<a><![CDATA[x', '<a>&#0;</a>', '<a>'#1'</a>', '<a>'#$C3'</a>', '<?xml version="2.0"?><a/>', '<?xml version="1.0" encoding="koi9"?><a/>',
    ' <?xml version="1.0"?><a/>', '<a><?XML x?></a>', '<1/>', '<a b/>', '<a b="1"c="2"/>', '</a>', '<!DOCTYPE a [<!ENTITY x "&y;"><!ENTITY y "&x;">]><a>&x;</a>',
    '<!DOCTYPE a [<!ELEMENT a (b,c|d)>]><a/>', '<!DOCTYPE a [<!ENTITY x "<b>">]><a>&x;</b></a>', '<a>x</a >y', '<a'#10'b="1"'#10'b="2"/>', '<!DOCTYPE a [ <!FOO> ]><a/>', '<a>x --> <!-- a -- b --></a>');
var
  I: Integer;
begin
  Read('', '<?xml version="1.0" encoding="utf-8"?>'#13#10'<!-- c --><a x="1" yy=''2''>  text <b/> tail <![CDATA[ <raw> ]]><?pi data?>'#13'end</a><?after?>');
  Read('PC', '<a>'#10' <b> </b> x<!-- no -->y </a>');
  Read('T', '<a>x<![CDATA[<&]]>y</a>');
  Read('', Ent);
  Read('EN', Ent);
  Read('N', Ns);
  Read('XC', '<!DOCTYPE a [<!ATTLIST a d CDATA "v">]><!-- c --><?p q?><a xmlns:p="u"><b xmlns:p="u"/></a><?z?>');
  Read('N', '<a p:x="1"/>'); Read('N', '<p:a/>'); Read('N', '<a xmlns:p="u" xmlns:q="u" p:x="1" q:x="2"/>'); Read('N', '<a xmlns:p=""/>'); Read('N', '<a xmlns:xml="u"/>');
  Read('V', Dtd + '<r><a i="i1"/><a i="i2" ref="i1" k="two"/><b t="tok" e="pic">hello</b><d><a i="i3"/></d></r>');
  Read('V', Dtd + '<r><a i="i1" k="three" zz="1"/><a i="i1" ref="i9"/><a/><c>x<d/></c><b t="a b">t</b>text<e/></r>');
  Read('V', '<a/>');
  Read('D', '<!DOCTYPE a><a/>');
  Read('E', '<!DOCTYPE a [<!ENTITY x "0123456789"><!ENTITY y "&x;&x;&x;&x;&x;&x;&x;&x;"><!ENTITY z "&y;&y;&y;&y;&y;">]><a>&z;</a>', 300);
  Read('', #$FF#$FE'<'#0'a'#0'>'#0#$B1#3'<'#0'/'#0'a'#0'>'#0);
  Read('', #$FE#$FF#0'<'#0'a'#0'/'#0'>');
  Read('', #$EF#$BB#$BF'<a>'#$CE#$B1'</a>');
  Read('', '<?xml version="1.0" encoding="ISO-8859-1"?><a b="'#$E9'">'#$FC'</a>');
  Read('', '<?xml version="1.1"?><a b="&#1;">x'#$C2#$85'y</a>');
  RegisterDecoder(@GetRot);
  Read('', '<?xml version="1.0" encoding="x-rot"?><mjtu>ifmmp</mjtu>');
  WriteLn('=== errors');
  for I := 0 to High(Bad) do
    if Bad[I] <> '' then
      Read(IntToStr(I), Bad[I]);
  Files;
end.
