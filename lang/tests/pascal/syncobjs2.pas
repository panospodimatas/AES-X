program syncobjs2;
// not: web (a page has no threads)
{ SyncObjs' newer classes, TThread.Synchronize, Queue and ForceQueue with references }
uses SysUtils, Classes, SyncObjs;
type
  TNode = class V: Integer; end;
var
  Log: string; Main: TThreadID; T, T2: TThread; N, I: Integer; L: TLightweightEvent; Sem: TLightweightSemaphore; CD: TCountdownEvent; RW: IReadWriteSync; RWO: TMREWSync;
  S: TSpinLock; M: TMutex; A, B, C: TNode; D: Double; K: Int64; Ok: Boolean; CS: TCriticalSection; CV: TConditionVariableCS; Ready: Boolean; MR: TLightweightMREW;

function Go(const P: TProc): TThread;
begin
  Result := TThread.CreateAnonymousThread(P); Result.FreeOnTerminate := False; Result.Start;
end;
procedure Join(var T: TThread);
begin
  T.WaitFor; FreeAndNil(T);
end;
begin
  Main := GetCurrentThreadId; N := 0;
  T := Go(procedure begin
      TThread.Synchronize(nil, procedure begin N := N + Ord(GetCurrentThreadId = Main); end);
      try TThread.Synchronize(nil, procedure begin raise EConvertError.Create('from main'); end); except on E: Exception do Log := E.ClassName + ' ' + E.Message; end;
      TThread.Queue(nil, procedure begin N := N + 10 * Ord(GetCurrentThreadId = Main); end);
    end);
  Join(T); CheckSynchronize; WriteLn(N, ' ', Log);
  N := 0; TThread.Queue(nil, procedure begin Inc(N); end); Write(N, ' ');
  TThread.ForceQueue(nil, procedure begin Inc(N); end); Write(N, ' '); CheckSynchronize; WriteLn(N);
  TThread.ForceQueue(nil, procedure begin Inc(N); end, 30); Write(CheckSynchronize, ' '); for I := 1 to 100 do if CheckSynchronize(20) then Break; WriteLn(N);
  WriteLn(TThread.Current = nil, ' ', TThread.ProcessorCount >= 1);
  L := TLightweightEvent.Create; WriteLn(Ord(L.WaitFor(10)));
  T := Go(procedure begin Sleep(20); L.SetEvent; end); WriteLn(Ord(L.WaitFor(5000)), ' ', L.IsSet); Join(T); L.Free;
  Sem := TLightweightSemaphore.Create(2, 3); Sem.Acquire; Sem.Acquire; Write(Ord(Sem.WaitFor(5)), ' ', Sem.Release(3), ' ', Sem.CurrentCount, ' ');
  try Sem.Release; except on E: Exception do WriteLn(E.ClassName); end; Sem.Free;
  CD := TCountdownEvent.Create(3); T := Go(procedure begin CD.Signal; CD.Signal(2); end); WriteLn(Ord(CD.WaitFor(5000)), ' ', CD.IsSet, ' ', CD.TryAddCount); Join(T); CD.Free;
  RWO := TMREWSync.Create; RW := RWO; N := 0;
  T := Go(procedure var I: Integer; begin for I := 1 to 3000 do begin RW.BeginWrite; N := N + 1; N := N + 1; RW.EndWrite; end; end);
  T2 := Go(procedure var I: Integer; begin for I := 1 to 3000 do begin RW.BeginRead; RW.BeginWrite; N := N + 1; N := N + 1; RW.EndWrite; RW.EndRead; end; end);
  Ok := True; for I := 1 to 3000 do begin RW.BeginRead; RW.BeginRead; if Odd(N) then Ok := False; RW.EndRead; RW.EndRead; end;
  Join(T); Join(T2); WriteLn(Ok, ' ', N, ' ', RWO.RevisionLevel); RW.BeginRead; WriteLn(RW.BeginWrite); RW.EndWrite; RW.EndRead;
  S := TSpinLock.Create(True); N := 0;
  T := Go(procedure var I: Integer; begin for I := 1 to 20000 do begin S.Enter; N := N + 1; S.Exit; end; end);
  for I := 1 to 20000 do begin S.Enter; N := N + 1; S.Exit; end; Join(T); WriteLn(N, ' ', S.IsLocked);
  S.Enter; T := Go(procedure begin Ok := S.TryEnter(15); end); Join(T); S.Exit; WriteLn(Ok);
  M := TMutex.Create(nil, True, ''); T := Go(procedure begin N := Ord(M.WaitFor(10)); end); Join(T); M.Release; WriteLn(N); M.Free;
  A := TNode.Create; A.V := 1; B := TNode.Create; B.V := 2; C := TInterlocked.CompareExchange<TNode>(A, B, A); WriteLn(C.V, ' ', A.V, ' ', A = B); B := TInterlocked.Exchange<TNode>(A, C); WriteLn(A.V, ' ', B.V); A.Free; B.Free;
  D := 1.5; WriteLn(TInterlocked.Exchange(D, 2.5):0:1, ' ', D:0:1); K := 7; WriteLn(TInterlocked.Read(K));
  N := 5; WriteLn(TInterlocked.BitTestAndSet(N, 1), ' ', N, ' ', TInterlocked.BitTestAndClear(N, 0), ' ', N, ' ', TInterlocked.CompareExchange(N, 9, 6, Ok), ' ', Ok, ' ', N);
  CS := TCriticalSection.Create; CV := TConditionVariableCS.Create; Ready := False;
  T := Go(procedure begin CS.Enter; Ready := True; CV.ReleaseAll; CS.Leave; end);
  CS.Enter; while not Ready do CV.WaitFor(CS, 5000); CS.Leave; WriteLn(Ready); Join(T); CV.Free; CS.Free;
  WriteLn(TSpinWait.SpinUntil(function: Boolean begin Result := False; end, 20));
  MR.BeginRead; MR.EndRead; MR.BeginWrite; MR.EndWrite; WriteLn('end');
end.
