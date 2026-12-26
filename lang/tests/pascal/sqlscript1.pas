program sqlscript1;
{ TCustomSQLScript: statements, comments, terminators, directives, conditions }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes, SQLScript, SQLTypes;
type
  TEv = class
    N: Integer;
    procedure St(Sender: TObject; Statement: TStrings; var Stop: Boolean);
    procedure Di(Sender: TObject; Directive, Argument: AnsiString; var Stop: Boolean);
    procedure Ex(Sender: TObject; Statement: TStrings; E: Exception; var Continue: Boolean);
    procedure Co(Sender: TObject);
    procedure Be(Sender: TObject);
  end;
var X: TEventSQLScript; Ev: TEv; L: TSqlObjectIdentifierList;
procedure TEv.St(Sender: TObject; Statement: TStrings; var Stop: Boolean);
begin
  Inc(N); WriteLn(N, ' ', X.Line, ' <', StringReplace(StringReplace(Statement.Text, #13, '', [rfReplaceAll]), #10, '|', [rfReplaceAll]), '>');
  if Pos('fail', Statement.Text) > 0 then raise Exception.Create('no good');
  Stop := Pos('stop', Statement.Text) > 0;
end;
procedure TEv.Di(Sender: TObject; Directive, Argument: AnsiString; var Stop: Boolean);
begin
  WriteLn('directive ', Directive, ' [', Argument, ']'); if Argument = 'fail' then raise Exception.Create('bad directive');
end;
procedure TEv.Ex(Sender: TObject; Statement: TStrings; E: Exception; var Continue: Boolean);
begin
  WriteLn('exception ', E.Message, ' ', Statement.Count, ' ', Statement[0]); Continue := Pos('goon', Statement.Text) > 0;
end;
procedure TEv.Co(Sender: TObject); begin WriteLn('commit'); end;
procedure TEv.Be(Sender: TObject); begin WriteLn('before or after'); end;
procedure Run(const S: string);
begin
  WriteLn('---'); Ev.N := 0; X.Terminator := ';';
  X.Script.Text := S;
  try X.Execute; except on E: Exception do WriteLn('raised ', E.ClassName, ' ', E.Message); end;
  WriteLn(X.Aborted);
end;
var I: Integer;
begin
  Ev := TEv.Create; X := TEventSQLScript.Create(nil);
  X.OnSQLStatement := Ev.St; X.OnDirective := Ev.Di; X.OnCommit := Ev.Co; X.OnException := Ev.Ex; X.BeforeExecute := Ev.Be; X.AfterExecute := Ev.Be;
  Run('select 1; select 2;'#10'select'#10'  3'#10'; select ''a;b'', "c;d" from t; ');
  Run('/* a ; comment */ select 1; -- one; two'#10'select 2 -- tail'#10', 3; /* x'#10' y */ insert /* in */ it;'#10#10#10'last one');
  X.CommentsInSQL := False;
  Run('/* a ; comment */ select 1; -- one; two'#10'select 2 -- tail'#10', 3; /* x'#10' y */ insert /* in */ it;');
  X.CommentsInSQL := True;
  Run('one; COMMIT; two; commit work; commit retain; commitment; COMMIT now;');
  Run('SET TERM ^; create trigger x begin a; b; end^ set term ;^ after; more;');
  Run('#define A; #ifdef A; yes; #else; no; #endif; #ifndef A; no2; #ifdef B; no3; #else; no4; #endif; #else; yes2; #endif; #undef A; #ifdef A; no5; #endif; done;');
  Run('#endif; x;'); Run('#else; x;');
  Run('a; fail; b;'); Run('a; fail goon; b;'); Run('a; stop; b;');
  X.UseDollarString := True; X.DollarStrings.Add('body');
  Run('create f as $$ a; b; $$ lang; g $body$ c; $$ d; $body$; h;');
  X.Directives.Add('CONNECT'); Run('connect  here; connected; CONNECT; x');
  X.UseCommit := False; X.Directives := nil; Run('commit; x;');
  for I := 0 to X.Directives.Count - 1 do Write(X.Directives[I], ','); WriteLn;
  X.Free; Ev.Free;
  L := TSqlObjectIdentifierList.Create(TSqlObjectIdenfier);
  L.AddIdentifier('t', 's'); L.AddIdentifier('u'); for I := 0 to L.Count - 1 do WriteLn(L[I].FullName, ' ', L[I].SchemaName); L.Free;
end.
