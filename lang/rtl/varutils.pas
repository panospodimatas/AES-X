unit VarUtils;
{ gxPascal's VarUtils: Free Pascal's routines on a TVarData (a Variant's fields): made empty,
  cleared, copied. Written from Free Pascal's documentation. }

{$MODE DELPHI}

interface

uses
  Variants;

const
  VAR_OK = 0;

procedure VariantInit(var V: TVarData);
function VariantClear(var V: TVarData): HRESULT;
function VariantCopy(var Dest: TVarData; const Source: TVarData): HRESULT;

implementation

procedure VariantInit(var V: TVarData);
begin
  PVariant(@V)^ := Unassigned;
end;

function VariantClear(var V: TVarData): HRESULT;
begin
  PVariant(@V)^ := Unassigned;
  Result := VAR_OK;
end;

function VariantCopy(var Dest: TVarData; const Source: TVarData): HRESULT;
begin
  PVariant(@Dest)^ := PVariant(@Source)^;
  Result := VAR_OK;
end;

end.
