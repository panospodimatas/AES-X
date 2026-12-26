program winbase;
// not: linux freebsd netbsd gemx web tos

{ the Windows unit: files, the registry, threads, events, a child process with a pipe, times, memory, text }

{$mode objfpc}{$H+}{$codepage utf8}
uses Windows, SysUtils;

function Worker(P: Pointer): DWORD; stdcall;
begin
  InterlockedIncrement(PLongInt(P)^);
  Result := 7;
end;

function EnumLang(p: LPSTR; l: LONG_PTR): BOOL; stdcall;
begin
  Inc(PLongInt(l)^);
  Result := True;
end;

var
  h, th, ev: THandle; n, id, code: DWORD; buf: array[0..259] of Char; s, dir, fn: string; fd: WIN32_FIND_DATA;
  k: HKEY; r: LONG; ty, sz: DWORD; cnt: LongInt; si: TStartupInfo; pi: TProcessInformation; st: SYSTEMTIME; ft, ft2: FILETIME;
  rp, wp: THandle; sa: SECURITY_ATTRIBUTES; cmd: string; pf, pc1, pc2: Int64; cs: TRTLCriticalSection; mem: Pointer;
  mbi: MEMORY_BASIC_INFORMATION; info: SYSTEM_INFO; ov: OSVERSIONINFO; wb: array[0..99] of WideChar; msg: PChar;
  li: LARGE_INTEGER; found: Integer; ok: BOOL;
begin
  { files }
  n := GetTempPath(SizeOf(buf), buf); dir := Copy(StrPas(buf), 1, n);
  fn := dir + 'gxwin_x1_' + IntToStr(GetCurrentProcessId) + '.txt';
  h := CreateFile(PChar(fn), GENERIC_READ or GENERIC_WRITE, FILE_SHARE_READ, nil, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  WriteLn('open ', h <> INVALID_HANDLE_VALUE);
  s := 'Hello, Windows'; ok := WriteFile(h, s[1], Length(s), n, nil); WriteLn(ok, ' ', n);
  WriteLn(SetFilePointer(h, 7, nil, FILE_BEGIN));
  FillChar(buf, SizeOf(buf), 0); ok := ReadFile(h, buf, 100, n, nil); WriteLn(ok, ' ', n, ' ', buf);
  WriteLn(GetFileSize(h, nil)); li.QuadPart := 14; WriteLn(li.LowPart);
  CloseHandle(h);
  h := FindFirstFile(PChar(fn), fd);
  WriteLn(h <> INVALID_HANDLE_VALUE, ' ', fd.nFileSizeLow, ' ', dir + fd.cFileName = fn, ' ', fd.dwFileAttributes and FILE_ATTRIBUTE_DIRECTORY);
  WriteLn(FindNextFile(h, fd), ' ', GetLastError = ERROR_NO_MORE_FILES); Windows.FindClose(h);
  WriteLn(CopyFile(PChar(fn), PChar(fn + '2'), True), MoveFileEx(PChar(fn + '2'), PChar(fn), MOVEFILE_REPLACE_EXISTING), Windows.DeleteFile(PChar(fn)), Windows.DeleteFile(PChar(fn)));
  WriteLn(GetLastError);
  n := FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM or FORMAT_MESSAGE_ALLOCATE_BUFFER, nil, ERROR_ACCESS_DENIED, MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), @msg, 0, nil);
  WriteLn(n, ' ', Trim(msg)); LocalFree(HLOCAL(msg));
  { registry }
  r := RegCreateKeyEx(HKEY_CURRENT_USER, 'Software\gxPascalTest', 0, nil, REG_OPTION_VOLATILE, KEY_ALL_ACCESS, nil, k, @n);
  WriteLn(r, ' ', n = REG_CREATED_NEW_KEY);
  s := 'text'; WriteLn(RegSetValueEx(k, 'S', 0, REG_SZ, PByte(PChar(s)), Length(s) + 1)); n := 1234; WriteLn(RegSetValueEx(k, 'N', 0, REG_DWORD, @n, 4));
  sz := SizeOf(buf); WriteLn(RegQueryValueEx(k, 'S', nil, @ty, @buf, @sz), ' ', ty, ' ', sz, ' ', buf);
  sz := 4; n := 0; WriteLn(RegQueryValueEx(k, 'N', nil, @ty, @n, @sz), ' ', ty, ' ', n);
  WriteLn(RegQueryValueEx(k, 'None', nil, @ty, nil, @sz) = ERROR_FILE_NOT_FOUND);
  RegCloseKey(k); WriteLn(RegDeleteKey(HKEY_CURRENT_USER, 'Software\gxPascalTest'));
  { threads and events }
  cnt := 0; th := CreateThread(nil, 0, @Worker, @cnt, 0, id);
  WriteLn(WaitForSingleObject(th, INFINITE) = WAIT_OBJECT_0, GetExitCodeThread(th, code), ' ', code, ' ', cnt); CloseHandle(th);
  ev := CreateEvent(nil, True, False, nil); WriteLn(WaitForSingleObject(ev, 1) = WAIT_TIMEOUT, SetEvent(ev), WaitForSingleObject(ev, 0)); CloseHandle(ev);
  InitializeCriticalSection(cs); EnterCriticalSection(cs); LeaveCriticalSection(cs); Windows.DeleteCriticalSection(cs);
  { a process with its output in a pipe }
  FillChar(sa, SizeOf(sa), 0); sa.nLength := SizeOf(sa); sa.bInheritHandle := True;
  WriteLn(CreatePipe(rp, wp, @sa, 0), SetHandleInformation(rp, HANDLE_FLAG_INHERIT, 0));
  FillChar(si, SizeOf(si), 0); si.cb := SizeOf(si); si.dwFlags := STARTF_USESTDHANDLES or STARTF_USESHOWWINDOW; si.wShowWindow := SW_HIDE;
  si.hStdOutput := wp; si.hStdError := wp; si.hStdInput := GetStdHandle(STD_INPUT_HANDLE);
  cmd := 'cmd.exe /c echo from a child& exit 3'; UniqueString(cmd);
  WriteLn(CreateProcess(nil, PChar(cmd), nil, nil, True, CREATE_NO_WINDOW, nil, nil, si, pi)); CloseHandle(wp);
  FillChar(buf, SizeOf(buf), 0); ReadFile(rp, buf, 200, n, nil); WriteLn(Trim(buf));
  WaitForSingleObject(pi.hProcess, INFINITE); GetExitCodeProcess(pi.hProcess, code); WriteLn(code);
  CloseHandle(pi.hProcess); CloseHandle(pi.hThread); CloseHandle(rp);
  { time }
  FillChar(st, SizeOf(st), 0); st.wYear := 2026; st.wMonth := 12; st.wDay := 26; st.wHour := 10; st.wMinute := 30;
  WriteLn(SystemTimeToFileTime(st, ft), ' ', ft.dwHighDateTime, ' ', ft.dwLowDateTime);
  FillChar(st, SizeOf(st), 0); WriteLn(FileTimeToSystemTime(ft, st), ' ', st.Year, '-', st.wMonth, '-', st.wDay, ' ', st.wDayOfWeek);
  ft2 := ft; Inc(ft2.dwLowDateTime); WriteLn(CompareFileTime(@ft, @ft2));
  WriteLn(QueryPerformanceFrequency(pf), QueryPerformanceCounter(pc1)); Sleep(2); QueryPerformanceCounter(pc2); WriteLn(pc2 > pc1, pf > 0);
  { memory, system }
  mem := VirtualAlloc(nil, 65536, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE); PLongInt(mem)^ := 5;
  WriteLn(VirtualQuery(mem, mbi, SizeOf(mbi)), ' ', mbi.RegionSize, ' ', mbi.Protect = PAGE_READWRITE, VirtualFree(mem, 0, MEM_RELEASE));
  GetSystemInfo(info); WriteLn(info.dwPageSize, ' ', info.dwNumberOfProcessors > 0, ' ', info.wProcessorArchitecture);
  ov.dwOSVersionInfoSize := SizeOf(ov); WriteLn(GetVersionEx(ov), ov.dwMajorVersion >= 6);
  n := MultiByteToWideChar(CP_UTF8, 0, 'γειά', -1, wb, 100); WriteLn(n, ' ', wb[0] = #$3B3, ' ', lstrlenW(wb));
  n := WideCharToMultiByte(CP_UTF8, 0, wb, -1, buf, SizeOf(buf), nil, nil); WriteLn(n);
  WriteLn(CompareString(LOCALE_INVARIANT, NORM_IGNORECASE, 'ABC', -1, 'abc', -1));
  SetEnvironmentVariable('GXWIN', 'yes'); WriteLn(Windows.GetEnvironmentVariable('GXWIN', buf, SizeOf(buf)), buf);

end.
