{
  gxPascal: the TestUtils unit (Free Pascal's names, our own code): what
  fpcunit's units share.
  The published methods' table is nprt's (np_methodat).
}
unit TestUtils;

{$MODE DELPHI}{$H+}

interface

uses
  SysUtils, Classes;

type
  { an object with interfaces that no reference frees }
  {$M+}
  TNoRefCountObject = class(TObject, IInterface)
  protected
    function QueryInterface(const IID: TGUID; out Obj): HResult; virtual;
    function _AddRef: Integer;
    function _Release: Integer;
  end;
  {$M-}

{ frees the list's objects; the list keeps its length }
procedure FreeObjects(List: TFPList);
{ the published methods, each name once, the addresses as the strings' objects }
procedure GetMethodList(AObject: TObject; AList: TStrings); overload;
procedure GetMethodList(AClass: TClass; AList: TStrings); overload;

implementation

function np_methodat(C: TClass; Index: LongInt; var Code: Pointer): string; external;

function TNoRefCountObject.QueryInterface(const IID: TGUID; out Obj): HResult;
begin
  Result := HResult($80004002);
  if GetInterface(IID, Obj) then
    Result := 0;
end;

function TNoRefCountObject._AddRef: Integer;
begin
  Result := -1;
end;

function TNoRefCountObject._Release: Integer;
begin
  Result := -1;
end;

procedure FreeObjects(List: TFPList);
var
  I: Integer;
begin
  for I := 0 to List.Count - 1 do
    TObject(List[I]).Free;
end;

procedure GetMethodList(AObject: TObject; AList: TStrings);
begin
  GetMethodList(AObject.ClassType, AList);
end;

procedure GetMethodList(AClass: TClass; AList: TStrings);
var
  Level: TClass;
  Name: string;
  Code: Pointer;
  I, Known: Integer;
begin
  AList.Clear;
  Level := AClass;
  while Level <> nil do
  begin
    I := 0;
    Name := np_methodat(Level, I, Code);
    while Name <> '' do
    begin
      { one that a descendant has too: at its ancestor's place }
      Known := AList.IndexOf(Name);
      if Known >= 0 then
        AList.Delete(Known);
      AList.AddObject(Name, TObject(Code));
      Inc(I);
      Name := np_methodat(Level, I, Code);
    end;
    Level := Level.ClassParent;
  end;
end;

end.
