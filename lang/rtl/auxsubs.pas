(* auxsubs.pas - Personal Pascal's AUXSUBS (PASAUX) for gxPascal

  Included after the program's PROGRAM, or after GEMSUBS: {$I AUXSUBS.PAS}. The memory, I/O,
  clock and string routines are nprt's (src/nprt/npaux.c, by their Atari names); the screen's
  are written here. As on the Atari: addresses are Long_Integers ($0-$1FFF the Atari's system
  variables, nprt's page of them); GotoXY's 0,0 the top left. GemX's: the screen routines
  write ANSI's escapes (GemX's console and a terminal over SSH both take them), TextColor's
  registers GEM's colours; Set_Time and Set_Date leave the system's clock alone. *)

{$IFNDEF NP_AUXSUBS}
{$DEFINE NP_AUXSUBS}

TYPE
{$IFNDEF NP_STR255}
{$DEFINE NP_STR255}
  Str255 = STRING[255];
{$ENDIF}
  C_String = PACKED ARRAY [0..255] OF Char;
  B_Ptr = ^Byte;
  C_Ptr = ^Char;
  I_Ptr = ^Short_Integer;
  L_Ptr = ^Long_Integer;

{ memory }
FUNCTION Peek(address: Long_Integer): Byte; EXTERNAL;
PROCEDURE Poke(address: Long_Integer; value: Byte); EXTERNAL;
FUNCTION WPeek(address: Long_Integer): Short_Integer; EXTERNAL;
PROCEDURE WPoke(address: Long_Integer; value: Short_Integer); EXTERNAL;
FUNCTION LPeek(address: Long_Integer): Long_Integer; EXTERNAL;
PROCEDURE LPoke(address, value: Long_Integer); EXTERNAL;
PROCEDURE Move_Byte(source, dest, count: Long_Integer); EXTERNAL;
PROCEDURE Move_Word(source, dest, count: Long_Integer); EXTERNAL;
PROCEDURE Move_Long(source, dest, count: Long_Integer); EXTERNAL;
FUNCTION Ptr_Byte(where: Long_Integer): B_Ptr; EXTERNAL;
FUNCTION Ptr_Char(where: Long_Integer): C_Ptr; EXTERNAL;
FUNCTION Ptr_Integer(where: Long_Integer): I_Ptr; EXTERNAL;
FUNCTION Ptr_Long_Integer(where: Long_Integer): L_Ptr; EXTERNAL;
FUNCTION Addr_Byte(VAR byte_var: Byte): Long_Integer; EXTERNAL;
FUNCTION Addr_Char(VAR char_var: Char): Long_Integer; EXTERNAL;
FUNCTION Addr_Integer(VAR short_var: Short_Integer): Long_Integer; EXTERNAL;
FUNCTION Addr_Long_Integer(VAR long_var: Long_Integer): Long_Integer; EXTERNAL;

{ I/O errors }
PROCEDURE IO_Check(b: Boolean); EXTERNAL;
FUNCTION IO_State: Boolean; EXTERNAL;
FUNCTION IO_Result: Short_Integer; EXTERNAL;

{ the clock }
PROCEDURE Get_Time(VAR hour, minute, second: Short_Integer); EXTERNAL;
PROCEDURE Get_Date(VAR month, day, year: Short_Integer); EXTERNAL;
PROCEDURE Set_Time(hour, minute, second: Short_Integer); EXTERNAL;
PROCEDURE Set_Date(month, day, year: Short_Integer); EXTERNAL;

{ strings: C's (ending with a Chr(0)) and Pascal's }
PROCEDURE C_To_Pstr(VAR cstr: C_String; VAR pstr: Str255);
VAR i: Short_Integer;
BEGIN
  pstr := '';
  i := 0;
  WHILE (i < 255) AND (cstr[i] <> Chr(0)) DO
  BEGIN
    pstr := Concat(pstr, cstr[i]);
    i := i + 1;
  END;
END;

PROCEDURE P_To_Cstr(pstr: Str255; VAR cstr: C_String);
VAR i: Short_Integer;
BEGIN
  FOR i := 1 TO Length(pstr) DO
    cstr[i - 1] := pstr[i];
  cstr[Length(pstr)] := Chr(0);
END;

{ the screen }
PROCEDURE np_Esc(s: Str255);
BEGIN
  Write(Chr(27), s);
END;

PROCEDURE ClrEol; BEGIN np_Esc('[K') END;
PROCEDURE ClrScrn; BEGIN np_Esc('[2J'); np_Esc('[H') END;
PROCEDURE Clr_EOS; BEGIN np_Esc('[J') END;
PROCEDURE CrtInit; BEGIN END;
PROCEDURE CrtExit; BEGIN END;
PROCEDURE DelLine; BEGIN np_Esc('[M') END;
PROCEDURE InsLine; BEGIN np_Esc('[L') END;
PROCEDURE InverseVideo; BEGIN np_Esc('[7m') END;
PROCEDURE NormVideo; BEGIN np_Esc('[27m') END;
PROCEDURE Curs_Up; BEGIN np_Esc('[A') END;
PROCEDURE Curs_Down; BEGIN np_Esc('[B') END;
PROCEDURE Curs_Right; BEGIN np_Esc('[C') END;
PROCEDURE Curs_Left; BEGIN np_Esc('[D') END;
PROCEDURE Curs_Home; BEGIN np_Esc('[H') END;
PROCEDURE Curs_Up_2; BEGIN np_Esc('M') END;
PROCEDURE Curs_On; BEGIN np_Esc('[?25h') END;
PROCEDURE Curs_Off; BEGIN np_Esc('[?25l') END;

PROCEDURE GotoXY(x, y: Short_Integer);
VAR a, b: Str255;
BEGIN
  Str(y + 1, a);
  Str(x + 1, b);
  np_Esc(Concat('[', a, ';', b, 'H'));
END;

FUNCTION np_Ansi(color: Short_Integer): Short_Integer;
BEGIN
  { GEM's colours: white, black, red, green, blue, cyan, yellow, magenta, then the light ones }
  CASE color OF
    0: np_Ansi := 7;
    1: np_Ansi := 0;
    2: np_Ansi := 1;
    3: np_Ansi := 2;
    4: np_Ansi := 4;
    5: np_Ansi := 6;
    6: np_Ansi := 3;
    7: np_Ansi := 5;
    8: np_Ansi := 67;
    9: np_Ansi := 60;
    10: np_Ansi := 61;
    11: np_Ansi := 62;
    12: np_Ansi := 64;
    13: np_Ansi := 66;
    14: np_Ansi := 63;
    OTHERWISE np_Ansi := 65;
  END;
END;

PROCEDURE TextColor(color: Short_Integer);
VAR s: Str255;
BEGIN
  Str(30 + np_Ansi(color), s);
  np_Esc(Concat('[', s, 'm'));
END;

PROCEDURE TextBackground(color: Short_Integer);
VAR s: Str255;
BEGIN
  Str(40 + np_Ansi(color), s);
  np_Esc(Concat('[', s, 'm'));
END;

{$ENDIF}
