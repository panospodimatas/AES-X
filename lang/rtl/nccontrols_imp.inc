{ nccontrols_imp.inc - the code of nccontrols.inc's classes; made by ncompgen, do not edit }

{ TCustomImageList }

class function TCustomImageList.NCWord: string;
begin
  Result := 'imagelist';
end;

function TCustomImageList.GetCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Count', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomImageList.GetFileNames(AIndex: Integer): string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'FileNames', @A[0], 1);
  Result := NCValStr(V);
end;

function TCustomImageList.Add(const AFileName: string): Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AFileName);
  V := NCCall(Self, 'Add', @A[0], 1);
  Result := Integer(V.I);
end;

procedure TCustomImageList.Delete(AIndex: Integer);
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCCall(Self, 'Delete', @A[0], 1);
end;

procedure TCustomImageList.Clear;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Clear', @A[0], 0);
end;

