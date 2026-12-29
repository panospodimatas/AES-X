/*
 * AES-X
 * gxBasic: what the editor asks, from the parsed modules (no C made)
 *
 * The text of the line up to the caret says what is wanted: a word alone
 * gets every name the place can see; after a dot ("Login.user.") the chain
 * before it is worked out from the declarations (variables' types, functions'
 * results, a form's controls) and its members come back.
 */

#include "gxbasic.inl"
#include <stdlib.h>
#include <string.h>

/* What a chain of names stands for */
typedef enum _ref_t
{
    R_NONE,
    R_MODULE,  /* a standard module: its public members */
    R_OBJECT,  /* an object of a class or a form (mod) */
    R_UDT,     /* a variable of a Type */
    R_ENUM,    /* an Enum's name */
    R_CONTROL, /* a form's control (ctl: its gxkind_t) */
    R_ERR,
    R_APP,
    R_SCREEN,
    R_CLIPBOARD,
    R_DEBUG,
    R_COLL,
    R_CONTROLS, /* a form's Controls (A13 V4) */
    R_DLG,
    R_LIB       /* the Scripting Runtime's and VBScript's (A13 V6; lib: the class) */
} ref_t;

typedef struct _ref_s Ref;
struct _ref_s
{
    int kind;
    Module *mod;
    Udt *udt;
    EnumDef *en;
    int ctl;
    const NComp *comp; /* R_CONTROL: its component (NULL: its kind's) */
    const char *lib;
    int array; /* R_CONTROL: a control array's (opt, or opt(i): the chain has no arguments) */
};

/* Where the caret is */
typedef struct _place_t Place;
struct _place_t
{
    NBasic *nb;
    Module *mod;
    Proc *proc;
    int line;
};

/* Where a name is declared */
typedef struct _loc_t Loc;
struct _loc_t
{
    const char *path;
    int line;
    int col;
};

/* The names found so far */
typedef struct _names_t Names;
struct _names_t
{
    NBasic *nb;
    const char *prefix;
    Vec v;
};

/* A picture box's and a form's (gx/basic/gxdraw.c), beside its component's */
static const char *i_DRAW_MEMBERS[] = {"AutoRedraw", "Circle", "Cls", "CurrentX", "CurrentY", "DrawMode", "DrawStyle", "DrawWidth", "FillColor", "FillStyle",
                                       "Image", "Line", "PSet", "PaintPicture", "Picture", "Point", "Print", "Scale", "ScaleHeight", "ScaleLeft",
                                       "ScaleMode", "ScaleTop", "ScaleWidth", "ScaleX", "ScaleY", "TextHeight", "TextWidth", NULL};
/* gx/basic/gxitems.c's, by what they are of */
static const char *i_TEXT_MEMBERS[] = {"SelStart", "SelLength", "SelText", "MaxLength", "PasswordChar", "Alignment", "MultiLine", "Locked", NULL};
static const char *i_LIST_MEMBERS[] = {"AddItem", "Clear", "ItemData", "List", "ListCount", "ListIndex", "NewIndex", "RemoveItem", "Sorted", "Style", "Text",
                                       "TopIndex", NULL};
static const char *i_LISTBOX_MEMBERS[] = {"MultiSelect", "SelCount", "Selected", NULL};
static const char *i_LISTVIEW_MEMBERS[] = {"Checkboxes", "ColumnHeaders", "FindItem", "FullRowSelect", "GetFirstVisible", "GridLines", "HitTest", "ListItems",
                                           "MultiSelect", "SelectedItem", "SortKey", "SortOrder", "Sorted", "View", NULL};
static const char *i_TABS_MEMBERS[] = {"SelectedItem", "TabCaption", "Tabs", NULL};
static const char *i_ERR_MEMBERS[] = {"Number", "Description", "Source", "HelpFile", "HelpContext", "LastDllError", "Raise", "Clear", NULL};
static const char *i_APP_MEMBERS[] = {"EXEName", "HelpFile", "Language", "LoadLanguagePack", "LogEvent", "LogMode", "LogPath", "Major", "Minor", "Path",
                                      "PrevInstance", "Revision", "StartLogging", "TaskVisible", "ThreadID", "Title", "hInstance", NULL};
static const char *i_SCREEN_MEMBERS[] = {"ActiveControl", "ActiveForm", "FontCount", "Fonts", "Height", "MousePointer", "TwipsPerPixelX", "TwipsPerPixelY",
                                         "Width", NULL};
static const char *i_CLIP_MEMBERS[] = {"Clear", "GetData", "GetFormat", "GetText", "SetData", "SetText", NULL};
static const char *i_DEBUG_MEMBERS[] = {"Print", NULL};
static const char *i_COLL_MEMBERS[] = {"Add", "Count", "Item", "Remove", NULL};
static const char *i_DLG_MEMBERS[] = {"CancelError", "Color", "DefaultExt", "DialogTitle", "FileName", "FileTitle", "Filter", "FilterIndex", "Flags",
                                      "FontBold", "FontItalic", "FontName", "FontSize", "FontStrikethru", "FontUnderline", "InitDir", "MaxFileSize",
                                      "ShowColor", "ShowFont", "ShowOpen", "ShowPrinter", "ShowSave", "Copies", "FromPage", "Max", "Min", "Orientation",
                                      "PrinterDefault", "ToPage", NULL};

/* (A13 V6) Dictionary, FileSystemObject, RegExp and what they give: each member as a signature shows it; gives: the
 * class of its value */
static const struct
{
    const char *cls;
    const char *text;
    const char *gives;
} i_LIB[] = {
    {"Dictionary", "Add(Key, Item)", NULL}, {"Dictionary", "CompareMode As CompareMethod", NULL}, {"Dictionary", "Count() As Long", NULL},
    {"Dictionary", "Exists(Key) As Boolean", NULL}, {"Dictionary", "Item(Key) As Variant", NULL}, {"Dictionary", "Items() As Variant", NULL},
    {"Dictionary", "Key(Key) = NewKey", NULL}, {"Dictionary", "Keys() As Variant", NULL}, {"Dictionary", "Remove(Key)", NULL},
    {"Dictionary", "RemoveAll()", NULL},
    {"FileSystemObject", "BuildPath(Path As String, Name As String) As String", NULL},
    {"FileSystemObject", "CopyFile(Source As String, Destination As String, [OverWriteFiles As Boolean = True])", NULL},
    {"FileSystemObject", "CopyFolder(Source As String, Destination As String, [OverWriteFiles As Boolean = True])", NULL},
    {"FileSystemObject", "CreateFolder(Path As String) As Folder", "Folder"},
    {"FileSystemObject", "CreateTextFile(FileName As String, [Overwrite As Boolean = True], [Unicode As Boolean = False]) As TextStream", "TextStream"},
    {"FileSystemObject", "DeleteFile(FileSpec As String, [Force As Boolean = False])", NULL},
    {"FileSystemObject", "DeleteFolder(FolderSpec As String, [Force As Boolean = False])", NULL},
    {"FileSystemObject", "DriveExists(DriveSpec As String) As Boolean", NULL}, {"FileSystemObject", "Drives() As Drives", "Drives"},
    {"FileSystemObject", "FileExists(FileSpec As String) As Boolean", NULL}, {"FileSystemObject", "FolderExists(FolderSpec As String) As Boolean", NULL},
    {"FileSystemObject", "GetAbsolutePathName(Path As String) As String", NULL}, {"FileSystemObject", "GetBaseName(Path As String) As String", NULL},
    {"FileSystemObject", "GetDrive(DriveSpec As String) As Drive", "Drive"}, {"FileSystemObject", "GetDriveName(Path As String) As String", NULL},
    {"FileSystemObject", "GetExtensionName(Path As String) As String", NULL}, {"FileSystemObject", "GetFile(FilePath As String) As File", "File"},
    {"FileSystemObject", "GetFileName(Path As String) As String", NULL}, {"FileSystemObject", "GetFileVersion(FileName As String) As String", NULL},
    {"FileSystemObject", "GetFolder(FolderPath As String) As Folder", "Folder"},
    {"FileSystemObject", "GetParentFolderName(Path As String) As String", NULL},
    {"FileSystemObject", "GetSpecialFolder(SpecialFolder As SpecialFolderConst) As Folder", "Folder"},
    {"FileSystemObject", "GetStandardStream(StandardStreamType As StandardStreamTypes, [Unicode As Boolean = False]) As TextStream", "TextStream"},
    {"FileSystemObject", "GetTempName() As String", NULL}, {"FileSystemObject", "MoveFile(Source As String, Destination As String)", NULL},
    {"FileSystemObject", "MoveFolder(Source As String, Destination As String)", NULL},
    {"FileSystemObject", "OpenTextFile(FileName As String, [IOMode As IOMode = ForReading], [Create As Boolean = False], [Format As Tristate = TristateFalse]) As TextStream", "TextStream"},
    {"TextStream", "AtEndOfLine() As Boolean", NULL}, {"TextStream", "AtEndOfStream() As Boolean", NULL}, {"TextStream", "Close()", NULL},
    {"TextStream", "Column() As Long", NULL}, {"TextStream", "Line() As Long", NULL}, {"TextStream", "Read(Characters As Long) As String", NULL},
    {"TextStream", "ReadAll() As String", NULL}, {"TextStream", "ReadLine() As String", NULL}, {"TextStream", "Skip(Characters As Long)", NULL},
    {"TextStream", "SkipLine()", NULL}, {"TextStream", "Write(Text As String)", NULL}, {"TextStream", "WriteBlankLines(Lines As Long)", NULL},
    {"TextStream", "WriteLine([Text As String])", NULL},
    {"File", "Attributes As FileAttribute", NULL}, {"File", "Copy(Destination As String, [OverWriteFiles As Boolean = True])", NULL},
    {"File", "DateCreated() As Date", NULL}, {"File", "DateLastAccessed() As Date", NULL}, {"File", "DateLastModified() As Date", NULL},
    {"File", "Delete([Force As Boolean = False])", NULL}, {"File", "Drive() As Drive", "Drive"}, {"File", "Move(Destination As String)", NULL},
    {"File", "Name As String", NULL}, {"File", "OpenAsTextStream([IOMode As IOMode = ForReading], [Format As Tristate = TristateFalse]) As TextStream", "TextStream"},
    {"File", "ParentFolder() As Folder", "Folder"}, {"File", "Path() As String", NULL}, {"File", "ShortName() As String", NULL},
    {"File", "ShortPath() As String", NULL}, {"File", "Size() As Variant", NULL}, {"File", "Type() As String", NULL},
    {"Folder", "Attributes As FileAttribute", NULL}, {"Folder", "Copy(Destination As String, [OverWriteFiles As Boolean = True])", NULL},
    {"Folder", "CreateTextFile(FileName As String, [Overwrite As Boolean = True], [Unicode As Boolean = False]) As TextStream", "TextStream"},
    {"Folder", "DateCreated() As Date", NULL}, {"Folder", "DateLastAccessed() As Date", NULL}, {"Folder", "DateLastModified() As Date", NULL},
    {"Folder", "Delete([Force As Boolean = False])", NULL}, {"Folder", "Drive() As Drive", "Drive"}, {"Folder", "Files() As Files", "Files"},
    {"Folder", "IsRootFolder() As Boolean", NULL}, {"Folder", "Move(Destination As String)", NULL}, {"Folder", "Name As String", NULL},
    {"Folder", "ParentFolder() As Folder", "Folder"}, {"Folder", "Path() As String", NULL}, {"Folder", "ShortName() As String", NULL},
    {"Folder", "ShortPath() As String", NULL}, {"Folder", "Size() As Variant", NULL}, {"Folder", "SubFolders() As Folders", "Folders"},
    {"Folder", "Type() As String", NULL},
    {"Files", "Count() As Long", NULL}, {"Files", "Item(Key As String) As File", "File"},
    {"Folders", "Add(Name As String) As Folder", "Folder"}, {"Folders", "Count() As Long", NULL}, {"Folders", "Item(Key As String) As Folder", "Folder"},
    {"Drive", "AvailableSpace() As Variant", NULL}, {"Drive", "DriveLetter() As String", NULL}, {"Drive", "DriveType() As DriveTypeConst", NULL},
    {"Drive", "FileSystem() As String", NULL}, {"Drive", "FreeSpace() As Variant", NULL}, {"Drive", "IsReady() As Boolean", NULL},
    {"Drive", "Path() As String", NULL}, {"Drive", "RootFolder() As Folder", "Folder"}, {"Drive", "SerialNumber() As Long", NULL},
    {"Drive", "ShareName() As String", NULL}, {"Drive", "TotalSize() As Variant", NULL}, {"Drive", "VolumeName As String", NULL},
    {"Drives", "Count() As Long", NULL}, {"Drives", "Item(Key As String) As Drive", "Drive"},
    {"RegExp", "Execute(SourceString As String) As MatchCollection", "MatchCollection"}, {"RegExp", "Global As Boolean", NULL},
    {"RegExp", "IgnoreCase As Boolean", NULL}, {"RegExp", "MultiLine As Boolean", NULL}, {"RegExp", "Pattern As String", NULL},
    {"RegExp", "Replace(SourceString As String, ReplaceVar As String) As String", NULL}, {"RegExp", "Test(SourceString As String) As Boolean", NULL},
    {"MatchCollection", "Count() As Long", NULL}, {"MatchCollection", "Item(Index As Long) As Match", "Match"},
    {"Match", "FirstIndex() As Long", NULL}, {"Match", "Length() As Long", NULL}, {"Match", "SubMatches() As SubMatches", "SubMatches"},
    {"Match", "Value() As String", NULL},
    {"SubMatches", "Count() As Long", NULL}, {"SubMatches", "Item(Index As Long) As Variant", NULL},
    {"JSON", "Parse(Text As String) As Variant", NULL}, {"JSON", "Stringify(Value, [Indent = 0]) As String", NULL},
    {"IXMLDOMNode", "nodeName() As String", NULL}, {"IXMLDOMNode", "nodeValue As Variant", NULL}, {"IXMLDOMNode", "nodeType() As DOMNodeType", NULL},
    {"IXMLDOMNode", "parentNode() As IXMLDOMNode", "IXMLDOMNode"}, {"IXMLDOMNode", "childNodes() As IXMLDOMNodeList", "IXMLDOMNodeList"},
    {"IXMLDOMNode", "firstChild() As IXMLDOMNode", "IXMLDOMNode"}, {"IXMLDOMNode", "lastChild() As IXMLDOMNode", "IXMLDOMNode"},
    {"IXMLDOMNode", "previousSibling() As IXMLDOMNode", "IXMLDOMNode"}, {"IXMLDOMNode", "nextSibling() As IXMLDOMNode", "IXMLDOMNode"},
    {"IXMLDOMNode", "Attributes() As IXMLDOMNamedNodeMap", "IXMLDOMNamedNodeMap"},
    {"IXMLDOMNode", "insertBefore(newChild As IXMLDOMNode, refChild) As IXMLDOMNode", "IXMLDOMNode"},
    {"IXMLDOMNode", "replaceChild(newChild As IXMLDOMNode, oldChild As IXMLDOMNode) As IXMLDOMNode", "IXMLDOMNode"},
    {"IXMLDOMNode", "removeChild(childNode As IXMLDOMNode) As IXMLDOMNode", "IXMLDOMNode"},
    {"IXMLDOMNode", "appendChild(newChild As IXMLDOMNode) As IXMLDOMNode", "IXMLDOMNode"}, {"IXMLDOMNode", "hasChildNodes() As Boolean", NULL},
    {"IXMLDOMNode", "ownerDocument() As DOMDocument", "DOMDocument"}, {"IXMLDOMNode", "cloneNode(deep As Boolean) As IXMLDOMNode", "IXMLDOMNode"},
    {"IXMLDOMNode", "nodeTypeString() As String", NULL}, {"IXMLDOMNode", "Text As String", NULL}, {"IXMLDOMNode", "specified() As Boolean", NULL},
    {"IXMLDOMNode", "nodeTypedValue As Variant", NULL}, {"IXMLDOMNode", "dataType() As Variant", NULL}, {"IXMLDOMNode", "xml() As String", NULL},
    {"IXMLDOMNode", "selectNodes(queryString As String) As IXMLDOMNodeList", "IXMLDOMNodeList"},
    {"IXMLDOMNode", "selectSingleNode(queryString As String) As IXMLDOMNode", "IXMLDOMNode"}, {"IXMLDOMNode", "parsed() As Boolean", NULL},
    {"IXMLDOMNode", "namespaceURI() As String", NULL}, {"IXMLDOMNode", "prefix() As String", NULL}, {"IXMLDOMNode", "baseName() As String", NULL},
    {"DOMDocument", "doctype() As IXMLDOMDocumentType", "IXMLDOMDocumentType"},
    {"DOMDocument", "documentElement As IXMLDOMElement", "IXMLDOMElement"},
    {"DOMDocument", "createElement(tagName As String) As IXMLDOMElement", "IXMLDOMElement"},
    {"DOMDocument", "createDocumentFragment() As IXMLDOMDocumentFragment", "IXMLDOMNode"},
    {"DOMDocument", "createTextNode(data As String) As IXMLDOMText", "IXMLDOMText"},
    {"DOMDocument", "createComment(data As String) As IXMLDOMComment", "IXMLDOMText"},
    {"DOMDocument", "createCDATASection(data As String) As IXMLDOMCDATASection", "IXMLDOMText"},
    {"DOMDocument", "createProcessingInstruction(target As String, data As String) As IXMLDOMProcessingInstruction", "IXMLDOMProcessingInstruction"},
    {"DOMDocument", "createAttribute(name As String) As IXMLDOMAttribute", "IXMLDOMAttribute"},
    {"DOMDocument", "createNode(Type, name As String, namespaceURI As String) As IXMLDOMNode", "IXMLDOMNode"},
    {"DOMDocument", "getElementsByTagName(tagName As String) As IXMLDOMNodeList", "IXMLDOMNodeList"},
    {"DOMDocument", "Load(xmlSource) As Boolean", NULL}, {"DOMDocument", "readyState() As Long", NULL},
    {"DOMDocument", "parseError() As IXMLDOMParseError", "IXMLDOMParseError"}, {"DOMDocument", "url() As String", NULL},
    {"DOMDocument", "async As Boolean", NULL}, {"DOMDocument", "abort()", NULL}, {"DOMDocument", "loadXML(bstrXML As String) As Boolean", NULL},
    {"DOMDocument", "Save(destination)", NULL}, {"DOMDocument", "validateOnParse As Boolean", NULL},
    {"DOMDocument", "resolveExternals As Boolean", NULL}, {"DOMDocument", "preserveWhiteSpace As Boolean", NULL},
    {"DOMDocument", "setProperty(name As String, value)", NULL}, {"DOMDocument", "getProperty(name As String) As Variant", NULL},
    {"IXMLDOMElement", "tagName() As String", NULL}, {"IXMLDOMElement", "getAttribute(name As String) As Variant", NULL},
    {"IXMLDOMElement", "setAttribute(name As String, value)", NULL}, {"IXMLDOMElement", "removeAttribute(name As String)", NULL},
    {"IXMLDOMElement", "getAttributeNode(name As String) As IXMLDOMAttribute", "IXMLDOMAttribute"},
    {"IXMLDOMElement", "setAttributeNode(DOMAttribute As IXMLDOMAttribute) As IXMLDOMAttribute", "IXMLDOMAttribute"},
    {"IXMLDOMElement", "removeAttributeNode(DOMAttribute As IXMLDOMAttribute) As IXMLDOMAttribute", "IXMLDOMAttribute"},
    {"IXMLDOMElement", "getElementsByTagName(tagName As String) As IXMLDOMNodeList", "IXMLDOMNodeList"}, {"IXMLDOMElement", "normalize()", NULL},
    {"IXMLDOMAttribute", "name() As String", NULL}, {"IXMLDOMAttribute", "Value As Variant", NULL}, {"IXMLDOMText", "data As String", NULL},
    {"IXMLDOMText", "length() As Long", NULL}, {"IXMLDOMText", "substringData(offset As Long, count As Long) As String", NULL},
    {"IXMLDOMText", "appendData(data As String)", NULL}, {"IXMLDOMText", "insertData(offset As Long, data As String)", NULL},
    {"IXMLDOMText", "deleteData(offset As Long, count As Long)", NULL},
    {"IXMLDOMText", "replaceData(offset As Long, count As Long, data As String)", NULL},
    {"IXMLDOMText", "splitText(offset As Long) As IXMLDOMText", "IXMLDOMText"}, {"IXMLDOMProcessingInstruction", "target() As String", NULL},
    {"IXMLDOMProcessingInstruction", "data As String", NULL}, {"IXMLDOMDocumentType", "name() As String", NULL},
    {"IXMLDOMNodeList", "Item(index As Long) As IXMLDOMNode", "IXMLDOMNode"}, {"IXMLDOMNodeList", "length() As Long", NULL},
    {"IXMLDOMNodeList", "nextNode() As IXMLDOMNode", "IXMLDOMNode"}, {"IXMLDOMNodeList", "reset()", NULL},
    {"IXMLDOMNamedNodeMap", "getNamedItem(name As String) As IXMLDOMNode", "IXMLDOMNode"},
    {"IXMLDOMNamedNodeMap", "setNamedItem(newItem As IXMLDOMNode) As IXMLDOMNode", "IXMLDOMNode"},
    {"IXMLDOMNamedNodeMap", "removeNamedItem(name As String) As IXMLDOMNode", "IXMLDOMNode"}, {"IXMLDOMParseError", "errorCode() As Long", NULL},
    {"IXMLDOMParseError", "url() As String", NULL}, {"IXMLDOMParseError", "reason() As String", NULL},
    {"IXMLDOMParseError", "srcText() As String", NULL}, {"IXMLDOMParseError", "Line() As Long", NULL},
    {"IXMLDOMParseError", "linepos() As Long", NULL}, {"IXMLDOMParseError", "filepos() As Long", NULL},
    {"XMLHTTP", "Open(bstrMethod As String, bstrUrl As String, [varAsync = False], [bstrUser], [bstrPassword])", NULL},
    {"XMLHTTP", "setRequestHeader(bstrHeader As String, bstrValue As String)", NULL},
    {"XMLHTTP", "getResponseHeader(bstrHeader As String) As String", NULL}, {"XMLHTTP", "getAllResponseHeaders() As String", NULL},
    {"XMLHTTP", "send([varBody])", NULL}, {"XMLHTTP", "abort()", NULL}, {"XMLHTTP", "Status() As Long", NULL},
    {"XMLHTTP", "statusText() As String", NULL}, {"XMLHTTP", "responseXML() As DOMDocument", "DOMDocument"},
    {"XMLHTTP", "responseText() As String", NULL}, {"XMLHTTP", "responseBody() As Variant", NULL}, {"XMLHTTP", "readyState() As Long", NULL},
    {"ServerXMLHTTP", "setTimeouts(resolveTimeout As Long, connectTimeout As Long, sendTimeout As Long, receiveTimeout As Long)", NULL},
    {"ServerXMLHTTP", "waitForResponse([timeoutInSeconds]) As Boolean", NULL},
    {"WinHttpRequest", "Open(Method As String, Url As String, [Async = False])", NULL},
    {"WinHttpRequest", "SetRequestHeader(Header As String, Value As String)", NULL},
    {"WinHttpRequest", "GetResponseHeader(Header As String) As String", NULL}, {"WinHttpRequest", "GetAllResponseHeaders() As String", NULL},
    {"WinHttpRequest", "Send([Body])", NULL}, {"WinHttpRequest", "Status() As Long", NULL}, {"WinHttpRequest", "StatusText() As String", NULL},
    {"WinHttpRequest", "ResponseText() As String", NULL}, {"WinHttpRequest", "ResponseBody() As Variant", NULL},
    {"WinHttpRequest", "Option(Option As WinHttpRequestOption) As Variant", NULL}, {"WinHttpRequest", "WaitForResponse([Timeout]) As Boolean", NULL},
    {"WinHttpRequest", "Abort()", NULL},
    {"WinHttpRequest", "SetTimeouts(ResolveTimeout As Long, ConnectTimeout As Long, SendTimeout As Long, ReceiveTimeout As Long)", NULL},
    {"WinHttpRequest", "SetCredentials(UserName As String, Password As String, Flags As Long)", NULL}, {"Winsock", "Accept(requestID As Long)", NULL},
    {"Winsock", "Bind([LocalPort], [LocalIP])", NULL}, {"Winsock", "BytesReceived() As Long", NULL}, {"Winsock", "Close()", NULL},
    {"Winsock", "Connect([RemoteHost], [RemotePort])", NULL}, {"Winsock", "GetData(data, [type], [maxLen])", NULL}, {"Winsock", "Listen()", NULL},
    {"Winsock", "LocalHostName() As String", NULL}, {"Winsock", "LocalIP() As String", NULL}, {"Winsock", "LocalPort As Long", NULL},
    {"Winsock", "PeekData(data, [type], [maxLen])", NULL}, {"Winsock", "Protocol As ProtocolConstants", NULL},
    {"Winsock", "RemoteHost As String", NULL}, {"Winsock", "RemoteHostIP() As String", NULL}, {"Winsock", "RemotePort As Long", NULL},
    {"Winsock", "SendData(data)", NULL}, {"Winsock", "SocketHandle() As Long", NULL}, {"Winsock", "State() As StateConstants", NULL},
    {"Printer", "DeviceName() As String", NULL}, {"Printer", "DriverName() As String", NULL}, {"Printer", "Port() As String", NULL},
    {"Printer", "FileName As String", NULL}, {"Printer", "Page() As Integer", NULL}, {"Printer", "NewPage()", NULL}, {"Printer", "EndDoc()", NULL},
    {"Printer", "KillDoc()", NULL}, {"Printer", "Orientation As Integer", NULL}, {"Printer", "PaperSize As Integer", NULL},
    {"Printer", "PaperBin As Integer", NULL}, {"Printer", "PrintQuality As Integer", NULL}, {"Printer", "ColorMode As Integer", NULL},
    {"Printer", "Copies As Integer", NULL}, {"Printer", "Duplex As Integer", NULL}, {"Printer", "Zoom As Long", NULL}, {"Printer", "Width As Long", NULL},
    {"Printer", "Height As Long", NULL}, {"Printer", "TwipsPerPixelX() As Single", NULL}, {"Printer", "TwipsPerPixelY() As Single", NULL},
    {"Printer", "TrackDefault As Boolean", NULL}, {"Printer", "RightToLeft As Boolean", NULL}, {"Printer", "FontCount() As Integer", NULL},
    {"Printer", "Fonts(Index As Integer) As String", NULL}, {"Printer", "Font As StdFont", "StdFont"}, {"Printer", "FontName As String", NULL},
    {"Printer", "FontSize As Single", NULL}, {"Printer", "FontBold As Boolean", NULL}, {"Printer", "FontItalic As Boolean", NULL},
    {"Printer", "FontUnderline As Boolean", NULL}, {"Printer", "FontStrikethru As Boolean", NULL}, {"Printer", "FontTransparent As Boolean", NULL},
    {"Printer", "ForeColor As Long", NULL}, {"Printer", "FillColor As Long", NULL}, {"Printer", "FillStyle As Integer", NULL},
    {"Printer", "DrawMode As Integer", NULL}, {"Printer", "DrawStyle As Integer", NULL}, {"Printer", "DrawWidth As Integer", NULL},
    {"Printer", "CurrentX As Single", NULL}, {"Printer", "CurrentY As Single", NULL}, {"Printer", "ScaleMode As Integer", NULL},
    {"Printer", "ScaleLeft As Single", NULL}, {"Printer", "ScaleTop As Single", NULL}, {"Printer", "ScaleWidth As Single", NULL},
    {"Printer", "ScaleHeight As Single", NULL}, {"Printer", "Scale (x1, y1)-(x2, y2)", NULL},
    {"Printer", "ScaleX(Width As Single, [FromScale], [ToScale]) As Single", NULL},
    {"Printer", "ScaleY(Height As Single, [FromScale], [ToScale]) As Single", NULL}, {"Printer", "TextWidth(Str As String) As Single", NULL},
    {"Printer", "TextHeight(Str As String) As Single", NULL}, {"Printer", "Print", NULL},
    {"Printer", "Line [Step] (x1, y1) - [Step] (x2, y2), [color], [BF]", NULL},
    {"Printer", "Circle [Step] (x, y), radius, [color], [start], [end], [aspect]", NULL}, {"Printer", "PSet [Step] (x, y), [color]", NULL},
    {"Printer", "PaintPicture(Picture, X1, Y1, [Width1], [Height1], [X2], [Y2], [Width2], [Height2], [Opcode])", NULL},
    {"Printers", "Count() As Long", NULL}, {"Printers", "Item(Index As Long) As Printer", "Printer"},
    {"StdFont", "Name As String", NULL}, {"StdFont", "Size As Currency", NULL}, {"StdFont", "Bold As Boolean", NULL}, {"StdFont", "Italic As Boolean", NULL},
    {"StdFont", "Underline As Boolean", NULL}, {"StdFont", "Strikethrough As Boolean", NULL}, {"StdFont", "Weight As Integer", NULL}, {"StdFont", "Charset As Integer", NULL},
    {"DBEngine", "Workspaces() As Workspace", "Workspaces"}, {"DBEngine", "Errors() As Errors", "Errors"},
    {"DBEngine", "OpenDatabase(Name As String, [Options], [ReadOnly], [Connect]) As Database", "Database"},
    {"DBEngine", "CreateDatabase(Name As String, Locale As String, [Option]) As Database", "Database"}, {"DBEngine", "BeginTrans()", NULL},
    {"DBEngine", "CommitTrans([Option As Long])", NULL}, {"DBEngine", "Rollback()", NULL},
    {"DBEngine", "CompactDatabase(SrcName As String, DstName As String)", NULL}, {"DBEngine", "Version() As String", NULL},
    {"Workspace", "Databases() As Database", "Databases"},
    {"Workspace", "OpenDatabase(Name As String, [Options], [ReadOnly], [Connect]) As Database", "Database"},
    {"Workspace", "CreateDatabase(Name As String, Locale As String, [Option]) As Database", "Database"}, {"Workspace", "BeginTrans()", NULL},
    {"Workspace", "CommitTrans([Options As Long])", NULL}, {"Workspace", "Rollback()", NULL}, {"Workspace", "Name() As String", NULL},
    {"Workspace", "Close()", NULL}, {"Workspaces", "Count() As Long", NULL}, {"Workspaces", "Item(Index) As Workspace", "Workspace"},
    {"Databases", "Count() As Long", NULL}, {"Databases", "Item(Index) As Database", "Database"}, {"Errors", "Count() As Long", NULL},
    {"Errors", "Item(Index) As Error", "Error"}, {"Errors", "Refresh()", NULL}, {"Error", "Number() As Long", NULL},
    {"Error", "Description() As String", NULL}, {"Error", "Source() As String", NULL},
    {"Database", "OpenRecordset(Name As String, [Type], [Options], [LockEdit]) As Recordset", "Recordset"},
    {"Database", "Execute(Query As String, [Options])", NULL}, {"Database", "RecordsAffected() As Long", NULL},
    {"Database", "TableDefs() As TableDefs", "TableDefs"}, {"Database", "QueryDefs() As QueryDefs", "QueryDefs"},
    {"Database", "CreateTableDef([Name], [Attributes], [SourceTableName], [Connect]) As TableDef", "TableDef"},
    {"Database", "CreateQueryDef([Name], [SQLText]) As QueryDef", "QueryDef"}, {"Database", "Name() As String", NULL},
    {"Database", "Updatable() As Boolean", NULL}, {"Database", "Connect() As String", NULL}, {"Database", "Version() As String", NULL},
    {"Database", "Close()", NULL}, {"Recordset", "AddNew()", NULL}, {"Recordset", "Edit()", NULL},
    {"Recordset", "Update([UpdateType As Long], [Force As Boolean])", NULL}, {"Recordset", "CancelUpdate([UpdateType As Long])", NULL},
    {"Recordset", "Delete()", NULL}, {"Recordset", "MoveFirst()", NULL}, {"Recordset", "MoveLast([Options As Long])", NULL},
    {"Recordset", "MoveNext()", NULL}, {"Recordset", "MovePrevious()", NULL}, {"Recordset", "Move(Rows As Long, [StartBookmark])", NULL},
    {"Recordset", "FindFirst(Criteria As String)", NULL}, {"Recordset", "FindLast(Criteria As String)", NULL},
    {"Recordset", "FindNext(Criteria As String)", NULL}, {"Recordset", "FindPrevious(Criteria As String)", NULL},
    {"Recordset", "NoMatch() As Boolean", NULL}, {"Recordset", "Seek(Comparison As String, Key1, [Key2])", NULL},
    {"Recordset", "Index As String", NULL}, {"Recordset", "BOF() As Boolean", NULL}, {"Recordset", "EOF() As Boolean", NULL},
    {"Recordset", "RecordCount() As Long", NULL}, {"Recordset", "Fields() As Fields", "Fields"}, {"Recordset", "Bookmark As Variant", NULL},
    {"Recordset", "LastModified() As Variant", NULL}, {"Recordset", "AbsolutePosition As Long", NULL},
    {"Recordset", "PercentPosition As Single", NULL}, {"Recordset", "EditMode() As Integer", NULL}, {"Recordset", "Filter As String", NULL},
    {"Recordset", "Sort As String", NULL}, {"Recordset", "GetRows([NumRows]) As Variant", NULL},
    {"Recordset", "OpenRecordset([Type], [Options]) As Recordset", "Recordset"}, {"Recordset", "Clone() As Recordset", "Recordset"},
    {"Recordset", "Requery([NewQueryDef])", NULL}, {"Recordset", "Name() As String", NULL}, {"Recordset", "Type() As Integer", NULL},
    {"Recordset", "Updatable() As Boolean", NULL}, {"Recordset", "Close()", NULL}, {"Field", "Value As Variant", NULL},
    {"Field", "Name As String", NULL}, {"Field", "Type As Integer", NULL}, {"Field", "Size As Long", NULL}, {"Field", "Required As Boolean", NULL},
    {"Field", "DefaultValue As Variant", NULL}, {"Field", "Attributes As Long", NULL}, {"Field", "OrdinalPosition As Integer", NULL},
    {"Field", "SourceTable() As String", NULL}, {"Field", "SourceField() As String", NULL}, {"Field", "FieldSize() As Long", NULL},
    {"Field", "AppendChunk(Val)", NULL}, {"Field", "GetChunk(Offset As Long, Bytes As Long) As Variant", NULL}, {"Fields", "Count() As Long", NULL},
    {"Fields", "Item(Index) As Field", "Field"}, {"Fields", "Append(Object As Field)", NULL}, {"Fields", "Delete(Name As String)", NULL},
    {"Fields", "Refresh()", NULL}, {"TableDef", "Name As String", NULL}, {"TableDef", "Fields() As Fields", "Fields"},
    {"TableDef", "Indexes() As Indexes", "Indexes"}, {"TableDef", "CreateField([Name], [Type], [Size]) As Field", "Field"},
    {"TableDef", "CreateIndex([Name]) As Index", "Index"}, {"TableDef", "RecordCount() As Long", NULL}, {"TableDef", "Attributes As Long", NULL},
    {"TableDef", "Updatable() As Boolean", NULL}, {"TableDef", "OpenRecordset([Type], [Options]) As Recordset", "Recordset"},
    {"TableDefs", "Count() As Long", NULL}, {"TableDefs", "Item(Index) As TableDef", "TableDef"}, {"TableDefs", "Append(Object As TableDef)", NULL},
    {"TableDefs", "Delete(Name As String)", NULL}, {"TableDefs", "Refresh()", NULL}, {"Index", "Name As String", NULL},
    {"Index", "Fields As Fields", "Fields"}, {"Index", "Primary As Boolean", NULL}, {"Index", "Unique As Boolean", NULL},
    {"Index", "Required As Boolean", NULL}, {"Index", "CreateField([Name], [Type], [Size]) As Field", "Field"}, {"Indexes", "Count() As Long", NULL},
    {"Indexes", "Item(Index) As Index", "Index"}, {"Indexes", "Append(Object As Index)", NULL}, {"Indexes", "Delete(Name As String)", NULL},
    {"Indexes", "Refresh()", NULL}, {"QueryDef", "Name As String", NULL}, {"QueryDef", "SQL As String", NULL},
    {"QueryDef", "Parameters() As Parameters", "Parameters"}, {"QueryDef", "OpenRecordset([Type], [Options], [LockEdit]) As Recordset", "Recordset"},
    {"QueryDef", "Execute([Options])", NULL}, {"QueryDef", "RecordsAffected() As Long", NULL}, {"QueryDef", "Close()", NULL},
    {"QueryDefs", "Count() As Long", NULL}, {"QueryDefs", "Item(Index) As QueryDef", "QueryDef"}, {"QueryDefs", "Append(Object As QueryDef)", NULL},
    {"QueryDefs", "Delete(Name As String)", NULL}, {"QueryDefs", "Refresh()", NULL}, {"Parameter", "Name() As String", NULL},
    {"Parameter", "Value As Variant", NULL}, {"Parameter", "Type As Integer", NULL}, {"Parameters", "Count() As Long", NULL},
    {"Parameters", "Item(Index) As Parameter", "Parameter"},
    /* (A13 V7) a UserControl's */
    {"PropertyBag", "ReadProperty(Name As String, [DefaultValue]) As Variant", NULL},
    {"PropertyBag", "WriteProperty(Name As String, Value, [DefaultValue])", NULL}, {"PropertyBag", "Contents As Variant", NULL},
    {"AmbientProperties", "BackColor() As OLE_COLOR", NULL}, {"AmbientProperties", "DisplayAsDefault() As Boolean", NULL},
    {"AmbientProperties", "DisplayName() As String", NULL}, {"AmbientProperties", "Font() As StdFont", "StdFont"},
    {"AmbientProperties", "ForeColor() As OLE_COLOR", NULL}, {"AmbientProperties", "LocaleID() As Long", NULL},
    {"AmbientProperties", "RightToLeft() As Boolean", NULL},
    {"AmbientProperties", "ScaleUnits() As String", NULL}, {"AmbientProperties", "SupportsMnemonics() As Boolean", NULL}, {"AmbientProperties", "ShowGrabHandles() As Boolean", NULL},
    {"AmbientProperties", "ShowHatching() As Boolean", NULL}, {"AmbientProperties", "TextAlign() As Integer", NULL},
    {"AmbientProperties", "UIDead() As Boolean", NULL}, {"AmbientProperties", "UserMode() As Boolean", NULL},
    {NULL, NULL, NULL}};

/* (A13 V6) Other names of theirs, and the classes that have another's members too */
static const struct
{
    const char *name;
    const char *cls;
} i_ALSO[] = {{"DOMDocument26", "DOMDocument"}, {"DOMDocument30", "DOMDocument"}, {"DOMDocument40", "DOMDocument"}, {"DOMDocument60", "DOMDocument"},
              {"FreeThreadedDOMDocument", "DOMDocument"}, {"FreeThreadedDOMDocument60", "DOMDocument"}, {"IXMLDOMDocument", "DOMDocument"},
              {"IXMLDOMDocument2", "DOMDocument"}, {"IXMLDOMCDATASection", "IXMLDOMText"}, {"IXMLDOMComment", "IXMLDOMText"},
              {"IXMLDOMDocumentFragment", "IXMLDOMNode"}, {"IXMLDOMSelection", "IXMLDOMNodeList"}, {"XMLHTTP30", "XMLHTTP"}, {"XMLHTTP60", "XMLHTTP"},
              {"ServerXMLHTTP30", "ServerXMLHTTP"}, {"ServerXMLHTTP60", "ServerXMLHTTP"}, {"Socket", "Winsock"}, {NULL, NULL}},
  i_BASE[] = {{"DOMDocument", "IXMLDOMNode"}, {"IXMLDOMElement", "IXMLDOMNode"}, {"IXMLDOMAttribute", "IXMLDOMNode"}, {"IXMLDOMText", "IXMLDOMNode"},
              {"IXMLDOMProcessingInstruction", "IXMLDOMNode"}, {"IXMLDOMDocumentType", "IXMLDOMNode"}, {"IXMLDOMNamedNodeMap", "IXMLDOMNodeList"},
              {"ServerXMLHTTP", "XMLHTTP"}, {NULL, NULL}};

/* Words of statements that are not keywords of the lexer */
static const char *i_WORDS[] = {"Debug", "Err", "Open", "Close", "Input", "Line", "Write", "Get", "Put", "Name", "Randomize", "Lib", "Alias", "PtrSafe", "LongPtr",
                                "Event", "RaiseEvent", "Implements", "WithEvents", "Collection", "CommonDialog", "Attribute", "Explicit",
                                "Base", "Compare", "Text", "Binary", "Output", "Append", "Random", "Access", "Read",
                                "LSet", "RSet", "Lock", "Unlock", "Width", "Dictionary", "FileSystemObject", "RegExp", "TextStream",
                                "File", "Folder", "Files", "Folders", "Drive", "Drives", "MatchCollection", "Match", "SubMatches",
                                "JSON", "DOMDocument", "IXMLDOMNode", "IXMLDOMElement", "IXMLDOMAttribute", "IXMLDOMText", "IXMLDOMComment",
                                "IXMLDOMCDATASection", "IXMLDOMProcessingInstruction", "IXMLDOMNodeList", "IXMLDOMNamedNodeMap", "IXMLDOMParseError",
                                "XMLHTTP", "ServerXMLHTTP", "WinHttpRequest", "Winsock", "Socket",
                                "Printer", "Printers", "DBEngine", "Workspace", "Database", "Recordset", "Fields", "Field", "TableDefs", "TableDef", "Indexes", "Index",
                                "QueryDefs", "QueryDef", "Parameters", "Parameter", "PropertyBag", NULL};

/*---------------------------------------------------------------------------*/

static int i_starts(const char *name, const char *prefix)
{
    for (; *prefix != '\0'; ++prefix, ++name)
    {
        char a = *name, b = *prefix;
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = (char)(b - 'A' + 'a');
        if (a != b)
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/* The class of the runtime's library that is name; NULL it is none */
static const char *i_lib_class(const char *name)
{
    int i;
    for (i = 0; i_ALSO[i].name != NULL; ++i)
        if (gx_eq(i_ALSO[i].name, name))
            name = i_ALSO[i].cls;
    for (i = 0; i_LIB[i].cls != NULL; ++i)
        if (gx_eq(i_LIB[i].cls, name))
            return i_LIB[i].cls;
    return NULL;
}

/* Has cls the members the table gives for of: its own, or those of what it is too */
static int i_lib_has(const char *cls, const char *of)
{
    int i;
    if (gx_eq(cls, of))
        return 1;
    for (i = 0; i_BASE[i].name != NULL; ++i)
        if (gx_eq(i_BASE[i].name, cls))
            return i_lib_has(i_BASE[i].cls, of);
    return 0;
}

/* Its member name, an index of i_LIB; -1 none */
static int i_lib_member(const char *cls, const char *name)
{
    size_t n = strlen(name);
    int i;
    for (i = 0; i_LIB[i].cls != NULL; ++i)
        if (i_lib_has(cls, i_LIB[i].cls) && strcspn(i_LIB[i].text, "( ") == n && i_starts(i_LIB[i].text, name))
            return i;
    return -1;
}

/*---------------------------------------------------------------------------*/

static void i_add(void *data, const char *name)
{
    Names *ns = data;
    int i;
    if (name == NULL || *name == '\0' || !i_starts(name, ns->prefix))
        return;
    for (i = 0; i < ns->v.n; ++i)
    {
        if (gx_eq(ns->v.p[i], name))
            return;
    }
    vec_push(ns->nb, &ns->v, (void *)name);
}

/*---------------------------------------------------------------------------*/

static void i_add_list(Names *ns, const char *const *list)
{
    for (; *list != NULL; ++list)
        i_add(ns, *list);
}

/*---------------------------------------------------------------------------*/

static int i_icmp(const void *a, const void *b)
{
    const char *x = *(const char *const *)a, *y = *(const char *const *)b;
    for (;; ++x, ++y)
    {
        char p = *x, q = *y;
        if (p >= 'A' && p <= 'Z')
            p = (char)(p - 'A' + 'a');
        if (q >= 'A' && q <= 'Z')
            q = (char)(q - 'A' + 'a');
        if (p != q || p == '\0')
            return (unsigned char)p - (unsigned char)q;
    }
}

/*---------------------------------------------------------------------------*/

static int i_is_ident(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || (unsigned char)c >= 0x80;
}

/*---------------------------------------------------------------------------*/

static void i_parse_all(NBasic *nb)
{
    int i;
    if (nb->parsed)
        return;
    for (i = 0; i < nb->modules.n; ++i)
        gx_parse(nb, nb->modules.p[i]);
    nb->parsed = 1;
}

/*---------------------------------------------------------------------------*/

static int i_same_path(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; ++a, ++b)
    {
        char x = *a == '\\' ? '/' : *a, y = *b == '\\' ? '/' : *b;
        if (x >= 'A' && x <= 'Z')
            x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z')
            y = (char)(y - 'A' + 'a');
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

/* The module of pathname and the procedure line is in */
static int i_place(NBasic *nb, const char *pathname, uint32_t line, Place *pl)
{
    int i;
    memset(pl, 0, sizeof(*pl));
    pl->nb = nb;
    pl->line = (int)line;
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        if (i_same_path(mod->path, pathname))
            pl->mod = mod;
    }
    if (pl->mod == NULL)
        return 0;
    /* A procedure without its End yet goes on to the next one */
    for (i = 0; i < pl->mod->procs.n; ++i)
    {
        Proc *p = pl->mod->procs.p[i];
        if (p->line <= pl->line && (p->endline == 0 || pl->line <= p->endline) && (pl->proc == NULL || p->line > pl->proc->line))
            pl->proc = p;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static Module *i_module(NBasic *nb, const char *name)
{
    int i;
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        if (gx_eq(mod->name, name))
            return mod;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static Udt *i_udt(NBasic *nb, const char *name)
{
    int i, k;
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        for (k = 0; k < mod->types.n; ++k)
        {
            Udt *u = mod->types.p[k];
            if (gx_eq(u->name, name))
                return u;
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* (A13 V7) What a form has of one of the program's user controls: a control, with the members of its .ctl's code */
static Ref i_usercontrol(Module *mod)
{
    Ref r;
    memset(&r, 0, sizeof(r));
    r.kind = R_CONTROL;
    r.mod = mod;
    r.comp = ncomp_find("TUserControl");
    r.ctl = r.comp != NULL ? (int)r.comp->kind : 0;
    return r;
}

/*---------------------------------------------------------------------------*/

static Ref i_of_type(NBasic *nb, const Ty *ty)
{
    Ref r;
    memset(&r, 0, sizeof(r));
    if (ty->k == TY_UDT && ty->tname != NULL)
    {
        Module *mod = i_module(nb, ty->tname);
        if (mod != NULL && mod->uc)
            r = i_usercontrol(mod);
        else if (mod != NULL && mod->is_class)
            r.kind = R_OBJECT, r.mod = mod;
        else if ((r.udt = i_udt(nb, ty->tname)) != NULL)
            r.kind = R_UDT;
        else if (gx_eq(ty->tname, "Collection"))
            r.kind = R_COLL;
        else if (gx_eq(ty->tname, "CommonDialog"))
            r.kind = R_DLG;
        else if ((r.lib = i_lib_class(ty->tname)) != NULL)
            r.kind = R_LIB;
        else if ((r.comp = ncomp_vb6(ty->tname)) != NULL)
        {
            /* (A13 V4) a kind of control: As TextBox */
            r.kind = R_CONTROL;
            r.ctl = r.comp->kind;
        }
    }
    return r;
}

/*---------------------------------------------------------------------------*/

/* Calls func on every statement of body, inside blocks too */
static void i_walk(Vec *body, void (*func)(void *, Stmt *), void *data)
{
    int i, k;
    for (i = 0; i < body->n; ++i)
    {
        Stmt *s = body->p[i];
        func(data, s);
        i_walk(&s->body, func, data);
        i_walk(&s->els, func, data);
        for (k = 0; k < s->cases.n; ++k)
            i_walk(&((Case *)s->cases.p[k])->body, func, data);
    }
}

/*---------------------------------------------------------------------------*/

/* A local or a parameter of the procedure */
typedef struct _find_t Find;
struct _find_t
{
    const char *name;
    Decl *decl;
    Stmt *with; /* the innermost With around line */
    int line;
};

static void i_find_local(void *data, Stmt *s)
{
    Find *f = data;
    int i;
    if ((s->kind == ST_DIM || s->kind == ST_CONST) && f->decl == NULL && f->name != NULL)
    {
        for (i = 0; i < s->decls.n; ++i)
        {
            Decl *d = s->decls.p[i];
            if (gx_eq(d->name, f->name))
                f->decl = d;
        }
    }
    if (s->kind == ST_WITH && s->line < f->line && (s->endline == 0 || f->line <= s->endline) && (f->with == NULL || s->line > f->with->line))
        f->with = s;
}

/*---------------------------------------------------------------------------*/

static Param *i_param(Proc *p, const char *name)
{
    int i;
    for (i = 0; p != NULL && i < p->params.n; ++i)
    {
        Param *pm = p->params.p[i];
        if (gx_eq(pm->name, name))
            return pm;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* A declaration at the module's level; pub: only the public ones */
static Decl *i_mod_decl(Module *mod, const char *name, int pub)
{
    int i, k;
    for (i = 0; i < mod->decls.n; ++i)
    {
        Stmt *s = mod->decls.p[i];
        if (pub && s->flag != SC_PUBLIC)
            continue;
        for (k = 0; k < s->decls.n; ++k)
        {
            Decl *d = s->decls.p[k];
            if (gx_eq(d->name, name))
                return d;
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static Proc *i_mod_proc(Module *mod, const char *name, int pub)
{
    int i;
    Proc *found = NULL;
    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        if ((!pub || !p->is_private) && gx_eq(p->name, name))
        {
            /* A property's Get says its type */
            if (found == NULL || p->prop == 1)
                found = p;
        }
    }
    return found;
}

/*---------------------------------------------------------------------------*/

static FCtl *i_control(Module *mod, const char *name)
{
    int i;
    for (i = 0; mod->is_form && i < mod->fctls.n; ++i)
    {
        FCtl *c = mod->fctls.p[i];
        if (gx_eq(c->name, name))
            return c;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static EnumDef *i_enum(Module *mod, const char *name, int pub)
{
    int i;
    for (i = 0; i < mod->enums.n; ++i)
    {
        EnumDef *e = mod->enums.p[i];
        if ((!pub || !e->is_private) && gx_eq(e->name, name))
            return e;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static void i_loc(Loc *loc, const Module *mod, int line, int col)
{
    if (loc != NULL)
    {
        loc->path = mod->path;
        loc->line = line;
        loc->col = col;
    }
}

/*---------------------------------------------------------------------------*/

/* A member of what r stands for: its type, and where it is declared */
static Ref i_member(Place *pl, const Ref *r, const char *name, Loc *loc)
{
    Ref none;
    memset(&none, 0, sizeof(none));
    switch (r->kind)
    {
    case R_MODULE:
    case R_OBJECT:
    {
        /* Inside the class itself (Me) the private members count too */
        int pub = r->mod != pl->mod;
        Decl *d = NULL;
        Proc *p = NULL;
        FCtl *c = NULL;
        EnumDef *e = NULL;
        if (r->kind == R_OBJECT && (c = i_control(r->mod, name)) != NULL)
        {
            Ref ref = none;
            ref.kind = R_CONTROL;
            ref.mod = c->uctl != NULL ? i_module(pl->nb, c->uctl) : NULL;
            ref.ctl = c->kind;
            ref.comp = c->comp;
            ref.array = c->index > 0;
            if (loc != NULL)
            {
                loc->path = r->mod->nfpath;
                loc->line = c->line;
                loc->col = 1;
            }
            return ref;
        }
        if ((d = i_mod_decl(r->mod, name, pub)) != NULL)
        {
            i_loc(loc, r->mod, d->line, d->col);
            return i_of_type(pl->nb, &d->ty);
        }
        if ((p = i_mod_proc(r->mod, name, pub)) != NULL)
        {
            i_loc(loc, r->mod, p->line, p->col);
            return i_of_type(pl->nb, &p->ret);
        }
        if (r->kind == R_MODULE && (e = i_enum(r->mod, name, pub)) != NULL)
        {
            Ref ref = none;
            ref.kind = R_ENUM;
            ref.en = e;
            i_loc(loc, r->mod, e->line, e->col);
            return ref;
        }
        if (r->kind == R_OBJECT && r->mod->is_form && gx_eq(name, "Controls"))
        {
            Ref ref = none;
            ref.kind = R_CONTROLS;
            return ref;
        }
        /* (A13 V7) a user control's own */
        if (r->kind == R_OBJECT && r->mod->uc && !pub && gx_eq(name, "Ambient"))
        {
            Ref ref = none;
            ref.kind = R_LIB;
            ref.lib = "AmbientProperties";
            return ref;
        }
        if (r->kind == R_OBJECT && r->mod->uc && !pub && gx_eq(name, "Extender"))
            return i_usercontrol(r->mod);
        return none;
    }

    case R_CONTROL:
        /* (A13 V7) a user control: what its .ctl makes public */
        if (r->mod != NULL)
        {
            Decl *d = i_mod_decl(r->mod, name, 1);
            Proc *p = i_mod_proc(r->mod, name, 1);
            if (d != NULL)
                i_loc(loc, r->mod, d->line, d->col);
            else if (p != NULL)
                i_loc(loc, r->mod, p->line, p->col);
            return d != NULL ? i_of_type(pl->nb, &d->ty) : p != NULL ? i_of_type(pl->nb, &p->ret) : none;
        }
        /* (A13 V7) a Data control's Recordset and Database */
        if (r->comp != NULL && strcmp(r->comp->nform, "data") == 0 && (gx_eq(name, "Recordset") || gx_eq(name, "Database")))
        {
            Ref ref = none;
            ref.kind = R_LIB;
            ref.lib = gx_eq(name, "Recordset") ? "Recordset" : "Database";
            return ref;
        }
        return none;

    case R_UDT:
    {
        int i;
        for (i = 0; i < r->udt->members.n; ++i)
        {
            Decl *d = r->udt->members.p[i];
            if (gx_eq(d->name, name))
            {
                i_loc(loc, r->udt->mod, d->line, d->col);
                return i_of_type(pl->nb, &d->ty);
            }
        }
        return none;
    }

    case R_ENUM:
    {
        int i;
        for (i = 0; i < r->en->members.n; ++i)
        {
            Decl *d = r->en->members.p[i];
            if (gx_eq(d->name, name) && loc != NULL)
            {
                int m;
                for (m = 0; m < pl->nb->modules.n; ++m)
                {
                    Module *mod = pl->nb->modules.p[m];
                    int k;
                    for (k = 0; k < mod->enums.n; ++k)
                    {
                        if (mod->enums.p[k] == r->en)
                            i_loc(loc, mod, d->line, d->col);
                    }
                }
            }
        }
        return none;
    }

    case R_LIB:
    {
        /* files("a.txt").Size: a collection's own member, else its element's (the chain has no arguments) */
        int i = i_lib_member(r->lib, name), item = i_lib_member(r->lib, "Item");
        if (i < 0 && item >= 0 && i_LIB[item].gives != NULL)
            i = i_lib_member(i_LIB[item].gives, name);
        if (i >= 0 && i_LIB[i].gives != NULL)
        {
            Ref ref = none;
            ref.kind = R_LIB;
            ref.lib = i_LIB[i].gives;
            return ref;
        }
        return none;
    }

    default:
        return none;
    }
}

/*---------------------------------------------------------------------------*/

/* A name alone, where the caret is: its type, and where it is declared */
static Ref i_name(Place *pl, const char *name, Loc *loc)
{
    Ref r;
    Find f;
    Param *pm;
    int i;
    memset(&r, 0, sizeof(r));
    memset(&f, 0, sizeof(f));

    if ((gx_eq(name, "Me") && pl->mod->is_class) || (gx_eq(name, "UserControl") && pl->mod->uc))
    {
        r.kind = R_OBJECT;
        r.mod = pl->mod;
        return r;
    }

    /* The procedure's own */
    if ((pm = i_param(pl->proc, name)) != NULL)
    {
        i_loc(loc, pl->mod, pm->line, pm->col);
        return i_of_type(pl->nb, &pm->ty);
    }
    if (pl->proc != NULL)
    {
        f.name = name;
        f.line = pl->line;
        i_walk(&pl->proc->body, i_find_local, &f);
        if (f.decl != NULL)
        {
            i_loc(loc, pl->mod, f.decl->line, f.decl->col);
            return i_of_type(pl->nb, &f.decl->ty);
        }
        if (pl->proc->is_func && gx_eq(pl->proc->name, name))
        {
            i_loc(loc, pl->mod, pl->proc->line, pl->proc->col);
            return i_of_type(pl->nb, &pl->proc->ret);
        }
    }

    /* The module's own, private ones too */
    {
        Ref self;
        memset(&self, 0, sizeof(self));
        self.kind = pl->mod->is_class ? R_OBJECT : R_MODULE;
        self.mod = pl->mod;
        r = i_member(pl, &self, name, loc);
        if (r.kind != R_NONE || i_mod_decl(pl->mod, name, 0) != NULL || i_mod_proc(pl->mod, name, 0) != NULL)
            return r;
        if (pl->mod->is_class && i_enum(pl->mod, name, 0) != NULL)
        {
            r.kind = R_ENUM;
            r.en = i_enum(pl->mod, name, 0);
            i_loc(loc, pl->mod, r.en->line, r.en->col);
            return r;
        }
    }

    /* Modules, and what other modules make public */
    for (i = 0; i < pl->nb->modules.n; ++i)
    {
        Module *mod = pl->nb->modules.p[i];
        if (gx_eq(mod->name, name) && (!mod->is_class || mod->is_form))
        {
            /* A form's name is its default instance */
            r.kind = mod->is_form ? R_OBJECT : R_MODULE;
            r.mod = mod;
            i_loc(loc, mod, 1, 1);
            return r;
        }
    }
    for (i = 0; i < pl->nb->modules.n; ++i)
    {
        Module *mod = pl->nb->modules.p[i];
        Ref m;
        memset(&m, 0, sizeof(m));
        m.kind = R_MODULE;
        m.mod = mod;
        if (mod->is_class || mod == pl->mod)
            continue;
        if (i_mod_decl(mod, name, 1) != NULL || i_mod_proc(mod, name, 1) != NULL || i_enum(mod, name, 1) != NULL)
            return i_member(pl, &m, name, loc);
    }
    for (i = 0; i < pl->nb->modules.n; ++i)
    {
        Module *mod = pl->nb->modules.p[i];
        Udt *u = NULL;
        if (gx_eq(mod->name, name) && mod->is_class)
        {
            /* A class's name: where it is, nothing to complete after it */
            i_loc(loc, mod, 1, 1);
            return r;
        }
        if ((u = i_udt(pl->nb, name)) != NULL && u->mod == mod)
        {
            i_loc(loc, mod, u->line, u->col);
            return r;
        }
    }

    if (gx_eq(name, "Err"))
        r.kind = R_ERR;
    else if (gx_eq(name, "App"))
        r.kind = R_APP;
    else if (gx_eq(name, "Screen"))
        r.kind = R_SCREEN;
    else if (gx_eq(name, "Clipboard"))
        r.kind = R_CLIPBOARD;
    else if (gx_eq(name, "Debug"))
        r.kind = R_DEBUG;
    else if (gx_eq(name, "JSON"))
        r.kind = R_LIB, r.lib = "JSON";
    else if (gx_eq(name, "DBEngine"))
        r.kind = R_LIB, r.lib = "DBEngine";
    else if (gx_eq(name, "Printer"))
        r.kind = R_LIB, r.lib = "Printer";
    else if (gx_eq(name, "Printers"))
        r.kind = R_LIB, r.lib = "Printers";
    return r;
}

/*---------------------------------------------------------------------------*/

/* The innermost With's object around the caret */
static Ref i_expr_ref(Place *pl, Expr *e);

static Ref i_with(Place *pl)
{
    Find f;
    Ref none;
    memset(&f, 0, sizeof(f));
    memset(&none, 0, sizeof(none));
    if (pl->proc == NULL)
        return none;
    f.line = pl->line;
    i_walk(&pl->proc->body, i_find_local, &f);
    return f.with != NULL ? i_expr_ref(pl, f.with->a) : none;
}

/*---------------------------------------------------------------------------*/

static Ref i_expr_ref(Place *pl, Expr *e)
{
    Ref r, base;
    memset(&r, 0, sizeof(r));
    if (e == NULL)
        return r;
    switch (e->kind)
    {
    case EX_NAME:
        return i_name(pl, e->s, NULL);
    case EX_CALL:
        return i_expr_ref(pl, e->a);
    case EX_MEMBER:
        base = e->a != NULL ? i_expr_ref(pl, e->a) : i_with(pl);
        return i_member(pl, &base, e->s, NULL);
    case EX_PAREN:
        return i_expr_ref(pl, e->a);
    default:
        return r;
    }
}

/*---------------------------------------------------------------------------*/

/*
 * The chain before the word at the end of text (len bytes): its names, last
 * first, in names; *with when it starts with a dot (a With's object).
 * The word itself: [*word, len).
 */
static int i_chain(NBasic *nb, const char *text, int len, const char **names, int max, int *with, int *word)
{
    int i = len, n = 0;
    while (i > 0 && i_is_ident(text[i - 1]))
        i--;
    *word = i;
    *with = 0;
    while (i > 0 && text[i - 1] == '.' && n < max)
    {
        int end;
        i--;
        /* f(x).y: the call's arguments do not matter */
        if (i > 0 && text[i - 1] == ')')
        {
            int depth = 0;
            while (i > 0)
            {
                char c = text[--i];
                if (c == ')')
                    depth++;
                else if (c == '(' && --depth == 0)
                    break;
            }
        }
        if (i > 0 && strchr("$%&!#@", text[i - 1]) != NULL && text[i - 1] != '\0')
            i--;
        end = i;
        while (i > 0 && i_is_ident(text[i - 1]))
            i--;
        if (end == i)
        {
            /* A dot after nothing: With's object */
            *with = 1;
            break;
        }
        names[n++] = ar_strndup(nb, text + i, (size_t)(end - i));
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* What the chain names[n-1] ... names[0] stands for */
static Ref i_resolve(Place *pl, const char **names, int n, int with)
{
    Ref r;
    int i;
    if (with)
    {
        r = i_with(pl);
        i = n;
    }
    else
    {
        r = i_name(pl, names[n - 1], NULL);
        i = n - 1;
    }
    while (i > 0 && r.kind != R_NONE)
    {
        i--;
        r = i_member(pl, &r, names[i], NULL);
    }
    return r;
}

/*---------------------------------------------------------------------------*/

static void i_add_decls(Names *ns, Vec *decls, int pub)
{
    int i, k;
    for (i = 0; i < decls->n; ++i)
    {
        Stmt *s = decls->p[i];
        if (pub && s->flag != SC_PUBLIC)
            continue;
        for (k = 0; k < s->decls.n; ++k)
            i_add(ns, ((Decl *)s->decls.p[k])->name);
    }
}

/*---------------------------------------------------------------------------*/

static void i_add_procs(Names *ns, Module *mod, int pub)
{
    int i;
    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        if (!pub || !p->is_private)
            i_add(ns, p->name);
    }
}

/*---------------------------------------------------------------------------*/

static void i_add_enums(Names *ns, Module *mod, int pub, int members)
{
    int i, k;
    for (i = 0; i < mod->enums.n; ++i)
    {
        EnumDef *e = mod->enums.p[i];
        if (pub && e->is_private)
            continue;
        i_add(ns, e->name);
        for (k = 0; members && k < e->members.n; ++k)
            i_add(ns, ((Decl *)e->members.p[k])->name);
    }
}

/*---------------------------------------------------------------------------*/

/* (A13 V7) What a Data control's fields are shown in (gx/basic/gxdata.c's i_how) */
static int i_bindable(const NComp *comp)
{
    static const char *const names[] = {"TLabel", "TStaticText", "TEdit", "TMemo", "TMaskEdit", "TLabeledEdit", "TRichEdit", "TCheckBox", "TCheckBox3",
                                        "TComboBox", "TDropDownList", "TListBox", "TDateTimePicker", "TPictureBox", "TImage", "TStringGrid", NULL};
    int i;
    for (i = 0; names[i] != NULL; ++i)
        if (strcmp(names[i], comp->name) == 0)
            return 1;
    return 0;
}

/* A control's members by VB6's names, from its component's descriptor (ncomp.h) */
static void i_add_control(Names *ns, int kind, const NComp *comp)
{
    if (comp == NULL)
        comp = ncomp_of_kind((uint32_t)kind);
    const NCMember *common = NULL;
    uint32_t i, n = 0;
    if (comp == NULL)
        return;
    /* the run time's for every control (gx/basic/gxgui.c's i_common), those with no window of their own the first two */
    static const char *every[] = {"Tag", "Parent", NULL};
    static const char *shown[] = {"Left", "Top", "Width", "Height", "Move", "TabIndex", "TabStop", "ToolTipText", "Font", "FontName", "FontSize",
                                  "FontBold", "FontItalic", "FontUnderline", "FontStrikethru", "BackColor", "ForeColor", "MousePointer",
                                  "Container", "hWnd", "ZOrder", "Refresh", NULL};
    i_add_list(ns, every);
    if (comp->kind != NC_KIND_TIMER && comp->kind != NC_KIND_NONVISUAL && comp->kind != NC_KIND_MENUITEM)
        i_add_list(ns, shown);
    if (comp->kind == NC_KIND_PICTURE)
    {
        i_add_list(ns, i_DRAW_MEMBERS);
        i_add(ns, "AutoSize");
    }
    if (comp->kind == NC_KIND_EDIT || comp->kind == NC_KIND_TEXTVIEW)
        i_add_list(ns, i_TEXT_MEMBERS);
    if (comp->kind == NC_KIND_LISTBOX || comp->kind == NC_KIND_POPUP || comp->kind == NC_KIND_COMBO)
        i_add_list(ns, i_LIST_MEMBERS);
    if (comp->kind == NC_KIND_LISTBOX)
        i_add_list(ns, i_LISTBOX_MEMBERS);
    if (comp->kind == NC_KIND_TABLEVIEW)
        i_add_list(ns, i_LISTVIEW_MEMBERS);
    if (strcmp(comp->nform, "pagecontrol") == 0)
        i_add_list(ns, i_TABS_MEMBERS);
    if (strcmp(comp->nform, "data") == 0)
    {
        static const char *data[] = {"Align", "BOFAction", "Connect", "Database", "DatabaseName", "DefaultCursorType", "DefaultType", "EditMode",
                                     "EOFAction", "Exclusive", "Options", "ReadOnly", "Recordset", "RecordsetType", "RecordSource",
                                     "UpdateControls", "UpdateRecord", NULL};
        i_add_list(ns, data);
    }
    if (i_bindable(comp))
    {
        static const char *bound[] = {"DataChanged", "DataField", "DataSource", NULL};
        i_add_list(ns, bound);
    }
    common = ncomp_common(comp, &n);
    for (i = 0; i < n; ++i)
    {
        if ((common[i].flags & NCM_HIDDEN) == 0)
            i_add(ns, common[i].basic);
    }
    for (i = 0; i < comp->nmembers; ++i)
    {
        const NCMember *m = &comp->members[i];
        if ((m->flags & (NCM_GET | NCM_SET | NCM_METHOD)) != 0 && (m->flags & NCM_HIDDEN) == 0)
            i_add(ns, m->basic);
    }
}

/*---------------------------------------------------------------------------*/

/* What a form, an MDI form, a user control has of its own */
static void i_add_own(Names *ns, const Module *mod)
{
    const char *const *of[3] = {em_formown(), em_mdiown(), em_ucown()};
    int i, k;
    for (i = 0; i < 3; ++i)
        for (k = 0; of[i][k] != NULL; ++k)
            if (em_ownname(mod, of[i][k]))
                i_add(ns, of[i][k]);
}

/*---------------------------------------------------------------------------*/

static void i_add_members(Names *ns, Place *pl, const Ref *r)
{
    int i, pub = r->mod != pl->mod;
    switch (r->kind)
    {
    case R_MODULE:
        i_add_decls(ns, &r->mod->decls, pub);
        i_add_procs(ns, r->mod, pub);
        i_add_enums(ns, r->mod, pub, 0);
        break;
    case R_OBJECT:
        if (r->mod->is_form)
        {
            i_add_own(ns, r->mod);
            i_add_list(ns, i_DRAW_MEMBERS);
            for (i = 0; i < r->mod->fctls.n; ++i)
                i_add(ns, ((FCtl *)r->mod->fctls.p[i])->name);
        }
        i_add_decls(ns, &r->mod->decls, pub);
        i_add_procs(ns, r->mod, pub);
        break;
    case R_UDT:
        for (i = 0; i < r->udt->members.n; ++i)
            i_add(ns, ((Decl *)r->udt->members.p[i])->name);
        break;
    case R_ENUM:
        for (i = 0; i < r->en->members.n; ++i)
            i_add(ns, ((Decl *)r->en->members.p[i])->name);
        break;
    case R_CONTROL:
        i_add_control(ns, r->ctl, r->comp);
        if (r->mod != NULL)
        {
            i_add_decls(ns, &r->mod->decls, 1);
            i_add_procs(ns, r->mod, 1);
        }
        if (r->array)
        {
            static const char *array[] = {"Index", "Item", "Count", "LBound", "UBound", NULL};
            i_add_list(ns, array);
        }
        break;
    case R_ERR:
        i_add_list(ns, i_ERR_MEMBERS);
        break;
    case R_APP:
        i_add_list(ns, i_APP_MEMBERS);
        break;
    case R_SCREEN:
        i_add_list(ns, i_SCREEN_MEMBERS);
        break;
    case R_CLIPBOARD:
        i_add_list(ns, i_CLIP_MEMBERS);
        break;
    case R_DEBUG:
        i_add_list(ns, i_DEBUG_MEMBERS);
        break;
    case R_COLL:
    case R_CONTROLS:
        i_add_list(ns, i_COLL_MEMBERS);
        break;
    case R_DLG:
        i_add_list(ns, i_DLG_MEMBERS);
        break;
    case R_LIB:
    {
        int k, item = i_lib_member(r->lib, "Item");
        const char *element = item >= 0 ? i_LIB[item].gives : NULL;
        for (k = 0; i_LIB[k].cls != NULL; ++k)
            if (i_lib_has(r->lib, i_LIB[k].cls) || (element != NULL && i_lib_has(element, i_LIB[k].cls)))
                i_add(ns, ar_strndup(ns->nb, i_LIB[k].text, strcspn(i_LIB[k].text, "( ")));
        break;
    }
    default:
        break;
    }
}

/*---------------------------------------------------------------------------*/

static void i_add_local(void *data, Stmt *s)
{
    Names *ns = data;
    int i;
    if (s->kind == ST_DIM || s->kind == ST_CONST)
    {
        for (i = 0; i < s->decls.n; ++i)
            i_add(ns, ((Decl *)s->decls.p[i])->name);
    }
}

/*---------------------------------------------------------------------------*/

/* Every name the place sees */
static void i_add_all(Names *ns, Place *pl)
{
    int i;
    if (pl->proc != NULL)
    {
        for (i = 0; i < pl->proc->params.n; ++i)
            i_add(ns, ((Param *)pl->proc->params.p[i])->name);
        i_walk(&pl->proc->body, i_add_local, ns);
    }

    /* The module's own; a form's controls and Me */
    i_add_decls(ns, &pl->mod->decls, 0);
    i_add_procs(ns, pl->mod, 0);
    i_add_enums(ns, pl->mod, 0, 1);
    for (i = 0; i < pl->mod->types.n; ++i)
        i_add(ns, ((Udt *)pl->mod->types.p[i])->name);
    if (pl->mod->is_class)
        i_add(ns, "Me");
    if (pl->mod->uc)
        i_add(ns, "UserControl");
    if (pl->mod->is_form && pl->proc != NULL)
        i_add_own(ns, pl->mod);             /* (the form's own, without Me) */
    for (i = 0; pl->mod->is_form && i < pl->mod->fctls.n; ++i)
        i_add(ns, ((FCtl *)pl->mod->fctls.p[i])->name);

    /* The program's modules, classes, forms and what standard modules make public */
    for (i = 0; i < pl->nb->modules.n; ++i)
    {
        Module *mod = pl->nb->modules.p[i];
        int k;
        i_add(ns, mod->name);
        for (k = 0; k < mod->types.n; ++k)
        {
            Udt *u = mod->types.p[k];
            if (!u->is_private)
                i_add(ns, u->name);
        }
        if (mod->is_class || mod == pl->mod)
            continue;
        i_add_decls(ns, &mod->decls, 1);
        i_add_procs(ns, mod, 1);
        i_add_enums(ns, mod, 1, 1);
    }

    for (i = KW_AND; i < KW_LAST; ++i)
        i_add(ns, gx_kwname(i));
    i_add_list(ns, i_WORDS);
    gx_builtin_names(i_add, ns);
}

/*---------------------------------------------------------------------------*/

const char *nbasic_complete(NBasic *nb, const char *pathname, uint32_t line, const char *before)
{
    Place pl;
    Names ns;
    const char *chain[16];
    int len = (int)strlen(before), word = 0, with = 0, n, i;
    Buf out = {NULL, 0, 0};
    char *text;
    i_parse_all(nb);
    if (!i_place(nb, pathname, line, &pl))
        return NULL;

    /* Not in a comment or a string: count the quotes before the caret */
    {
        int quotes = 0;
        for (i = 0; i < len; ++i)
        {
            if (before[i] == '"')
                quotes++;
            else if (before[i] == '\'' && quotes % 2 == 0)
                return NULL;
        }
        if (quotes % 2 == 1)
            return NULL;
    }

    memset(&ns, 0, sizeof(ns));
    ns.nb = nb;
    n = i_chain(nb, before, len, chain, 16, &with, &word);
    ns.prefix = ar_strndup(nb, before + word, (size_t)(len - word));
    if (n > 0 || with)
    {
        Ref r = i_resolve(&pl, chain, n, with);
        i_add_members(&ns, &pl, &r);
    }
    else
    {
        i_add_all(&ns, &pl);
    }

    if (ns.v.n == 0)
        return NULL;
    qsort(ns.v.p, (size_t)ns.v.n, sizeof(void *), i_icmp);
    for (i = 0; i < ns.v.n; ++i)
    {
        if (i > 0)
            buf_add(&out, "\n");
        buf_add(&out, ns.v.p[i]);
    }
    text = ar_strndup(nb, out.p, out.len);
    buf_free(&out);
    return text;
}

/*---------------------------------------------------------------------------*/

int nbasic_definition(NBasic *nb, const char *pathname, uint32_t line, const char *before, const char **defpath, uint32_t *defline, uint32_t *defcol)
{
    Place pl;
    Loc loc;
    const char *chain[16];
    int len = (int)strlen(before), word = 0, with = 0, n;
    const char *name;
    i_parse_all(nb);
    if (!i_place(nb, pathname, line, &pl))
        return 0;
    n = i_chain(nb, before, len, chain, 16, &with, &word);
    if (word == len)
        return 0;
    name = ar_strndup(nb, before + word, (size_t)(len - word));
    memset(&loc, 0, sizeof(loc));
    if (n > 0 || with)
    {
        Ref r = i_resolve(&pl, chain, n, with);
        i_member(&pl, &r, name, &loc);
    }
    else
    {
        i_name(&pl, name, &loc);
    }
    if (loc.path == NULL || loc.line <= 0)
        return 0;
    *defpath = loc.path;
    *defline = (uint32_t)loc.line;
    *defcol = (uint32_t)(loc.col > 0 ? loc.col : 1);
    return 1;
}

/*---------------------------------------------------------------------------*/

/* By GXE number (the descriptors' NC_EV_) */
uint32_t nbasic_form_events(uint32_t kind)
{
    const NComp *comp = ncomp_of_kind(kind);
    return comp != NULL ? ncomp_events(comp) : 0;
}

/*---------------------------------------------------------------------------*/
/* (A12) Signature help: the routine whose call the caret is in, and which of its arguments */

/* The built-ins' (builtin.c's i_BUILTINS) and the objects' methods, as VB6's help writes them: [] an optional one */
static const char *const i_SIGNATURES[] = {
    "Len(Expression) As Long",
    "Left(String As String, Length As Long) As String",
    "Right(String As String, Length As Long) As String",
    "Mid(String As String, Start As Long, [Length As Long]) As String",
    "InStr([Start As Long], String1 As String, String2 As String, [Compare As VbCompareMethod]) As Long",
    "InStrRev(StringCheck As String, StringMatch As String, [Start As Long = -1], [Compare As VbCompareMethod]) As Long",
    "UCase(String As String) As String",
    "LCase(String As String) As String",
    "Trim(String As String) As String",
    "LTrim(String As String) As String",
    "RTrim(String As String) As String",
    "Space(Number As Long) As String",
    "String(Number As Long, Character) As String",
    "Chr(CharCode As Long) As String",
    "ChrW(CharCode As Long) As String",
    "Asc(String As String) As Integer",
    "AscW(String As String) As Integer",
    "Replace(Expression As String, Find As String, Replace As String, [Start As Long = 1], [Count As Long = -1], "
    "[Compare As VbCompareMethod]) As String",
    "StrReverse(Expression As String) As String",
    "StrComp(String1 As String, String2 As String, [Compare As VbCompareMethod]) As Integer",
    "Hex(Number) As String",
    "Oct(Number) As String",
    "Str(Number) As String",
    "Val(String As String) As Double",
    "CStr(Expression) As String",
    "CInt(Expression) As Integer",
    "CLng(Expression) As Long",
    "CLngLng(Expression) As LongLong",
    "CByte(Expression) As Byte",
    "CSng(Expression) As Single",
    "CDbl(Expression) As Double",
    "CBool(Expression) As Boolean",
    "Abs(Number)",
    "Sgn(Number) As Integer",
    "Int(Number)",
    "Fix(Number)",
    "Sqr(Number As Double) As Double",
    "Sin(Number As Double) As Double",
    "Cos(Number As Double) As Double",
    "Tan(Number As Double) As Double",
    "Atn(Number As Double) As Double",
    "Exp(Number As Double) As Double",
    "Log(Number As Double) As Double",
    "Round(Number, [NumDigitsAfterDecimal As Long])",
    "Rnd([Number As Single]) As Single",
    "Timer() As Single",
    "LBound(ArrayName, [Dimension As Long = 1]) As Long",
    "UBound(ArrayName, [Dimension As Long = 1]) As Long",
    "Split(Expression As String, [Delimiter As String = \" \"], [Limit As Long = -1], [Compare As VbCompareMethod]) "
    "As String()",
    "Join(SourceArray, [Delimiter As String = \" \"]) As String",
    "IIf(Expression As Boolean, TruePart, FalsePart)",
    "Command() As String",
    "Environ(Expression) As String",
    "LoadResString(Id As Long) As String",
    "DoEvents() As Integer",
    "Now() As Date",
    "Date() As Date",
    "Time() As Date",
    "Year(Date) As Integer",
    "Month(Date) As Integer",
    "Day(Date) As Integer",
    "Hour(Time) As Integer",
    "Minute(Time) As Integer",
    "Second(Time) As Integer",
    "Weekday(Date, [FirstDayOfWeek As VbDayOfWeek = vbSunday]) As Integer",
    "DateSerial(Year As Integer, Month As Integer, Day As Integer) As Date",
    "TimeSerial(Hour As Integer, Minute As Integer, Second As Integer) As Date",
    "DateValue(Date As String) As Date",
    "TimeValue(Time As String) As Date",
    "DateAdd(Interval As String, Number As Double, Date) As Date",
    "DateDiff(Interval As String, Date1, Date2, [FirstDayOfWeek As VbDayOfWeek = vbSunday], "
    "[FirstWeekOfYear As VbFirstWeekOfYear = vbFirstJan1]) As Long",
    "DatePart(Interval As String, Date, [FirstDayOfWeek As VbDayOfWeek = vbSunday], "
    "[FirstWeekOfYear As VbFirstWeekOfYear = vbFirstJan1]) As Integer",
    "MonthName(Month As Long, [Abbreviate As Boolean = False]) As String",
    "WeekdayName(Weekday As Long, [Abbreviate As Boolean = False], [FirstDayOfWeek As VbDayOfWeek]) As String",
    "IsDate(Expression) As Boolean",
    "CDate(Expression) As Date",
    "Format(Expression, [Format As String], [FirstDayOfWeek As VbDayOfWeek = vbSunday], "
    "[FirstWeekOfYear As VbFirstWeekOfYear = vbFirstJan1]) As String",
    "IsNumeric(Expression) As Boolean",
    "Error([ErrorNumber As Long]) As String",
    "FreeFile([RangeNumber As Integer]) As Integer",
    "EOF(FileNumber As Integer) As Boolean",
    "LOF(FileNumber As Integer) As Long",
    "Loc(FileNumber As Integer) As Long",
    "Seek(FileNumber As Integer) As Long",
    "Input(Number As Long, FileNumber As Integer) As String",
    "FileLen(PathName As String) As Long",
    "FileDateTime(PathName As String) As Date",
    "CurDir([Drive As String]) As String",
    "Dir([PathName As String], [Attributes As VbFileAttribute = vbNormal]) As String",
    "Kill(PathName As String)",
    "MkDir(Path As String)",
    "RmDir(Path As String)",
    "ChDir(Path As String)",
    "FileCopy(Source As String, Destination As String)",
    "Reset()",
    "IsEmpty(Expression) As Boolean",
    "IsNull(Expression) As Boolean",
    "IsArray(VarName) As Boolean",
    "IsMissing(ArgName) As Boolean",
    "IsObject(Identifier) As Boolean",
    "VarType(VarName) As VbVarType",
    "TypeName(VarName) As String",
    "CVar(Expression) As Variant",
    "CCur(Expression) As Currency",
    "Array([ArgList]) As Variant",
    "MsgBox(Prompt, [Buttons As VbMsgBoxStyle = vbOKOnly], [Title], [HelpFile], [Context]) As VbMsgBoxResult",
    "InputBox(Prompt, [Title], [Default], [XPos], [YPos], [HelpFile], [Context]) As String",
    "RGB(Red As Integer, Green As Integer, Blue As Integer) As Long",
    "QBColor(Color As Integer) As Long",
    "LoadPicture([FileName]) As IPictureDisp",
    "Load(Object)",
    "Unload(Object)",
    "Choose(Index As Single, Choice1, [Choice2, ...])",
    "Switch(Expr1, Value1, [Expr2, Value2, ...])",
    "FormatNumber(Expression, [NumDigitsAfterDecimal As Long = -1], [IncludeLeadingDigit As VbTriState], "
    "[UseParensForNegativeNumbers As VbTriState], [GroupDigits As VbTriState]) As String",
    "FormatCurrency(Expression, [NumDigitsAfterDecimal As Long = -1], [IncludeLeadingDigit As VbTriState], "
    "[UseParensForNegativeNumbers As VbTriState], [GroupDigits As VbTriState]) As String",
    "FormatPercent(Expression, [NumDigitsAfterDecimal As Long = -1], [IncludeLeadingDigit As VbTriState], "
    "[UseParensForNegativeNumbers As VbTriState], [GroupDigits As VbTriState]) As String",
    "FormatDateTime(Date, [NamedFormat As VbDateTimeFormat = vbGeneralDate]) As String",
    "StrConv(String As String, Conversion As VbStrConv, [LocaleID As Long]) As String",
    "Shell(PathName As String, [WindowStyle As VbAppWinStyle = vbMinimizedFocus]) As Double",
    "Beep()",
    "VarPtr(Var) As LongPtr",
    "ObjPtr(Object) As LongPtr",
    "StrPtr(String As String) As LongPtr",
    "LenB(Expression) As Long",
    "CDec(Expression) As Variant",
    "CVErr(ErrorNumber As Long) As Variant",
    "IsError(Expression) As Boolean",
    "Filter(SourceArray, Match As String, [Include As Boolean = True], [Compare As VbCompareMethod]) As String()",
    "Partition(Number, Start, Stop, Interval) As Variant",
    "CallByName(Object As Object, ProcName As String, CallType As VbCallType, [Args, ...]) As Variant",
    "LeftB(String As String, Length As Long) As String",
    "RightB(String As String, Length As Long) As String",
    "MidB(String As String, Start As Long, [Length As Long]) As String",
    "AscB(String As String) As Integer",
    "ChrB(CharCode As Byte) As String",
    "InStrB([Start As Long], String1 As String, String2 As String, [Compare As VbCompareMethod]) As Long",
    "GetAttr(PathName As String) As VbFileAttribute",
    "SetAttr(PathName As String, Attributes As VbFileAttribute)",
    "ChDrive(Drive As String)",
    "Erl() As Long",
    "SendKeys(String As String, [Wait As Boolean = False])",
    "AppActivate(Title, [Wait As Boolean = False])",
    "SavePicture(Picture As IPictureDisp, FileName As String)",
    "LoadResPicture(Id, ResType As Integer) As IPictureDisp",
    "LoadResData(Id, Type) As Variant",
    "GetSetting(AppName As String, Section As String, Key As String, [Default As String]) As String",
    "SaveSetting(AppName As String, Section As String, Key As String, Setting As String)",
    "DeleteSetting(AppName As String, [Section As String], [Key As String])",
    "GetAllSettings(AppName As String, Section As String) As Variant",
    "Pmt(Rate As Double, NPer As Double, PV As Double, [FV As Double = 0], [Due As Integer = 0]) As Double",
    "FV(Rate As Double, NPer As Double, Pmt As Double, [PV As Double = 0], [Due As Integer = 0]) As Double",
    "PV(Rate As Double, NPer As Double, Pmt As Double, [FV As Double = 0], [Due As Integer = 0]) As Double",
    "NPer(Rate As Double, Pmt As Double, PV As Double, [FV As Double = 0], [Due As Integer = 0]) As Double",
    "IPmt(Rate As Double, Per As Double, NPer As Double, PV As Double, [FV As Double = 0], [Due As Integer = 0]) As Double",
    "PPmt(Rate As Double, Per As Double, NPer As Double, PV As Double, [FV As Double = 0], [Due As Integer = 0]) As Double",
    "Rate(NPer As Double, Pmt As Double, PV As Double, [FV As Double = 0], [Due As Integer = 0], [Guess As Double = 0.1]) As Double",
    "NPV(Rate As Double, ValueArray() As Double) As Double",
    "IRR(ValueArray() As Double, [Guess As Double = 0.1]) As Double",
    "MIRR(ValueArray() As Double, FinanceRate As Double, ReinvestRate As Double) As Double",
    "SLN(Cost As Double, Salvage As Double, Life As Double) As Double",
    "SYD(Cost As Double, Salvage As Double, Life As Double, Period As Double) As Double",
    "DDB(Cost As Double, Salvage As Double, Life As Double, Period As Double, [Factor As Double = 2]) As Double",
    NULL};

static const char *const i_ERR_SIGNATURES[] = {
    "Raise(Number As Long, [Source], [Description], [HelpFile], [HelpContext])", "Clear()", NULL};
static const char *const i_COLL_SIGNATURES[] = {
    "Add(Item, [Key], [Before], [After])", "Item(Index) As Variant", "Remove(Index)", "Count() As Long", NULL};
static const char *const i_CONTROLS_SIGNATURES[] = {
    "Add(ProgID As String, Name As String, [Container]) As Object", "Item(Index) As Object", "Remove(Index)", "Count() As Long", NULL};
static const char *const i_DEBUG_SIGNATURES[] = {"Print [OutputList]", NULL};

/* The first n characters of a and b the same, case aside */
static int i_eqn(const char *a, const char *b, size_t n)
{
    for (; n > 0; --n, ++a, ++b)
    {
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a, y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
    }
    return 1;
}

/* The row of list for name (its text up to '(' or ' '), or NULL */
static const char *i_signature_of(const char *const *list, const char *name)
{
    size_t n = strlen(name);
    for (; *list != NULL; ++list)
    {
        const char *s = *list;
        size_t k = strcspn(s, "( ");
        if (k == n && i_eqn(s, name, n))
            return s;
    }
    return NULL;
}

/* A Ty as As writes it */
static void i_ty_text(Buf *b, const Ty *ty)
{
    static const char *const NAMES[] = {"", "Byte", "Integer", "Long", "LongLong", "Single", "Double", "Currency",
                                        "Date", "String", "Boolean", "Variant", "Object"};
    if (ty->k == TY_UDT)
        buf_add(b, ty->tname != NULL ? ty->tname : "?");
    else if (ty->k == TY_OBJECT && ty->cls != NULL)
        buf_add(b, ty->cls->name);
    else if (ty->ptr)
        buf_add(b, "LongPtr");
    else if (ty->any)
        buf_add(b, "Any");
    else if (ty->k < sizeof(NAMES) / sizeof(NAMES[0]))
        buf_add(b, NAMES[ty->k]);
    if (ty->k == TY_STRING && ty->fixlen > 0)
        buf_printf(b, " * %d", (int)ty->fixlen);
}

/* A procedure of the program as its declaration says it: Name(ByVal a As Long, Optional b As String) As Boolean */
static char *i_proc_text(NBasic *nb, const Proc *p)
{
    Buf b = {NULL, 0, 0};
    char *text;
    int i;
    buf_add(&b, p->name);
    buf_add(&b, "(");
    for (i = 0; i < p->params.n; ++i)
    {
        const Param *pm = p->params.p[i];
        if (i > 0)
            buf_add(&b, ", ");
        if (pm->optional)
            buf_add(&b, "Optional ");
        if (pm->paramarray)
            buf_add(&b, "ParamArray ");
        else if (pm->byval)
            buf_add(&b, "ByVal ");
        buf_add(&b, pm->name);
        if (pm->ty.arr)
            buf_add(&b, "()");
        if (pm->ty.k != TY_NONE)
        {
            buf_add(&b, " As ");
            i_ty_text(&b, &pm->ty);
        }
    }
    buf_add(&b, ")");
    if (p->is_func && p->ret.k != TY_NONE)
    {
        buf_add(&b, " As ");
        i_ty_text(&b, &p->ret);
        if (p->ret.arr)
            buf_add(&b, "()");
    }
    text = ar_strndup(nb, b.p, b.len);
    buf_free(&b);
    return text;
}

const char *nbasic_signature(NBasic *nb, const char *pathname, uint32_t line, const char *before, uint32_t *active)
{
    Place pl;
    const char *chain[16];
    int len = (int)strlen(before), start = 0, open[64], commas[64], depth = 0, word = 0, with = 0, n, i, end;
    int stmt_commas = 0, instr = 0;
    const char *name, *sig = NULL;
    Proc *p = NULL;
    i_parse_all(nb);
    if (!i_place(nb, pathname, line, &pl))
        return NULL;
    /* the statement the caret is in (after the last ':'), its open parentheses and the commas in each */
    for (i = 0; i < len; ++i)
    {
        char c = before[i];
        if (c == '"')
            instr = !instr;
        else if (instr)
            continue;
        else if (c == '\'')
            return NULL;                    /* a comment */
        else if (c == ':' && depth == 0)
            start = i + 1, stmt_commas = 0;
        else if (c == '(' && depth < 64)
            open[depth] = i, commas[depth++] = 0;
        else if (c == ')' && depth > 0)
            depth--;
        else if (c == ',')
        {
            if (depth > 0)
                commas[depth - 1]++;
            else
                stmt_commas++;
        }
    }
    if (depth > 0)
    {
        end = open[depth - 1];
        while (end > start && before[end - 1] == ' ')
            end--;
        *active = (uint32_t)commas[depth - 1];
    }
    else
    {
        /* a Sub called without parentheses: [Call] Name args, ... */
        i = start;
        while (i < len && before[i] == ' ')
            i++;
        if (len - i > 5 && i_eqn(before + i, "Call ", 5))
            i += 5;
        while (i < len && (i_is_ident(before[i]) || before[i] == '.'))
            i++;
        if (i >= len || before[i] != ' ')
            return NULL;
        end = i;
        *active = (uint32_t)stmt_commas;
    }
    n = i_chain(nb, before, end, chain, 16, &with, &word);
    if (word == end)
        return NULL;
    name = ar_strndup(nb, before + word, (size_t)(end - word));
    if (n > 0 || with)
    {
        Ref r = i_resolve(&pl, chain, n, with);
        if (r.kind == R_MODULE || r.kind == R_OBJECT || (r.kind == R_CONTROL && r.mod != NULL))
            p = i_mod_proc(r.mod, name, r.mod != pl.mod);
        else if (r.kind == R_ERR)
            sig = i_signature_of(i_ERR_SIGNATURES, name);
        else if (r.kind == R_COLL)
            sig = i_signature_of(i_COLL_SIGNATURES, name);
        else if (r.kind == R_CONTROLS)
            sig = i_signature_of(i_CONTROLS_SIGNATURES, name);
        else if (r.kind == R_LIB)
        {
            int k = i_lib_member(r.lib, name), item = i_lib_member(r.lib, "Item");
            if (k < 0 && item >= 0 && i_LIB[item].gives != NULL)
                k = i_lib_member(i_LIB[item].gives, name);
            sig = k >= 0 && strchr(i_LIB[k].text, '(') != NULL ? i_LIB[k].text : NULL;
        }
        else if (r.kind == R_DEBUG)
            sig = i_signature_of(i_DEBUG_SIGNATURES, name);
    }
    else
    {
        p = i_mod_proc(pl.mod, name, 0);
        for (i = 0; p == NULL && i < nb->modules.n; ++i)
        {
            Module *mod = nb->modules.p[i];
            if (!mod->is_class && mod != pl.mod)
                p = i_mod_proc(mod, name, 1);
        }
        if (p == NULL)
            sig = i_signature_of(i_SIGNATURES, name);
    }
    if (p != NULL)
        return i_proc_text(nb, p);
    return sig;
}
