# gxPascal: managed records, bitpacking and sizes

This page covers how gxPascal handles Free Pascal's management operators, its bitpacked records and arrays,
and its rules for the sizes of enumerations and sets. In each case gxPascal behaves as Free Pascal 3.2.2 does,
and the `mrlayout` test compares its output with Free Pascal's.

## Management operators

A record can declare Free Pascal's four management operators:

```pascal
type
  TCounted = record
    Tag: string;
    class operator Initialize(var R: TCounted);
    class operator Finalize(var R: TCounted);
    class operator AddRef(var R: TCounted);
    class operator Copy(constref Src: TCounted; var Dst: TCounted);
  end;
```

A record that has any of them is managed. A record, array or `object` that holds such a record is managed too.

- **Initialize** runs after the record's fields start, wherever a value comes into being:
  - global variables, before the unit's initialization (or the program's body);
  - local variables, when the routine starts;
  - a class's fields, when an object is made;
  - an `object`'s fields;
  - `New`;
  - new elements of a dynamic array (`SetLength`);
  - static arrays;
  - the built-ins `Initialize(X)` and `InitializeArray(P, TypeInfo(T), N)`.
- **Finalize** runs before the fields are released, in the same places in reverse. A class's own fields are
  released before its ancestors' fields.
- **AddRef** runs after a reference is added: for a value parameter's copy, and for each element of
  `Copy(A)` of a dynamic array.
- **Copy** is the assignment `A := B`. Without it, the assignment copies field by field, with no
  Finalize or AddRef. The source is passed by its address (`constref`).
- An `out` parameter of such a record is finalized, emptied and initialized again when the routine starts.
- `IsManagedType(T)` is a constant.

`object` types are now managed too: an `object` holding strings releases them, which it didn't before.

## Bitpacked records and arrays

`bitpacked record` and `bitpacked array` store ordinal values in only the bits they need:

- an enumeration or subrange in the bits its range needs;
- any Boolean in 1 bit;
- `Char` in 8 bits.

The bytes form a little-endian bit string, as in Free Pascal.

- **Records:** an ordinal field becomes a C bit-field (the struct is `packed, gcc_struct`). A field that
  starts on a byte boundary and fills whole bytes stays an ordinary member, so it keeps an address of its
  own. Other fields start on the next byte. The variant parts start on the byte after the fixed fields.
- **Arrays:** an array of ordinals is a run of bytes, with each element at bit (I - Low) × bits. Elements
  are read and written with `np_bp_get` and `np_bp_set` (nprt.h). An array of other types is an ordinary
  array. A multi-dimensional bitpacked array is bitpacked at every level.
- **No address:** an element of a bitpacked array, or a bit-field of a bitpacked record, has no address.
  So it cannot be passed as a `var` argument, used with `@`, or given to `Inc`, `Dec`, `Read` and the like,
  as in Free Pascal.
- **When `packed` means bitpacked:** in Mac Pascal's mode (`{$mode macpas}`) and under `{$BITPACKING ON}`.
  The Mac Pascal conditionals `{$IFC}`, `{$ELIFC}`, `{$ELSEC}` and `{$ENDC}` work too.
- **Built-ins:**
  - `BitSizeOf(X)` gives a bitpacked element's or field's own bits, and SizeOf × 8 for anything else.
  - `Pack(A, I, Z)` and `Unpack(Z, A, I)` (ISO's) copy between an unpacked array, starting at index I,
    and a packed one. A constant index that leaves too few elements is an error.

## Sizes

- **Enumerations:** 4 bytes in Free Pascal's modes (`fpc`, `objfpc`, and `-M fpc`), 2 bytes in Mac
  Pascal's, and as small as they fit in Delphi's and Turbo Pascal's. `{$PACKENUM n}`, `{$MINENUMSIZE n}`
  and `{$Z n}` change this.
- **Sets:** `SizeOf` is Free Pascal's: 4 bytes when the highest element is below 32, else 32 bytes.
  `{$PACKSET n}` sizes it by n bytes from the first element's place (3 counts as 4). Delphi's and Turbo
  Pascal's modes start at `{$PACKSET 1}`. In memory a set is always 32 bytes (C's `NPSet`), so a record
  holding one is larger than in Free Pascal.
- **Record alignment:** `{$PACKRECORDS n}`, `{$A n}` and `{$ALIGN n}` cap the alignment of later records'
  fields at n bytes, using C's `#pragma pack(n)`. `{$A-}` is 1.
- **`{$PUSH}` and `{$POP}`** save and restore `{$PACKSET}` and `{$PACKRECORDS}` too.

## Not yet

- A set's real size in memory: it is always 32 bytes.
- Empty records of size 0: they are 1 byte.
- A packed array of `Char` used as a string in Mac Pascal's mode.
