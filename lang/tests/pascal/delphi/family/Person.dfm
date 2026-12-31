inherited PersonDialog: TPersonDialog
  Caption = 'Person'
  ClientHeight = 260
  ClientWidth = 320
  ExplicitWidth = 336
  ExplicitHeight = 299
  TextHeight = 15
  inherited Bottom: TPanel
    Top = 220
    Width = 320
    ExplicitTop = 220
    inherited Cancel: TButton
      Caption = 'Close'
    end
  end
  inherited Stack: TStackPanel
    inherited NameEdit: TEdit
      Top = 24
      Text = 'Maria'
      ExplicitTop = 24
    end
    object Married: TCheckBox
      Left = 205
      Top = 24
      Width = 70
      Height = 17
      Caption = 'Married'
      TabOrder = 1
      OnClick = MarriedClick
    end
  end
  inline Home: TStreetFrame [2]
    Left = 10
    Top = 90
    Width = 200
    Height = 60
    TabOrder = 2
    inherited Town: TEdit
      Text = 'Volos'
    end
  end
end
