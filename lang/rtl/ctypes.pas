unit ctypes;

{ gxPascal's RTL: Free Pascal's ctypes unit -- C's types with the target's sizes, for declaring C functions. long is
  64 bits on 64-bit Unix (LP64) and 32 bits on Windows (LLP64) and on 32-bit targets (the web, the Atari, ARM32,
  x86, RISC-V 32); size_t is the pointer's size. long double is a Double here (clang's on most targets is wider: C
  functions taking one are not for gxPascal). Written from Free Pascal's documentation and the targets' C ABIs. }

{$MODE OBJFPC}

interface

type
  cint8 = ShortInt;      pcint8 = ^cint8;
  cuint8 = Byte;         pcuint8 = ^cuint8;
  cchar = cint8;         pcchar = ^cchar;
  cschar = cint8;        pcschar = ^cschar;
  cuchar = cuint8;       pcuchar = ^cuchar;
  cint16 = SmallInt;     pcint16 = ^cint16;
  cuint16 = Word;        pcuint16 = ^cuint16;
  cshort = cint16;       pcshort = ^cshort;
  csshort = cint16;      pcsshort = ^csshort;
  cushort = cuint16;     pcushort = ^cushort;
  cint32 = LongInt;      pcint32 = ^cint32;
  cuint32 = LongWord;    pcuint32 = ^cuint32;
  cint64 = Int64;        pcint64 = ^cint64;
  cuint64 = QWord;       pcuint64 = ^cuint64;
  clonglong = cint64;    pclonglong = ^clonglong;
  cslonglong = cint64;   pcslonglong = ^cslonglong;
  culonglong = cuint64;  pculonglong = ^culonglong;
  cbool = LongBool;      pcbool = ^cbool;
  cint = cint32;         pcint = ^cint;
  csint = cint32;        pcsint = ^csint;
  cuint = cuint32;       pcuint = ^cuint;
{$IFDEF CPU64}{$IFNDEF WINDOWS}{$DEFINE CTYPES_LP64}{$ENDIF}{$ENDIF}
{$IFDEF CTYPES_LP64}
  clong = Int64;         pclong = ^clong;
  cslong = Int64;        pcslong = ^cslong;
  culong = QWord;        pculong = ^culong;
{$ELSE}
  clong = LongInt;       pclong = ^clong;
  cslong = LongInt;      pcslong = ^cslong;
  culong = LongWord;     pculong = ^culong;
{$ENDIF}
  csigned = cint;        pcsigned = ^csigned;
  cunsigned = cuint;     pcunsigned = ^cunsigned;
  csize_t = PtrUInt;     pcsize_t = ^csize_t;
  cssize_t = PtrInt;     pcssize_t = ^cssize_t;
  u_long = culong;
  u_short = cushort;
{ C's off_t: 64 bits on the BSDs, GemX, the web and Linux's 32-bit RISC-V, else a long }
{$IFDEF GEMX}{$DEFINE CTYPES_OFF64}{$ENDIF}
{$IFDEF BSD}{$DEFINE CTYPES_OFF64}{$ENDIF}
{$IFDEF WEB}{$DEFINE CTYPES_OFF64}{$ENDIF}
{$IFDEF CPURISCV32}{$DEFINE CTYPES_OFF64}{$ENDIF}
{$IFDEF CTYPES_OFF64}
  coff_t = Int64;
{$ELSE}
  coff_t = clong;
{$ENDIF}
  cfloat = Single;       pcfloat = ^cfloat;
  cdouble = Double;      pcdouble = ^cdouble;
  clongdouble = Double;  pclongdouble = ^clongdouble;

implementation

end.
