program xmlwr;
{ The xmlwrite unit: what is escaped, indenting, the document type, namespaces, and files read back }
{$APPTYPE CONSOLE}
{$MODE OBJFPC}
{$H+}
uses SysUtils, Classes, dom, xmlread, xmlwrite;

{ the system's line ends as #10 }
procedure Show(const S: string);
begin
  WriteLn('[', StringReplace(S, #13, '', [rfReplaceAll]), ']');
end;

procedure W(N: TDOMNode);
var
  S: TStringStream;
begin
  S := TStringStream.Create('');
  try
    try
      WriteXML(N, S);
    except
      on X: Exception do WriteLn(X.ClassName, ' ', X.Message);
    end;
    Show(S.DataString);
  finally
    S.Free;
  end;
end;

{ read, written }
procedure RT(const Src: string; Ns, Exp: Boolean);
var
  P: TDOMParser; I: TXMLInputSource; D: TXMLDocument;
begin
  P := TDOMParser.Create; I := TXMLInputSource.Create(Src); D := nil;
  P.Options.Namespaces := Ns; P.Options.ExpandEntities := Exp;
  try
    try
      P.Parse(I, D);
      W(D);
    except
      on X: Exception do WriteLn(X.ClassName, ' ', X.Message);
    end;
  finally
    D.Free; I.Free; P.Free;
  end;
end;

procedure Plain;
var
  D: TXMLDocument; R, E, F: TDOMElement;
begin
  D := TXMLDocument.Create;
  R := D.CreateElement('root'); D.AppendChild(R);
  R['a'] := '<"&''>'#9#10#13; R['b'] := '';
  E := D.CreateElement('e'); R.AppendChild(E);
  E.AppendChild(D.CreateTextNode('a<b>&c'#13#10'd'#10'e'#13'f'#9'"'));
  R.AppendChild(D.CreateElement('empty')); R.AppendChild(D.CreateComment('one'#10'two'));
  R.AppendChild(D.CreateCDATASection('x]]>y]]'));
  R.AppendChild(D.CreateProcessingInstruction('p', 'q r')); R.AppendChild(D.CreateProcessingInstruction('p', ''));
  F := D.CreateElement('f'); R.AppendChild(F);
  F.AppendChild(D.CreateElement('g')); F.AppendChild(D.CreateTextNode('t')); F.AppendChild(D.CreateElement('h'));
  D.StylesheetType := 'text/xsl'; D.StylesheetHRef := 'a.xsl'; D.XMLStandalone := True;
  W(D); W(E); W(F); W(R.GetAttributeNode('a'));
  E.TextContent := 'bad'#1; W(E);
  E.TextContent := UTF8Decode(#$CE#$B1#$E4#$B8#$AD#$F0#$9F#$98#$80); W(E);
  D.Free;
end;

procedure Spaces;
var
  D: TXMLDocument; R, E, F: TDOMElement;
begin
  D := TXMLDocument.Create;
  R := D.CreateElementNS('urn:a', 'p:root'); D.AppendChild(R);
  R.SetAttributeNS('urn:b', 'q:x', '1'); R.SetAttributeNS('urn:b', 'y', '2'); R.SetAttributeNS('urn:c', 'p:z', '3');
  E := D.CreateElementNS('', 'plain'); R.AppendChild(E);
  F := D.CreateElementNS('urn:d', 'deflt'); E.AppendChild(F);
  F.AppendChild(D.CreateElementNS('', 'back')); F.AppendChild(D.CreateElementNS('urn:d', 'same'));
  F.SetAttributeNS('http://www.w3.org/XML/1998/namespace', 'xml:lang', 'el');
  W(D);
  D.Free;
end;

{ declarations that Free Pascal's writes twice, or that are not XML 1.0; attributes with the same name }
procedure Odd;
var
  D: TXMLDocument; R, E: TDOMElement;
begin
  D := TXMLDocument.Create;
  R := D.CreateElementNS('urn:a', 'root'); D.AppendChild(R);
  R['xmlns'] := 'urn:b'; R['xmlns:q'] := 'urn:q';
  E := D.CreateElementNS('urn:a', 'e'); R.AppendChild(E);
  E.SetAttributeNS('http://www.w3.org/2000/xmlns/', 'xmlns:p', '');
  E.SetAttributeNS('urn:1', 'k', 'one'); E.SetAttributeNS('urn:2', 'k', 'two'); E.SetAttributeNS('urn:3', 'k', 'three');
  WriteLn(E['k'], ' ', E.GetAttributeNS('urn:1', 'k'), ' ', E.GetAttributeNS('urn:2', 'k'));
  W(D);
  D.Free;
end;

procedure Files;
var
  D: TXMLDocument; R: TDOMElement; O: TDOMWriter; S: TStringStream; T: Text;
begin
  D := TXMLDocument.Create;
  R := D.CreateElement('r'); D.AppendChild(R);
  R.AppendChild(D.CreateElement('s')).AppendChild(D.CreateElement('t'));
  S := TStringStream.Create('');
  O := TDOMWriter.Create(S, D);
  O.UseTab := True; O.IndentSize := 1; O.LineBreak := '~';
  O.WriteNode(D);
  O.Free;
  Show(S.DataString);
  S.Free;
  WriteXMLFile(D, 'xmlwr.tmp'); D.Free;
  ReadXMLFile(D, 'xmlwr.tmp'); W(D);
  AssignFile(T, 'xmlwr.tmp'); Rewrite(T); WriteXMLFile(D, T); CloseFile(T); D.Free;
  Reset(T); ReadXMLFile(D, T); CloseFile(T); W(D); D.Free;
  DeleteFile('xmlwr.tmp');
end;

const
  Ent = '<!DOCTYPE r [<!ENTITY e "x<b/>y">'#10'<!ENTITY f "ff"><!ATTLIST r d CDATA "v">]><r k="1&f;2">&e; z &f;</r>';
begin
  Plain;
  Spaces;
  RT('<!DOCTYPE r PUBLIC "pp" "nofile.dtd" [<!ENTITY e "x<b/>y">'#10'<!ATTLIST r d CDATA "v">]><r k="1&e2;"/>', False, False);
  RT(Ent, False, False);
  RT(Ent, True, True);
  RT('<a xmlns="u1" xmlns:p="u2"><p:b xmlns:p="u2" p:c="1" d="2"/><c xmlns=""/><d xmlns:p="u3" p:q="4"/></a>', True, True);
  RT('<?xml version="1.0" standalone="yes"?><!-- a --><a/><!-- b --><?c d?>', True, True);
  Files;
  Odd;
end.
