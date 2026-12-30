object MainForm: TMainForm
  Left = 0
  Top = 0
  Caption = 'Shop'
  ClientHeight = 260
  ClientWidth = 520
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'Tahoma'
  Font.Style = []
  Menu = MainMenu1
  OldCreateOrder = False
  OnCreate = FormCreate
  PixelsPerInch = 96
  TextHeight = 13
  object btOrder: TButton
    Left = 8
    Top = 8
    Width = 75
    Height = 25
    Action = StockData.acOrder
    TabOrder = 0
  end
  object cbRush: TCheckBox
    Left = 96
    Top = 12
    Width = 97
    Height = 17
    Action = StockData.acRush
    TabOrder = 1
  end
  inline frBill: TAddressFrame
    Left = 8
    Top = 48
    Width = 240
    Height = 90
    TabOrder = 2
    ExplicitLeft = 8
    ExplicitTop = 48
    inherited edStreet: TEdit
      Text = '1 High Street'
    end
    inherited edTown: TEdit
      Text = 'Athens'
    end
  end
  inline frShip: TAddressFrame
    Left = 260
    Top = 48
    Width = 240
    Height = 90
    TabOrder = 3
    ExplicitLeft = 260
    ExplicitTop = 48
    inherited Label1: TLabel
      Width = 36
      Caption = 'Ship to'
      ExplicitWidth = 36
    end
    inherited edTown: TEdit
      Text = 'Patras'
    end
    inherited btClear: TButton
      OnClick = frShipbtClearClick
    end
  end
  object MainMenu1: TMainMenu
    Left = 312
    Top = 8
    object Orders1: TMenuItem
      Caption = '&Orders'
      object Order1: TMenuItem
        Action = StockData.acOrder
      end
      object N1: TMenuItem
        Caption = '-'
      end
      object Exit1: TMenuItem
        Action = FileExit1
      end
    end
  end
  object ActionList1: TActionList
    Left = 368
    Top = 8
    object FileExit1: TFileExit
      Category = 'File'
      Caption = 'E&xit'
      Hint = 'Exit|Quits the application'
      ImageIndex = 43
    end
    object EditCut1: TEditCut
      Category = 'Edit'
      Caption = 'Cu&t'
      Hint = 'Cut|Cuts the selection and puts it on the Clipboard'
      ImageIndex = 0
      ShortCut = 16472
    end
  end
  object ApplicationEvents1: TApplicationEvents
    OnException = ApplicationEvents1Exception
    OnIdle = ApplicationEvents1Idle
    OnMessage = ApplicationEvents1Idle
    Left = 432
    Top = 8
  end
end
