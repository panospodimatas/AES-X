"""lang/tests/gxlsp/test.py - gxlsp's cases (A12): py -I lang/tests/gxlsp/test.py [GXLSP]

Talks LSP to gxlsp (default: spike/out/lang/bin/gxlsp.exe on Windows, gxlsp on the PATH elsewhere) about the
programs beside this file -- pascal/ (main.dpr, unit Shapes) and basic/ (Module1.bas, the login form) -- and checks
its diagnostics, completion, signature help and definitions, the editor's unsaved texts and UTF-16's positions.
"""
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
failed = []


def uri(path):
    p = os.path.abspath(path).replace('\\', '/')
    return 'file://' + ('' if p.startswith('/') else '/') + p


class Lsp:
    def __init__(self, exe, args, utf8=True):
        self.p = subprocess.Popen([exe] + args, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.id = 0
        self.notes = []
        caps = {'general': {'positionEncodings': ['utf-8', 'utf-16']}} if utf8 else {}
        self.init = self.ask('initialize', {'processId': None, 'rootUri': None, 'capabilities': caps})
        self.tell('initialized', {})

    def send(self, msg):
        body = json.dumps(msg).encode('utf-8')
        self.p.stdin.write(b'Content-Length: %d\r\n\r\n' % len(body) + body)
        self.p.stdin.flush()

    def read(self):
        n = None
        while True:
            line = self.p.stdout.readline()
            if not line:
                raise EOFError('gxlsp ended')
            line = line.strip()
            if not line:
                if n is not None:
                    break
                continue
            if line.lower().startswith(b'content-length:'):
                n = int(line.split(b':')[1])
        return json.loads(self.p.stdout.read(n).decode('utf-8'))

    def tell(self, method, params):
        self.send({'jsonrpc': '2.0', 'method': method, 'params': params})

    def ask(self, method, params):
        """the reply's result; the notifications before it in self.notes"""
        self.id += 1
        self.send({'jsonrpc': '2.0', 'id': self.id, 'method': method, 'params': params})
        while True:
            m = self.read()
            if m.get('id') == self.id and 'method' not in m:
                if 'error' in m:
                    raise RuntimeError(m['error'])
                return m.get('result')
            self.notes.append(m)

    def diagnostics(self):
        """{uri: [diagnostics]} published since the last call (a round trip first: they all come before it)"""
        self.ask('textDocument/completion', {'textDocument': {'uri': 'file:///nothing'}, 'position': {'line': 0, 'character': 0}})
        got = {}
        for m in self.notes:
            if m.get('method') == 'textDocument/publishDiagnostics':
                got[m['params']['uri']] = m['params']['diagnostics']
        self.notes = []
        return got

    def open(self, path, text=None):
        if text is None:
            text = open(path, encoding='utf-8').read()
        self.tell('textDocument/didOpen', {'textDocument': {'uri': uri(path), 'languageId': 'x', 'version': 1, 'text': text}})

    def change(self, path, text):
        self.tell('textDocument/didChange', {'textDocument': {'uri': uri(path), 'version': 2}, 'contentChanges': [{'text': text}]})

    def at(self, method, path, line, ch):
        return self.ask('textDocument/' + method, {'textDocument': {'uri': uri(path)}, 'position': {'line': line, 'character': ch}})

    def end(self):
        self.ask('shutdown', None)
        self.tell('exit', None)
        return self.p.wait(timeout=10)


def check(name, ok, got=None):
    print(('PASS ' if ok else 'FAIL ') + name + ('' if ok else '  (got: %s)' % json.dumps(got)[:400]), flush=True)
    if not ok:
        failed.append(name)


def labels(result):
    return [i['label'] for i in (result or {}).get('items', [])]


def place(text, marker):
    """line and UTF-8 byte column of the end of the first line that holds marker, cut after marker"""
    for n, line in enumerate(text.split('\n')):
        if marker in line:
            return n, len(line[:line.index(marker) + len(marker)].encode('utf-8'))
    raise KeyError(marker)


def pascal(exe):
    d = os.path.join(HERE, 'pascal')
    main, unit = os.path.join(d, 'main.dpr'), os.path.join(d, 'shapes.pas')
    lsp = Lsp(exe, ['--pascal', '-I', os.path.join(REPO, 'lang', 'rtl'), main])
    check('pascal: utf-8 positions', lsp.init['capabilities'].get('positionEncoding') == 'utf-8', lsp.init)
    lsp.open(main)
    diags = lsp.diagnostics()
    check('pascal: no diagnostics, an empty list for the open file', diags.get(uri(main)) == [] and
          all(not v for v in diags.values()), diags)

    text = open(main, encoding='utf-8').read()
    edited = text.replace('  WriteLn(Shape.Area);', '  WriteLn(Shape.Area);\n  Count := Nowhere;\n'
                          '  Shape.G\n  Count := Tw\n  Count := Twice(\n  Count := Twice(\'a\', \n'
                          '  Shape.Grow(2.0, \n  WriteLn(\n  WriteLn(\'αβγ\', Count')
    lsp.change(main, edited)
    diags = lsp.diagnostics().get(uri(main), [])
    line, _ = place(edited, 'Nowhere')
    check('pascal: an error on its line', any(x['range']['start']['line'] == line and x['severity'] == 1 for x in diags), diags)

    line, ch = place(edited, '  Shape.G')
    got = labels(lsp.at('completion', main, line, ch))
    check('pascal: members after a dot, as declared', 'Grow' in got and 'Area' not in got, got)
    line, ch = place(edited, '  Count := Tw')
    got = labels(lsp.at('completion', main, line, ch))
    check('pascal: a prefix', 'Twice' in got, got)

    line, ch = place(edited, '  Count := Twice(')
    got = lsp.at('signatureHelp', main, line, ch)
    sigs = [s['label'] for s in (got or {}).get('signatures', [])]
    check('pascal: overloads', len(sigs) == 2 and all(s.startswith('function Twice(') for s in sigs) and
          got['activeParameter'] == 0, got)
    line, ch = place(edited, "  Count := Twice('a', ")
    got = lsp.at('signatureHelp', main, line, ch)
    s = got['signatures'][got['activeSignature']] if got else None
    check('pascal: the overload with a second argument', got is not None and got['activeParameter'] == 1 and
          [p['label'] for p in s['parameters']] == ['const S: string', 'Sep: Char'], got)
    line, ch = place(edited, '  Shape.Grow(2.0, ')
    got = lsp.at('signatureHelp', main, line, ch)
    # (Double is gxPascal's Real, the type's own name)
    check('pascal: a method', got is not None and got['signatures'][0]['label'] in
          ('procedure Grow(Factor: Double; const Why: string)', 'procedure Grow(Factor: Real; const Why: string)') and
          got['activeParameter'] == 1, got)
    line, ch = place(edited, '  WriteLn(')
    got = lsp.at('signatureHelp', main, line, ch)
    check('pascal: a built-in', got is not None and got['signatures'][0]['label'].startswith('procedure WriteLn('), got)
    line, ch = place(edited, "  WriteLn('αβγ', Count")
    got = lsp.at('signatureHelp', main, line, ch)
    check('pascal: UTF-8 characters before the caret', got is not None and got['activeParameter'] == 1, got)

    line, _ = place(text, '  Shape: TShape')
    got = lsp.at('definition', main, line, text.split('\n')[line].index('TShape') + 2)
    check('pascal: definition in the unit', got is not None and got['uri'].lower() == uri(unit).lower() and
          got['range']['start']['line'] == 5, got)

    # the unit edited, not saved: what the program sees
    utext = open(unit, encoding='utf-8').read()
    lsp.open(unit, utext.replace('    function Area: Double; virtual;', '    function Area: Double; virtual;\n    procedure Shrink;')
             .replace('function Twice(X: Integer): Integer;\nbegin', 'procedure TShape.Shrink;\nbegin\nend;\n\n'
                      'function Twice(X: Integer): Integer;\nbegin'))
    lsp.diagnostics()
    line, ch = place(edited, '  Shape.G')
    got = labels(lsp.at('completion', main, line, ch - 1))
    check('pascal: the unit\'s unsaved text', 'Shrink' in got, got)
    check('pascal: shutdown, exit 0', lsp.end() == 0)

    # a client without utf-8: UTF-16's characters
    lsp = Lsp(exe, ['--pascal', '-I', os.path.join(REPO, 'lang', 'rtl'), main], utf8=False)
    check('pascal: utf-16 positions', lsp.init['capabilities'].get('positionEncoding') == 'utf-16', lsp.init)
    lsp.open(main, edited)
    lsp.diagnostics()
    line, _ = place(edited, "  WriteLn('αβγ', Count")
    ch16 = len("  WriteLn('αβγ', Count")
    got = lsp.at('signatureHelp', main, line, ch16 - 5)
    check('pascal: UTF-16 characters before the caret', got is not None and got['activeParameter'] == 1, got)
    lsp.end()


def basic(exe):
    d = os.path.join(HERE, 'basic')
    mod, frm = os.path.join(d, 'Module1.bas'), os.path.join(d, 'login.frm')
    lsp = Lsp(exe, ['--basic', mod, frm])
    lsp.open(mod)
    diags = lsp.diagnostics()
    check('basic: no diagnostics, an empty list for the open file', diags.get(uri(mod)) == [] and
          all(not v for v in diags.values()), diags)

    text = open(mod, encoding='utf-8').read()
    # (an unknown name: gxBasic's checks after the parser's, so on a text that parses)
    wrong = text.replace('End Sub', '    Message = Undefined1\nEnd Sub')
    lsp.change(mod, wrong)
    diags = lsp.diagnostics().get(uri(mod), [])
    line, _ = place(wrong, 'Undefined1')
    check('basic: an error on its line', any(x['range']['start']['line'] == line for x in diags), diags)
    lsp.change(mod, text)
    diags = lsp.diagnostics()
    check('basic: the error gone', diags.get(uri(mod)) == [], diags)
    edited = text.replace('End Sub', '    Message = greet\n    Message = Greeting(\n'
                          '    Message = Greeting("x", \n    Debug.Print Mid(Message, \n    MsgBox "x", \nEnd Sub')
    lsp.change(mod, edited)
    lsp.diagnostics()

    line, ch = place(edited, '    Message = greet')
    got = labels(lsp.at('completion', mod, line, ch))
    check('basic: a prefix, as declared', 'Greeting' in got, got)
    line, ch = place(edited, '    Message = Greeting(')
    got = lsp.at('signatureHelp', mod, line, ch)
    check('basic: a function of the program', got is not None and got['signatures'][0]['label'] ==
          'Greeting(ByVal Who As String, Optional Polite As Boolean) As String' and got['activeParameter'] == 0, got)
    line, ch = place(edited, '    Message = Greeting("x", ')
    got = lsp.at('signatureHelp', mod, line, ch)
    check('basic: its second argument', got is not None and got['activeParameter'] == 1 and
          [p['label'] for p in got['signatures'][0]['parameters']] == ['ByVal Who As String', 'Optional Polite As Boolean'], got)
    line, ch = place(edited, '    Debug.Print Mid(Message, ')
    got = lsp.at('signatureHelp', mod, line, ch)
    check('basic: a built-in', got is not None and got['signatures'][0]['label'].startswith('Mid(') and got['activeParameter'] == 1, got)
    line, ch = place(edited, '    MsgBox "x", ')
    got = lsp.at('signatureHelp', mod, line, ch)
    check('basic: a call without parentheses', got is not None and got['signatures'][0]['label'].startswith('MsgBox(') and
          got['activeParameter'] == 1, got)

    line, _ = place(text, 'Message = Greeting("World"')
    got = lsp.at('definition', mod, line, text.split('\n')[line].index('Greeting') + 1)
    check('basic: definition', got is not None and got['range']['start']['line'] == 3, got)

    # the form's code: its controls (the .xfm beside it)
    ftext = open(frm, encoding='utf-8').read()
    fedited = ftext.replace('    Unload Me', '    Unload Me\n    user.')
    lsp.open(frm, fedited)
    lsp.diagnostics()
    line, ch = place(fedited, '    user.')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a form\'s control (its .xfm)', 'Text' in got, got)
    check('basic: the members every control has (A13 V2)', all(m in got for m in ('Left', 'Move', 'Font', 'ZOrder', 'Tag')), got)
    check('basic: a text box\'s members (A13 V3)', all(m in got for m in ('SelStart', 'SelText', 'MaxLength')), got)
    fedited = ftext.replace('    Unload Me', '    Unload Me\n    Me.\n    Scale')
    lsp.change(frm, fedited)
    lsp.diagnostics()
    line, ch = place(fedited, '    Unload Me')
    line, ch = line + 1, 7
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a form\'s members (A13 V3)', all(m in got for m in ('Move', 'WindowState', 'PopupMenu', 'PaintPicture', 'user')), got)
    line, ch = place(fedited, '    Scale')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a form\'s members without Me (A13 V3)', 'ScaleWidth' in got and 'ScaleMode' in got, got)
    fedited = ftext.replace('    Unload Me', '    Unload Me\n    Dim box As TextBox\n    Controls.\n    box.')
    lsp.change(frm, fedited)
    lsp.diagnostics()
    line, ch = place(fedited, '    Controls.')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: Controls\' members (A13 V4)', all(m in got for m in ('Add', 'Remove', 'Count')), got)
    line, ch = place(fedited, '    box.')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a control variable\'s members (A13 V4)', all(m in got for m in ('Text', 'SelStart', 'Move')), got)
    fedited = ftext.replace('    Unload Me', '    Unload Me\n    Err.\n    Screen.\n    x = Pmt(0.1, \n    SaveSetting "a", \n    CallByN')
    lsp.change(frm, fedited)
    lsp.diagnostics()
    line, ch = place(fedited, '    Err.')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: Err\'s members (A13 V5)', all(m in got for m in ('Number', 'HelpFile', 'HelpContext', 'Raise')), got)
    line, ch = place(fedited, '    Screen.')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: Screen\'s members (A13 V5)', all(m in got for m in ('ActiveForm', 'ActiveControl', 'Fonts', 'FontCount')), got)
    line, ch = place(fedited, '    x = Pmt(0.1, ')
    got = lsp.at('signatureHelp', frm, line, ch)
    check('basic: a financial function (A13 V5)', got is not None and got['signatures'][0]['label'].startswith('Pmt(') and got['activeParameter'] == 1, got)
    line, ch = place(fedited, '    SaveSetting "a", ')
    got = lsp.at('signatureHelp', frm, line, ch)
    check('basic: a statement\'s arguments (A13 V5)', got is not None and got['signatures'][0]['label'].startswith('SaveSetting(') and got['activeParameter'] == 1, got)
    line, ch = place(fedited, '    CallByN')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a new function (A13 V5)', 'CallByName' in got, got)
    fedited = ftext.replace('    Unload Me', '    Unload Me\n    Dim fs As New FileSystemObject, ms As MatchCollection, d As Scripting.Dictionary\n    fs.\n'
                            '    fs.GetFolder("x").Files("y").\n    ms(0).\n    fs.OpenTextFile("a", \n    d.Ex\n    Set d = New Dic')
    lsp.change(frm, fedited)
    lsp.diagnostics()
    line, ch = place(fedited, '    fs.')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a FileSystemObject\'s members (A13 V6)', all(m in got for m in ('OpenTextFile', 'GetFolder', 'BuildPath', 'Drives')), got)
    line, ch = place(fedited, '    fs.GetFolder("x").Files("y").')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a file\'s members through its folder (A13 V6)', all(m in got for m in ('Size', 'DateLastModified', 'Count')), got)
    line, ch = place(fedited, '    ms(0).')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a match\'s members (A13 V6)', all(m in got for m in ('FirstIndex', 'SubMatches', 'Value')), got)
    line, ch = place(fedited, '    fs.OpenTextFile("a", ')
    got = lsp.at('signatureHelp', frm, line, ch)
    check('basic: OpenTextFile\'s arguments (A13 V6)', got is not None and got['signatures'][0]['label'].startswith('OpenTextFile(') and got['activeParameter'] == 1, got)
    line, ch = place(fedited, '    d.Ex')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a Scripting.Dictionary\'s member (A13 V6)', got == ['Exists'], got)
    line, ch = place(fedited, '    Set d = New Dic')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a class of the run time (A13 V6)', 'Dictionary' in got, got)
    fedited = ftext.replace('    Unload Me', '    Unload Me\n    Dim dom As New DOMDocument60, h As New WinHttpRequest, ws As Winsock\n    dom.\n'
                            '    dom.documentElement.\n    dom.selectNodes("//a").Item(0).\n    h.Resp\n    ws.Connect "a", ')
    lsp.change(frm, fedited)
    lsp.diagnostics()
    line, ch = place(fedited, '    dom.')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a DOMDocument\'s members, a node\'s too (A13 V6)', all(m in got for m in ('loadXML', 'createElement', 'selectNodes', 'xml')), got)
    line, ch = place(fedited, '    dom.documentElement.')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: an element\'s members (A13 V6)', all(m in got for m in ('getAttribute', 'childNodes')) and 'loadXML' not in got, got)
    line, ch = place(fedited, '    dom.selectNodes("//a").Item(0).')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a found node\'s members (A13 V6)', all(m in got for m in ('nodeName', 'parentNode')), got)
    line, ch = place(fedited, '    h.Resp')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: a web request\'s members (A13 V6)', got == ['ResponseBody', 'ResponseText'], got)
    line, ch = place(fedited, '    ws.Connect "a", ')
    got = lsp.at('signatureHelp', frm, line, ch)
    check('basic: a Winsock\'s arguments (A13 V6)', got is not None and got['signatures'][0]['label'].startswith('Connect(') and got['activeParameter'] == 1, got)
    fedited = ftext.replace('    Unload Me', '    Unload Me\n    Dim db As Database, rs As Recordset\n    DBEngine.Open\n    db.TableDefs("a").Fields(0).Def\n'
                            '    rs.Find\n    db.OpenRecordset "a", ')
    lsp.change(frm, fedited)
    lsp.diagnostics()
    for at, want in (('    DBEngine.Open', ['OpenDatabase']), ('    db.TableDefs("a").Fields(0).Def', ['DefaultValue']),
                     ('    rs.Find', ['FindFirst', 'FindLast', 'FindNext', 'FindPrevious'])):
        line, ch = place(fedited, at)
        got = labels(lsp.at('completion', frm, line, ch))
        check('basic: a database\'s members, %s (A13 V6)' % at.strip(), got == want, got)
    line, ch = place(fedited, '    db.OpenRecordset "a", ')
    got = lsp.at('signatureHelp', frm, line, ch)
    check('basic: OpenRecordset\'s arguments (A13 V6)', got is not None and got['signatures'][0]['label'].startswith('OpenRecordset(') and got['activeParameter'] == 1, got)
    fedited = ftext.replace('    Unload Me', '    Unload Me\n    Printer.New\n    Printer.Font.Na\n    Printers(0).Dev\n    PrintF\n    Printer.PaintPicture p, ')
    lsp.change(frm, fedited)
    lsp.diagnostics()
    for at, want in (('    Printer.New', ['NewPage']), ('    Printer.Font.Na', ['Name']), ('    Printers(0).Dev', ['DeviceName'])):
        line, ch = place(fedited, at)
        got = labels(lsp.at('completion', frm, line, ch))
        check('basic: a printer\'s members, %s (A13 V6)' % at.strip(), got == want, got)
    line, ch = place(fedited, '    PrintF')
    got = labels(lsp.at('completion', frm, line, ch))
    check('basic: PrintForm (A13 V6)', 'PrintForm' in got, got)
    line, ch = place(fedited, '    Printer.PaintPicture p, ')
    got = lsp.at('signatureHelp', frm, line, ch)
    check('basic: Printer.PaintPicture\'s arguments (A13 V6)', got is not None and got['signatures'][0]['label'].startswith('PaintPicture(') and got['activeParameter'] == 1, got)
    shelf = os.path.join(REPO, 'lang', 'tests', 'basic', 'gui', 'shelf.frm')
    with open(shelf, encoding='utf-8') as f:
        stext = f.read()
    sedited = stext.replace('Private Sub Form_Unload', 'Private Sub More()\n    books.Upd\n    books.Recordset.Find\n    title.Data\n    all.Data\n    x = vbDataActionM\nEnd Sub\n\nPrivate Sub Form_Unload')
    check('basic: shutdown, exit 0', lsp.end() == 0)

    lsp = Lsp(exe, ['--basic', os.path.join(os.path.dirname(shelf), 'shelfdata.bas'), shelf])
    lsp.open(shelf, stext)
    diags = lsp.diagnostics()
    check('basic: a form with a Data control has no errors (A13 V7)', diags.get(uri(shelf)) == [], diags)
    lsp.change(shelf, sedited)
    lsp.diagnostics()
    for at, want in (('    books.Upd', ['UpdateControls', 'UpdateRecord']), ('    books.Recordset.Find', ['FindFirst', 'FindLast', 'FindNext', 'FindPrevious']),
                     ('    title.Data', ['DataChanged', 'DataField', 'DataSource']), ('    all.Data', ['DataChanged', 'DataField', 'DataSource'])):
        line, ch = place(sedited, at)
        got = labels(lsp.at('completion', shelf, line, ch))
        check('basic: a Data control and what is bound to it, %s (A13 V7)' % at.strip(), got == want, got)
    check('basic: shutdown of the second, exit 0', lsp.end() == 0)

    desk, sheet = [os.path.join(os.path.dirname(shelf), n) for n in ('desk.frm', 'sheet.frm')]
    with open(desk, encoding='utf-8') as f:
        dtext = f.read()
    dedited = dtext.replace('Private Sub MDIForm_Load()', 'Private Sub More()\n    Me.Arr\n    ActiveF\n    sheet.MDIC\n    sheet.Arr\n    x = vbTile\nEnd Sub\n\nPrivate Sub MDIForm_Load()')
    lsp = Lsp(exe, ['--basic', os.path.join(os.path.dirname(shelf), 'mditest.bas'), desk, sheet])
    lsp.open(desk, dtext)
    diags = lsp.diagnostics()
    check('basic: an MDI form has no errors (A13 V7)', diags.get(uri(desk)) == [], diags)
    lsp.change(desk, dedited)
    lsp.diagnostics()
    for at, want in (('    Me.Arr', ['Arrange']), ('    ActiveF', ['ActiveForm']), ('    sheet.MDIC', ['MDIChild']), ('    sheet.Arr', []),
                     ('    x = vbTile', ['vbTileHorizontal', 'vbTileVertical'])):
        line, ch = place(dedited, at)
        got = labels(lsp.at('completion', desk, line, ch))
        check('basic: an MDI form, %s (A13 V7)' % at.strip(), got == want, got)
    check('basic: shutdown of the third, exit 0', lsp.end() == 0)

    host, meter, pair = [os.path.join(os.path.dirname(shelf), n) for n in ('uchost.frm', 'meter.ctl', 'pair.ctl')]
    with open(host, encoding='utf-8') as f:
        htext = f.read()
    with open(meter, encoding='utf-8') as f:
        mtext = f.read()
    hedited = htext.replace('Private Sub Form_Load()', 'Private Sub More()\n    Dim any1 As Meter\n    Meter1.Va\n    Meter1.ToolT\n    row(1).St\n    any1.Pres\n    Meter1.mV\nEnd Sub\n\nPrivate Sub Form_Load()')
    medited = mtext.replace('Public Sub Press()', 'Private Sub More(bag As PropertyBag)\n    UserControl.PropertyC\n    Ambient.UserM\n    Extender.TabI\n    bag.Read\n    UserControl.WindowS\n    ScaleW\nEnd Sub\n\nPublic Sub Press()')
    lsp = Lsp(exe, ['--basic', os.path.join(os.path.dirname(shelf), 'uctest.bas'), host, meter, pair])
    lsp.open(host, htext)
    lsp.open(meter, mtext)
    diags = lsp.diagnostics()
    check('basic: a user control and its form have no errors (A13 V7)', diags.get(uri(host)) == [] and diags.get(uri(meter)) == [], diags)
    lsp.change(host, hedited)
    lsp.change(meter, medited)
    lsp.diagnostics()
    for path, text, at, want in ((host, hedited, '    Meter1.Va', ['Value']), (host, hedited, '    Meter1.ToolT', ['ToolTipText']), (host, hedited, '    row(1).St', ['Story']),
                                 (host, hedited, '    any1.Pres', ['Press']), (host, hedited, '    Meter1.mV', []), (meter, medited, '    UserControl.PropertyC', ['PropertyChanged']),
                                 (meter, medited, '    Ambient.UserM', ['UserMode']), (meter, medited, '    Extender.TabI', ['TabIndex']), (meter, medited, '    bag.Read', ['ReadProperty']),
                                 (meter, medited, '    UserControl.WindowS', []), (meter, medited, '    ScaleW', ['ScaleWidth'])):
        line, ch = place(text, at)
        got = labels(lsp.at('completion', path, line, ch))
        check('basic: a user control, %s (A13 V7)' % at.strip(), got == want, got)
    check('basic: shutdown of the fourth, exit 0', lsp.end() == 0)


def main():
    exe = sys.argv[1] if len(sys.argv) > 1 else (os.path.join(REPO, 'spike', 'out', 'lang', 'bin', 'gxlsp.exe')
                                                 if os.name == 'nt' else shutil.which('gxlsp'))
    if not exe or not os.path.exists(exe):
        print('gxlsp: not built (lang/build.ps1)')
        return 1
    pascal(exe)
    basic(exe)
    print('gxlsp: %s' % ('all passed' if not failed else '%d failed: %s' % (len(failed), ', '.join(failed))))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
