program pipes1;
// not: web tos (a page and the Atari have no pipes)

{ Pipes within one program: CreatePipeHandles and CreatePipeStreams, writing, NumBytesAvailable, reading back,
  a forward "seek" (bytes read and dropped), the seeks a pipe refuses, the end once the writing end is closed,
  THandleStream over a pipe's handles }

uses
  SysUtils, Classes, Pipes;

procedure Try1(const What: string; S: TStream; Kind: Integer);
var
  B: Byte;
  V: Int64;
begin
  B := 0;
  V := 0;
  try
    case Kind of
      0: V := S.Seek(0, soBeginning);
      1: V := S.Seek(0, soEnd);
      2: V := S.Size;
      3: V := S.Position;
      4: V := S.Write(B, 1);
      5: V := S.Read(B, 1);
      6: V := S.Seek(-1, soCurrent);
    end;
    WriteLn(What, ' = ', V);
  except
    on E: Exception do
      WriteLn(What, ': ', E.ClassName, ': ', E.Message);
  end;
end;

var
  InP: TInputPipeStream;
  OutP: TOutputPipeStream;
  R, W: THandle;
  S: string;
  N: Integer;
  HS: THandleStream;
begin
  InP := nil;
  OutP := nil;
  CreatePipeStreams(InP, OutP);
  WriteLn('streams ', Assigned(InP), ' ', Assigned(OutP), ' handles differ ', InP.Handle <> OutP.Handle);
  WriteLn('available at first ', InP.NumBytesAvailable);

  S := 'hello pipe';
  N := OutP.Write(S[1], Length(S));
  WriteLn('written ', N, ' available ', InP.NumBytesAvailable);

  SetLength(S, 3);
  N := InP.Read(S[1], 3);
  WriteLn('read ', N, ' "', S, '" position ', InP.Position, ' available ', InP.NumBytesAvailable);

  WriteLn('seek +2 from current = ', InP.Seek(2, soCurrent), ' available ', InP.NumBytesAvailable);
  WriteLn('seek to 6 = ', InP.Seek(6, soBeginning), ' available ', InP.NumBytesAvailable);
  WriteLn('seek to 6 again = ', InP.Seek(6, soBeginning));

  SetLength(S, 20);
  N := InP.Read(S[1], 20);
  SetLength(S, N);
  WriteLn('read ', N, ' "', S, '" position ', InP.Position);

  Try1('input seek to 0', InP, 0);
  Try1('input seek from end', InP, 1);
  Try1('input seek back', InP, 6);
  Try1('input size', InP, 2);
  Try1('input write', InP, 4);
  Try1('output seek', OutP, 0);
  Try1('output position', OutP, 3);
  Try1('output read', OutP, 5);

  { the end: what is left, then 0 }
  S := 'xyz';
  OutP.WriteBuffer(S[1], 3);
  OutP.Free;
  SetLength(S, 10);
  N := InP.Read(S[1], 10);
  WriteLn('after close: read ', N, ' "', Copy(S, 1, N), '"');
  N := InP.Read(S[1], 10);
  WriteLn('after close: read ', N, ' available ', InP.NumBytesAvailable);
  InP.Free;

  { the handles themselves }
  R := 0;
  W := 0;
  WriteLn('createpipehandles ', CreatePipeHandles(R, W, 4096));
  HS := THandleStream.Create(W);
  S := 'by handle';
  WriteLn('handle write ', HS.Write(S[1], Length(S)), ' handle ', HS.Handle = W);
  HS.Free;
  InP := TInputPipeStream.Create(R);
  WriteLn('available ', InP.NumBytesAvailable);
  SetLength(S, 9);
  InP.ReadBuffer(S[1], 9);
  WriteLn('read "', S, '"');
  FileClose(W);
  try
    InP.ReadBuffer(S[1], 1);
  except
    on E: Exception do
      WriteLn('readbuffer at the end: ', E.ClassName, ': ', E.Message);
  end;
  InP.Free;
end.
