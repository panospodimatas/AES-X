program dotunits;
{ dotted unit names, units of several scopes }
uses
  System.SysUtils, System.Classes, System.Generics.Collections, System.Generics.Defaults, System.Math,
  System.StrUtils, System.DateUtils, Data.DB;
type
  TWork = class(System.Classes.TThread)
  protected
    procedure Execute; override;
  end;
  TBoth = class(System.Classes.TComponent)
  public
    Names: System.Generics.Collections.TList<string>;
    Map: Generics.Collections.TDictionary<string, System.Integer>;
  end;
  TRec = record
    SysUtils: Integer;
    Classes: record DB: Integer; end;
  end;
procedure TWork.Execute;
begin
end;
var
  L: System.Classes.TStringList;
  B: TBoth;
  Data: TRec;
  D: System.Generics.Collections.TList<System.Integer>;
  W: TWork;
begin
  L := System.Classes.TStringList.Create;
  L.Add(System.SysUtils.Format('%d-%s', [5, 'x']));
  L.Add(SysUtils.IntToStr(System.Math.Max(3, 9)));
  Write(L.Text);
  L.Free;
  B := TBoth.Create(nil);
  B.Names := System.Generics.Collections.TList<string>.Create;
  B.Names.Add('one');
  B.Map := System.Generics.Collections.TDictionary<string, Integer>.Create;
  B.Map.Add('k', 7);
  WriteLn(B.Names[0], ' ', B.Map['k'], ' ', B is System.Classes.TComponent);
  B.Names.Free;
  B.Map.Free;
  B.Free;
  Data.SysUtils := 4;
  Data.Classes.DB := 6;
  WriteLn(Data.SysUtils + Data.Classes.DB);
  D := System.Generics.Collections.TList<Integer>.Create;
  D.Add(2);
  WriteLn(D.Count);
  D.Free;
  W := TWork.Create(False);
  W.WaitFor;
  W.Free;
  try
    System.SysUtils.StrToInt('q');
  except
    on E: System.SysUtils.EConvertError do
      WriteLn(E.ClassName);
  end;
  System.WriteLn(System.StrUtils.ReverseString('abc'));
end.
