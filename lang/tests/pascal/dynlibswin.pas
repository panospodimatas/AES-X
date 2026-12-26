program dynlibswin;
// not: linux freebsd netbsd gemx web tos

{ dynlibs and ctypes on Windows: a library loaded while running, a function called through its address, a library
  that is not there, by ordinal; C's type sizes on win64 (long is 32 bits) }

uses
  SysUtils, dynlibs, ctypes;

type
  TStrLen = function(S: PAnsiChar): cint; stdcall;

var
  H: TLibHandle;
  F: TStrLen;
  P: Pointer;

begin
  H := LoadLibrary('kernel32.dll');
  WriteLn('loaded ', H <> NilHandle, ' suffix ', SharedSuffix);
  P := GetProcedureAddress(H, 'lstrlenA');
  WriteLn('found ', P <> nil);
  F := TStrLen(P);
  WriteLn('lstrlenA ', F('hello'));
  WriteLn('missing proc ', GetProcedureAddress(H, 'NoSuchFunction123') = nil);
  WriteLn('by name again ', GetProcAddress(H, 'lstrlenA') = P);
  WriteLn('unloaded ', UnloadLibrary(H));
  H := LoadLibrary(UnicodeString('kernel32.dll'));
  WriteLn('unicode name ', H <> NilHandle, ' ', FreeLibrary(H));
  H := SafeLoadLibrary('no_such_library_123.dll');
  WriteLn('missing lib ', H = NilHandle, ' error said ', GetLoadErrorStr <> '');
  WriteLn('nil handle proc ', GetProcedureAddress(NilHandle, 'x') = nil, ' unload ', UnloadLibrary(NilHandle));
  WriteLn('sizes char ', SizeOf(cchar), ' short ', SizeOf(cshort), ' int ', SizeOf(cint), ' long ', SizeOf(clong),
    ' longlong ', SizeOf(clonglong), ' size_t ', SizeOf(csize_t), ' float ', SizeOf(cfloat), ' double ', SizeOf(cdouble));
end.
