object BaseDialog: TBaseDialog
  Left = 0
  Top = 0
  Caption = 'Base'
  ClientHeight = 200
  ClientWidth = 300
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -12
  Font.Name = 'Segoe UI'
  Font.Style = []
  OnCreate = FormCreate
  TextHeight = 15
  object Bottom: TPanel
    Left = 0
    Top = 160
    Width = 300
    Height = 40
    Align = alBottom
    TabOrder = 0
    object Ok: TButton
      Left = 130
      Top = 8
      Width = 75
      Height = 25
      Caption = 'OK'
      Default = True
      TabOrder = 0
      OnClick = OkClick
    end
    object Cancel: TButton
      Left = 215
      Top = 8
      Width = 75
      Height = 25
      Cancel = True
      Caption = 'Cancel'
      TabOrder = 1
      OnClick = CancelClick
    end
  end
  object Stack: TStackPanel
    Left = 10
    Top = 20
    Width = 280
    Height = 60
    TabOrder = 1
    object Title: TLabel
      Left = 1
      Top = 1
      Width = 60
      Height = 15
      Caption = 'Title'
    end
    object NameEdit: TEdit
      Left = 1
      Top = 18
      Width = 200
      Height = 23
      TabOrder = 0
      Text = 'nobody'
    end
  end
end
