unit dynlibs;

{ gxPascal's RTL: Free Pascal's dynlibs unit -- a shared library loaded while the program runs: LoadLibrary
  (SafeLoadLibrary the same), GetProcedureAddress (GetProcAddress) by name or (Windows) by ordinal,
  UnloadLibrary (FreeLibrary), GetLoadErrorStr. nprt's np_dl_*: Windows's LoadLibraryW (the UTF-8 name as UTF-16),
  dlopen on Linux, BSD and GemX. The web page and the Atari load none: LoadLibrary gives NilHandle there.
  Written from Free Pascal's documentation. }

{$MODE OBJFPC}

interface

type
  TLibHandle = PtrInt;
  HModule = TLibHandle;
  TOrdinalEntry = PtrUInt;

const
  NilHandle = TLibHandle(0);
{$IFDEF WINDOWS}
  SharedSuffix = 'dll';
{$ELSE}
  SharedSuffix = 'so';
{$ENDIF}

{ (UnicodeString is AnsiString here, UTF-8: one function takes both) }
function SafeLoadLibrary(const Name: AnsiString): TLibHandle;
function LoadLibrary(const Name: AnsiString): TLibHandle;
function GetProcedureAddress(Lib: TLibHandle; const ProcName: AnsiString): Pointer; overload;
function GetProcedureAddress(Lib: TLibHandle; Ordinal: TOrdinalEntry): Pointer; overload;
function UnloadLibrary(Lib: TLibHandle): Boolean;
function GetLoadErrorStr: string;
function FreeLibrary(Lib: TLibHandle): Boolean;
function GetProcAddress(Lib: TLibHandle; const ProcName: AnsiString): Pointer;

implementation

function np_dl_open(const Name: AnsiString): Pointer; external;
function np_dl_sym(Lib: Pointer; const Name: AnsiString): Pointer; external;
function np_dl_ordinal(Lib: Pointer; Ordinal: PtrUInt): Pointer; external;
function np_dl_close(Lib: Pointer): LongInt; external;
function np_dl_error: AnsiString; external;

function LoadLibrary(const Name: AnsiString): TLibHandle;
begin
  Result := TLibHandle(np_dl_open(Name));
end;

function SafeLoadLibrary(const Name: AnsiString): TLibHandle;
begin
  Result := LoadLibrary(Name);
end;

function GetProcedureAddress(Lib: TLibHandle; const ProcName: AnsiString): Pointer;
begin
  Result := np_dl_sym(Pointer(Lib), ProcName);
end;

function GetProcedureAddress(Lib: TLibHandle; Ordinal: TOrdinalEntry): Pointer;
begin
  Result := np_dl_ordinal(Pointer(Lib), Ordinal);
end;

function UnloadLibrary(Lib: TLibHandle): Boolean;
begin
  Result := np_dl_close(Pointer(Lib)) <> 0;
end;

function GetLoadErrorStr: string;
begin
  Result := np_dl_error;
end;

function FreeLibrary(Lib: TLibHandle): Boolean;
begin
  Result := UnloadLibrary(Lib);
end;

function GetProcAddress(Lib: TLibHandle; const ProcName: AnsiString): Pointer;
begin
  Result := GetProcedureAddress(Lib, ProcName);
end;

end.
