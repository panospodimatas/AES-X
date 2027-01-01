program TaskDlg;
{ inject: wait:20000 }
{ drawn too }
{ A task dialog: Windows' own and AESXCL's, answered by the program from its timer }

uses
  SysUtils, Classes, Controls, Forms, Dialogs, Graphics;

type
  TMain = class(TForm)
  public
    Ticks: Integer;
    procedure Created(Sender: TObject);
    procedure Destroyed(Sender: TObject);
    procedure Navigated(Sender: TObject);
    procedure Timer(Sender: TObject; TickCount: Cardinal; var Reset: Boolean);
    procedure Clicked(Sender: TObject; AModalResult: TModalResult; var CanClose: Boolean);
    procedure Fails(Sender: TObject; TickCount: Cardinal; var Reset: Boolean);
  end;

var
  M: TMain;
  D: TTaskDialog;
  B: TTaskDialogBaseButtonItem;
  I: Integer;

procedure TMain.Created(Sender: TObject);
begin
  WriteLn('created');
end;

procedure TMain.Destroyed(Sender: TObject);
begin
  WriteLn('destroyed');
end;

procedure TMain.Navigated(Sender: TObject);
begin
  WriteLn('another page: ', D.Title);
end;

procedure TMain.Timer(Sender: TObject; TickCount: Cardinal; var Reset: Boolean);
begin
  Inc(Ticks);
  case Ticks of
    1:
      begin
        D.Text := 'Now with <a href="x">a link</a>';
        D.Title := 'Another title';
        D.FooterText := 'Another footer';
        D.ExpandedText := 'Another text';
        D.MainIcon := tdiError;
        D.ProgressBar.Position := 50;
        D.ProgressBar.State := pbsPaused;
        D.Buttons[1].Enabled := True;
        D.RadioButtons[0].Enabled := False;
        Reset := True;
      end;
    2:
      begin
        WriteLn('again from the start: ', TickCount < 400);
        D.Buttons[0].Click;
      end;
    3:
      begin
        D.Title := 'The second page';
        D.Buttons.Clear;
        D.RadioButtons.Clear;
        D.Flags := [tfCallbackTimer, tfAllowDialogCancellation];
        D.CommonButtons := [tcbYes, tcbClose];
        D.Navigate;
      end;
    5:
      begin
        B := D.Buttons.Add;
        B.ModalResult := mrClose;
        B.Click;
      end;
  end;
end;

procedure TMain.Clicked(Sender: TObject; AModalResult: TModalResult; var CanClose: Boolean);
begin
  WriteLn('clicked ', AModalResult);
  CanClose := Ticks > 2;
end;

procedure TMain.Fails(Sender: TObject; TickCount: Cardinal; var Reset: Boolean);
begin
  raise EConvertError.Create('from the timer');
end;

begin
  Application.Initialize;
  M := TMain.CreateNew(nil);
  M.SetBounds(100, 100, 400, 300);
  M.Show;
  D := TTaskDialog.Create(M);
  D.Caption := 'A task';
  D.Title := 'Save the changes to Ελλάδα.txt?';
  D.Text := 'If you don''t save, the changes of the last hour are lost.';
  D.ExpandedText := 'Here is more about it.';
  D.FooterText := 'A footer';
  D.FooterIcon := tdiShield;
  D.VerificationText := 'Don''t ask again';
  D.MainIcon := tdiWarning;
  D.Flags := [tfEnableHyperlinks, tfUseCommandLinks, tfShowProgressBar, tfCallbackTimer, tfVerificationFlagChecked];
  B := D.Buttons.Add;
  B.Caption := 'Save';
  TTaskDialogButtonItem(B).CommandLinkHint := 'The file gets what is on the screen';
  B := D.Buttons.Add;
  B.Caption := 'Leave it';
  B.Enabled := False;
  D.RadioButtons.Add.Caption := 'As UTF-8';
  D.RadioButtons.Add.Caption := 'As UTF-16';
  D.RadioButtons[1].Default := True;
  D.CommonButtons := [tcbCancel];
  for B in D.Buttons do
    Write(B.Caption, ' ', B.ModalResult, '; ');
  WriteLn;
  D.OnTimer := M.Timer;
  D.OnButtonClicked := M.Clicked;
  D.OnDialogCreated := M.Created;
  D.OnDialogDestroyed := M.Destroyed;
  D.OnNavigated := M.Navigated;
  WriteLn(D.Execute, ' ', D.ModalResult = mrClose, ' ', tfVerificationFlagChecked in D.Flags);
  D.Free;

  D := TTaskDialog.Create(M);
  D.Title := 'Two buttons';
  D.Flags := [tfCallbackTimer];
  D.OnTimer := M.Fails;
  try
    D.Execute;
  except
    on E: Exception do
      WriteLn(E.ClassName, ': ', E.Message);
  end;
  D.Free;
  M.Free;
end.
