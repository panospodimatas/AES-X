inherited WorkerDialog: TWorkerDialog
  Caption = 'Worker'
  OldCreateOrder = True
  inherited Bottom: TPanel
    inherited Ok: TButton
      OnClick = nil
    end
    inherited Cancel: TButton
      OnClick = CancelClick
    end
  end
  inherited Stack: TStackPanel
    inherited Married: TCheckBox
      Left = 210
      OnClick = nil
    end
  end
  inherited Home: TStreetFrame
    inherited Road: TEdit
      Text = 'Low Street'
    end
  end
end
