# gxPascal: the Rtti unit

`uses Rtti` gives Delphi's extended run-time type information. It works through `TRttiContext`, the
`TRtti*` objects it returns, and `TValue`. Where Free Pascal's Rtti unit has the same names, gxPascal uses them too.

```pascal
var
  C: TRttiContext;
  M: TRttiMethod;
begin
  C := TRttiContext.Create;
  for M in C.GetType(TButton).GetMethods do
    WriteLn(M.ToString);
  WriteLn(C.GetType(TItem).GetMethod('Describe').Invoke(Item, [True]).AsString);
end;
```

## What a program gets

- **Types.** `TRttiContext.GetType(TypeInfo(T))` or `GetType(AClass)` returns one object per type,
  kept while the program runs. That object is a `TRttiOrdinalType` (an enumeration's is a
  `TRttiEnumerationType`), `TRttiInt64Type`, `TRttiFloatType`, `TRttiStringType`, `TRttiSetType`,
  `TRttiRecordType`, `TRttiInstanceType`, `TRttiInterfaceType`, `TRttiClassRefType`,
  `TRttiPointerType`, `TRttiArrayType`, `TRttiDynamicArrayType`, `TRttiMethodType` or
  `TRttiProcedureType`.
- **Finding types.** `GetTypes` lists the named classes and records, and `FindType('Unit.TName')` finds one.
- **Fields.** `TRttiField` gives a field's type, offset and visibility, with `GetValue` and `SetValue`.
- **Properties.** `TRttiProperty` and `TRttiIndexedProperty` (array properties such as `Items[I]`)
  read and write through the property itself, so its getter and setter run. Published properties are
  `TRttiInstanceProperty`, with TypInfo's `PropInfo`.
- **Methods.** `TRttiMethod` gives a method's parameters (`TRttiParameter`), return type, kind,
  virtual slot and code address.
  - `Invoke(Instance, [Args])` calls the method: through an object, through a class (class methods
    and constructors), or through a record (`TValue.From<TRec>(R)` or its address). The call goes
    through the virtual table when the method is virtual.
  - `var` and `out` arguments are written back into the `TValue` that was passed.
- **Attributes.** `[Name(args)]` can come before a type, a field, a method, a property or a
  parameter. `Name` is resolved to `NameAttribute`, else to `Name`, among `TCustomAttribute`'s
  descendants; a name that is neither is ignored, as in Delphi.
  - The attribute object is made when `GetAttributes` is first called, and freed with the RTTI object
    that holds it.
  - `GetAttribute<T>`, `HasAttribute<T>`, `GetAttribute(AClass)` and `HasAttribute(AClass)` find one.
- **TValue.** It holds a value of any type with that type.
  - Making one: `From<T>`, `Make`, `FromOrdinal`, `FromArray`, `FromVariant`, and implicit
    conversions from strings, integers, reals, Booleans, objects, classes and interfaces.
  - Reading one: `AsType<T>`, `TryAsType<T>`, `IsType<T>`, `Cast` and `TryCast` (between ordinals,
    reals, strings, classes along their inheritance, and Variants), and `AsString`, `AsInteger`,
    `AsObject`... Arrays have `GetArrayElement` and `SetArrayElement`.
  - Managed values (strings, interfaces, dynamic arrays, records holding them) are copied and
    released correctly.

## Which members: `{$RTTI}`

These are Delphi's defaults: methods and properties that are public or published, and every field.
`{$RTTI EXPLICIT METHODS([vcPublic]) PROPERTIES([]) FIELDS([vcPublic, vcPublished])}` changes them for
the classes and records declared after it, until the next such directive. Visibility is not checked
against these lists when a method is called: anything listed can be called.

## How it works

A program that uses `Rtti` (directly or through any unit) makes the compiler do two things.

- **Hidden routines.** After everything has been read, the compiler writes a hidden routine, in Pascal,
  for each listed method (its call), each property (its reader and its writer), each attribute (its
  constructor's call) and each managed record or array (its release and its reference). It writes
  them for the named classes and records of every unit and of the program, and reads each in its own
  unit (`np_rtti_ext`, parse.c).
- **Tables.** Each unit's C file holds its types' tables (`np_RTTIX_<n>`, emit.c's `i_rttix`): fields
  with their offsets, methods, properties, attributes. `nprtti.c` lists them all, so `rtl/rtti.pas`
  can find a type's table from its `PTypeInfo`.

A program that does not use `Rtti` gets none of this. Its `TypeInfo` and TypInfo stay as they were.

## Not yet

- Invoking a routine by its address alone: Free Pascal's `Rtti.Invoke(CodeAddress, ...)`,
  `TRttiInvokableType.Invoke` and `TVirtualInterface`.
- Methods of interfaces.
- Members of generic instances (`TList<Integer>`). Their published properties come from TypInfo.
- Methods whose parameters are open arrays. They are listed, but `Invoke` refuses them.

## Tests

- `tests/pascal/rttifpc.pas`: in Free Pascal's dialect. Its expected output is Free Pascal 3.2.2's own.
- `tests/pascal/rttidelphi.pas`: fields, methods and `Invoke`, properties, records, attributes,
  `{$RTTI}`, `FindType` and values. Its expected output is Delphi's, written by hand.
