program xmldom;
{ The dom unit: a document made, changed, searched and copied; what is refused }
{$MODE OBJFPC}
{$H+}
{$APPTYPE CONSOLE}
uses SysUtils, Classes, dom;
procedure Dump(N: TDOMNode; D: Integer);
var i: Integer; c: TDOMNode;
begin
  Write(StringOfChar(' ', D*2), N.NodeType, ' ', N.NodeName, ' [', N.NodeValue, '] L=', N.LocalName, ' P=', N.Prefix, ' U=', N.NamespaceURI);
  if N.HasAttributes then
    for i := 0 to N.Attributes.Length-1 do Write(' @', N.Attributes[i].NodeName, '=', N.Attributes[i].NodeValue);
  WriteLn;
  c := N.FirstChild;
  while c <> nil do begin Dump(c, D+1); c := c.NextSibling; end;
end;
var
  Doc, D2: TXMLDocument; R, E, F: TDOMElement; T: TDOMText; L: TDOMNodeList; i: Integer; Fr: TDOMDocumentFragment;
procedure Try1(K: Integer);
begin
  try
    case K of
      1: Doc.CreateElement('1a');
      2: Doc.AppendChild(Doc.CreateElement('x'));
      3: R.AppendChild(D2.CreateElement('y'));
      4: E.AppendChild(R);
      5: R.RemoveChild(Doc.CreateElement('q'));
      6: T.InsertData(99, 'x');
      7: Doc.CreateElementNS('', 'a:b');
      8: Doc.CreateElementNS('u', 'xml:b');
      9: Doc.CreateElementNS('u', 'a:b:c');
      10: Doc.CreateAttributeNS('u', 'xmlns');
      11: R.AppendChild(Doc);
      12: T.AppendChild(E);
      13: Doc.XMLVersion := '2.0';
      14: R.Attributes.RemoveNamedItem('zz');
      15: F.SetAttributeNode(R.GetAttributeNode('name'));
      16: Doc.CreateProcessingInstruction('a b', 'c');
      17: Doc.CreateElementNS('u', ':b');
      18: Doc.CreateElementNS('u', 'b:');
      19: Doc.CreateElement('');
    end;
    WriteLn(K, ' ok');
  except
    on X: EDOMError do WriteLn(K, ' ', X.ClassName, ' ', X.Code, ' ', X.Message);
  end;
end;
procedure More;
var
  Impl: TDOMImplementation; D: TXMLDocument; T: TDOMDocumentType; A, B: TDOMAttr; N, C: TDOMNode; X, Y: TDOMElement; L: TDOMNodeList;
begin
  Impl := TDOMImplementation.Create;
  WriteLn(Impl.HasFeature('XML', '1.0'), Impl.HasFeature('core', '2.0'), Impl.HasFeature('Events', ''));
  T := Impl.CreateDocumentType('p:doc', 'pub', 'sys');
  D := TXMLDocument(Impl.CreateDocument('urn:p', 'p:doc', T));
  WriteLn(D.DocType.Name, ' ', D.DocType.PublicID, ' ', D.DocType.SystemID, ' ', D.DocType.Entities.Length, ' ', D.DocumentElement.NamespaceURI);
  X := D.DocumentElement;
  A := D.CreateAttribute('k'); A.Value := 'one'; WriteLn(X.SetAttributeNode(A) = nil);
  B := D.CreateAttribute('k'); B.Value := 'two'; WriteLn(X.SetAttributeNode(B) = A, ' ', X['k'], ' ', A.OwnerElement = nil, ' ', B.Specified);
  X.RemoveAttributeNode(B); WriteLn(X.HasAttribute('k'), ' ', X.Attributes.Length);
  B.AppendChild(D.CreateTextNode(' three')); X.SetAttributeNode(B); WriteLn(X.GetAttribute('k'), ' ', B.ChildNodes.Count);
  X.SetAttributeNS('urn:q', 'q:z', 'zz'); X.GetAttributeNodeNS('urn:q', 'z').Prefix := 'a';
  WriteLn(X.Attributes[0].NodeName, ' ', X.GetAttribute('a:z'), ' ', X.GetAttributeNS('urn:q', 'z'), ' ', X.HasAttributeNS('urn:q', 'y'));
  Y := TDOMElement(X.AppendChild(D.CreateElement('y')));
  L := X.GetElementsByTagName('w'); WriteLn(L.Count);
  Y.AppendChild(D.CreateElement('w')); Y.AppendChild(D.CreateElement('w')).AppendChild(D.CreateElement('w')); WriteLn(L.Count);
  Y.FirstChild.Free; WriteLn(L.Count, ' ', Y.ChildNodes.Count);
  N := X.CloneNode(True); C := N.FirstChild; WriteLn(N.NodeName, ' ', C.ChildNodes.Count, ' ', N.ParentNode = nil, ' ', N.Attributes.Length); N.Free;
  N := D.CloneNode(True); Dump(N, 0); N.Free;
  C := X.RemoveChild(Y); WriteLn(X.HasChildNodes, ' ', C.ParentNode = nil);
  try X.RemoveChild(B); except on E: EDOMNotFound do WriteLn(E.Message); end;
  X.SetReadOnly(True);
  try X.AppendChild(Y); except on E: EDOMError do WriteLn(E.Message, ' ', E.Code); end;
  try X['k'] := '4'; except on E: EDOMError do WriteLn(E.Message, ' ', E.Code); end;
  D.Free;
  Impl.Free;
end;

begin
  Doc := TXMLDocument.Create; D2 := TXMLDocument.Create;
  R := Doc.CreateElement('root'); Doc.AppendChild(R);
  R['name'] := 'Test'; R['id'] := '7'; R['zebra'] := 'z'; R['b'] := '1'; R['a'] := '2'; R['id'] := '8';
  E := Doc.CreateElement('item'); R.AppendChild(E); T := Doc.CreateTextNode('hello'); E.AppendChild(T);
  F := Doc.CreateElementNS('urn:x', 'p:item'); R.InsertBefore(F, E);
  F.SetAttributeNS('urn:x', 'p:at', 'v1'); F.SetAttributeNS('urn:x', 'q:at', 'v2'); F.SetAttributeNS('', 'plain', 'v3');
  R.AppendChild(Doc.CreateComment('note')); R.AppendChild(Doc.CreateCDATASection('<&>'));
  Doc.InsertBefore(Doc.CreateProcessingInstruction('pi', 'some data'), R);
  Dump(Doc, 0);
  WriteLn(R.TextContent, '|', R.ChildNodes.Count, '|', Doc.GetElementsByTagName('item').Count, '|', Doc.GetElementsByTagName('*').Count);
  L := Doc.GetElementsByTagNameNS('urn:x', 'item'); WriteLn(L.Count); L.Free;
  L := R.GetElementsByTagNameNS('*', 'item'); WriteLn(L.Count);
  L := R.GetElementsByTagName('item'); WriteLn(L.Count);
  R.AppendChild(E.CloneNode(True)); WriteLn(L.Count);
  for i := 0 to L.Count - 1 do Write(L[i].TextContent, ','); WriteLn;
  T.SplitText(2); T.InsertData(1, 'XX'); T.DeleteData(0, 1); T.ReplaceData(1, 1, 'yy'); WriteLn(T.Data, ' ', E.ChildNodes.Count, ' ', T.SubstringData(1, 100));
  E.Normalize; WriteLn(E.ChildNodes.Count, ' ', E.TextContent);
  for i := 1 to 19 do Try1(i);
  Fr := Doc.CreateDocumentFragment; Fr.AppendChild(Doc.CreateElement('f1')); Fr.AppendChild(Doc.CreateTextNode('ft'));
  R.InsertBefore(Fr, E); WriteLn(Fr.HasChildNodes);
  E.TextContent := 'new'; R.RemoveAttribute('zebra'); R.RemoveAttribute('nope');
  D2.AppendChild(D2.ImportNode(R, True)); Dump(D2, 0);
  R.ReplaceChild(Doc.CreateElement('rep'), E); E.Free;
  WriteLn(R.FindNode('rep') <> nil, ' ', R.FindNode('x') <> nil, ' ', R.HasAttribute('id'), ' ', F.LookupNamespaceURI('p'), ' ', F.LookupPrefix('urn:x'), ' ', R.IsDefaultNamespace(''));
  F.Prefix := 'zz'; WriteLn(F.NodeName, ' ', F.LocalName);
  Dump(Doc, 0);
  WriteLn(Doc.ChildNodes.Count, ' ', T.ChildNodes.Count, ' ', R.OwnerDocument = Doc, ' ', Doc.OwnerDocument = nil, ' ', F.GetAttributeNode('plain').OwnerElement = F, ' ', F.GetAttributeNode('plain').ParentNode = nil);
  D2.Free;
  More;
  Doc.Free;
end.
