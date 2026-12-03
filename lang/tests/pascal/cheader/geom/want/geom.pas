unit geom;

{ geom.h as Pascal (chimport): the C library's functions are cdecl externals;
  the program links the library's C files or objects }

interface

const
  GEOM_VERSION = 3;
  GEOM_MAGIC = $47454F4D;
  GEOM_FLAG_A = (1 shl 0);
  GEOM_FLAG_B = (1 shl 4);
  GEOM_FLAGS = (GEOM_FLAG_A or GEOM_FLAG_B);
  GEOM_PI = 3.14159;
  GEOM_NAME = 'geom "lib"';
  SHAPE_POINT = 0;
  SHAPE_LINE = 4;
  SHAPE_POLY = 5;
  RED = 1;
  GREEN = 2;
  BLUE = 4;

type
  Ppoint_t = ^point_t;
  Psegment = ^segment;
  PInteger = ^Integer;
  Pgeom_ctx = ^geom_ctx;
  shape_kind = Integer;
  color = Integer;
  point = record
    x: Double;
    y: Double;
  end;
  point_t = point;
  segment = record
    a: point_t;
    b: point_t;
    color: color;
    label_: array[0..15] of AnsiChar;
  end;
  value = record
  case Integer of
    0: (i: Integer);
    1: (d: Double);
    2: (bytes: array[0..7] of Byte);
  end;
  flags = record
    bits1: Cardinal;
    count: Integer;
  end;
  geom_ctx = record
  end;
  visit_fn = function(p1: Ppoint_t; p2: Pointer): Integer; cdecl;
  shape_measure_func = function(p1: Psegment): Integer; cdecl;
  shape = record
    name: PAnsiChar;
    measure: shape_measure_func;
    sides: Word;
  end;
  geom_apply_fn_func = function(p1: Integer): Integer; cdecl;

function geom_add(a: Integer; b: Integer): Integer; cdecl; external;
function geom_dist(a: Ppoint_t; b: Ppoint_t): Double; cdecl; external;
procedure geom_scale(p: Ppoint_t; factor: Double); cdecl; external;
function geom_name_: PAnsiChar; cdecl; external name 'geom_name';
function geom_sum(values: PInteger; count: NativeUInt): Int64; cdecl; external;
function geom_apply(fn: geom_apply_fn_func; x: Integer): Integer; cdecl; external;
function geom_type(type_: Integer): Integer; cdecl; external;
function geom_value(v: value; asint: Integer): Double; cdecl; external;
function geom_sizeof(what: Integer): NativeUInt; cdecl; external;
function geom_open(name: PAnsiChar): Pgeom_ctx; cdecl; external;
function geom_add_point(ctx: Pgeom_ctx; p: point_t): Integer; cdecl; external;
function geom_each(ctx: Pgeom_ctx; visit: visit_fn; user: Pointer): Integer; cdecl; external;
procedure geom_close(ctx: Pgeom_ctx); cdecl; external;

implementation

end.
