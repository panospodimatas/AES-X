{ P19: Free Pascal's management operators (Initialize, Finalize, AddRef, Copy), bitpacked
  records and arrays as bits, Pack and Unpack, BitSizeOf, the enumerations' and sets' sizes.
  The expected output is Free Pascal 3.2.2's own. }
program mrlayout;

{$mode objfpc}{$H+}
{$modeswitch advancedrecords}

uses
  SysUtils;

type
  TCounted = record
    Tag: string;
    Hits: Integer;
    class operator Initialize(var aR: TCounted);
    class operator Finalize(var aR: TCounted);
    class operator AddRef(var aR: TCounted);
    class operator Copy(constref aSrc: TCounted; var aDst: TCounted);
  end;
  TCountedArray = array of TCounted;
  PCounted = ^TCounted;

  THolder = class
    R: TCounted;
  end;

  TOuter = record
    A: TCounted;
    N: Integer;
  end;

  { bitpacked: 1 + 3 + 8 + 9 + 2 bits, then a byte-aligned Word }
  TFlags = bitpacked record
    On: Boolean;
    Level: 0..7;
    Code: Byte;
    Big: 0..511;
    Sign: -2..1;
    W: Word;
  end;
  TBits = bitpacked array[0..15] of Boolean;
  TNibbles = bitpacked array[0..5] of 0..15;
  TNine = bitpacked array[0..3] of 0..511;
  TBytes6 = array[0..5] of Byte;

  TColor = (cRed, cGreen, cBlue);
  TSmallSet = set of 0..7;
  TBigSet = set of Byte;

{$PACKENUM 1}
  TColor1 = (c1Red, c1Green);
{$PACKENUM 4}

{$PUSH}
{$PACKSET 1}
  TSet1 = set of 0..7;
  TSet2 = set of 0..15;
  TSet5 = set of 0..39;
{$POP}


class operator TCounted.Initialize(var aR: TCounted);
begin
  aR.Tag := 'new';
  aR.Hits := 0;
  WriteLn('  Initialize');
end;

class operator TCounted.Finalize(var aR: TCounted);
begin
  WriteLn('  Finalize ', aR.Tag, ' ', aR.Hits);
end;

class operator TCounted.AddRef(var aR: TCounted);
begin
  Inc(aR.Hits, 100);
  WriteLn('  AddRef ', aR.Tag);
end;

class operator TCounted.Copy(constref aSrc: TCounted; var aDst: TCounted);
begin
  aDst.Tag := aSrc.Tag + '*';
  aDst.Hits := aSrc.Hits + 1;
  WriteLn('  Copy ', aSrc.Tag, ' -> ', aDst.Tag);
end;

var
  G: TCounted;

procedure ByValue(R: TCounted);
begin
  WriteLn(' by value: ', R.Tag, ' ', R.Hits);
end;

procedure ByOut(out R: TCounted);
begin
  WriteLn(' out: ', R.Tag);
  R.Tag := 'outed';
end;

procedure Locals;
var
  A, B: TCounted;
begin
  WriteLn(' locals ', A.Tag, ' ', B.Tag);
  A.Tag := 'a';
  B := A;
  WriteLn(' copied ', B.Tag, ' ', B.Hits);
end;

procedure Managed;
var
  H: THolder;
  Arr, Arr2: TCountedArray;
  P: PCounted;
  O: TOuter;
begin
  WriteLn('-- locals');
  Locals;
  WriteLn('-- parameters');
  G.Tag := 'g';
  ByValue(G);
  ByOut(G);
  WriteLn(' after out: ', G.Tag);
  WriteLn('-- a class field');
  H := THolder.Create;
  WriteLn(' field ', H.R.Tag);
  H.R.Tag := 'field';
  H.Free;
  WriteLn('-- a record holding one');
  WriteLn(' outer ', O.A.Tag);
  O.A.Tag := 'inner';
  WriteLn('-- dynamic arrays');
  SetLength(Arr, 2);
  Arr[0].Tag := 'e0';
  Arr[1].Tag := 'e1';
  Arr2 := Copy(Arr);
  WriteLn(' copies ', Arr2[0].Tag, ' ', Arr2[0].Hits, ' ', Arr2[1].Tag);
  SetLength(Arr, 1);
  Arr := nil;
  Arr2 := nil;
  WriteLn('-- New and Dispose');
  New(P);
  P^.Tag := 'heap';
  Dispose(P);
  WriteLn('-- Initialize and Finalize');
  GetMem(P, SizeOf(TCounted));
  Initialize(P^);
  P^.Tag := 'raw';
  Finalize(P^);
  FreeMem(P);
  WriteLn('-- IsManagedType');
  WriteLn(' ', IsManagedType(TCounted), ' ', IsManagedType(TOuter), ' ', IsManagedType(TFlags), ' ', IsManagedType(TCountedArray));
  WriteLn('-- leaving');
end;

procedure Layout;
var
  F: TFlags;
  B: TBits;
  N: TNibbles;
  Nine: TNine;
  Src: array[1..6] of 0..15;
  Back: array[10..15] of 0..15;
  i: Integer;

  procedure Dump(const What: string; P: PByte; Count: Integer);
  var
    k: Integer;
  begin
    Write(What, ':');
    for k := 0 to Count - 1 do
      Write(' ', IntToHex(P[k], 2));
    WriteLn;
  end;

begin
  WriteLn('-- bitpacked');
  WriteLn(' sizes ', SizeOf(TFlags), ' ', SizeOf(TBits), ' ', SizeOf(TNibbles), ' ', SizeOf(TNine));
  WriteLn(' bits ', BitSizeOf(F.Level), ' ', BitSizeOf(F.Big), ' ', BitSizeOf(B[3]), ' ', BitSizeOf(TFlags));
  FillChar(F, SizeOf(F), 0);
  F.On := True;
  F.Level := 5;
  F.Code := $A7;
  F.Big := 300;
  F.Sign := -2;
  F.W := $1234;
  Dump(' record', @F, SizeOf(F));
  WriteLn(' fields ', F.On, ' ', F.Level, ' ', F.Code, ' ', F.Big, ' ', F.Sign, ' ', F.W);
  F.Level := F.Level + 1;
  F.Sign := F.Sign - 1;
  WriteLn(' changed ', F.Level, ' ', F.Sign);
  FillChar(B, SizeOf(B), 0);
  for i := 0 to 15 do
    B[i] := i mod 3 = 0;
  Dump(' booleans', @B, SizeOf(B));
  for i := 0 to 5 do
    N[i] := i * 3 mod 16;
  Dump(' nibbles', @N, SizeOf(N));
  N[2] := N[2] + 2;
  WriteLn(' nibble 2: ', N[2]);
  for i := 0 to 3 do
    Nine[i] := 500 - i * 37;
  Dump(' nine bits', @Nine, SizeOf(Nine));
  for i := 0 to 3 do
    Write(' ', Nine[i]);
  WriteLn;
  for i := 1 to 6 do
    Src[i] := 15 - i;
  Pack(Src, 1, N);
  Dump(' packed', @N, SizeOf(N));
  Unpack(N, Back, 10);
  for i := 10 to 15 do
    Write(' ', Back[i]);
  WriteLn;
  WriteLn('-- sizes');
  WriteLn(' enums ', SizeOf(TColor), ' ', SizeOf(TColor1));
  WriteLn(' sets ', SizeOf(TSmallSet), ' ', SizeOf(TBigSet), ' ', SizeOf(TSet1), ' ', SizeOf(TSet2), ' ', SizeOf(TSet5));
end;

begin
  WriteLn('-- start, G ', G.Tag);
  Managed;
  Layout;
  G.Tag := 'end';
  WriteLn('-- end');
end.
