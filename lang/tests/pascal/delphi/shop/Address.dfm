object AddressFrame: TAddressFrame
  Left = 0
  Top = 0
  Width = 240
  Height = 90
  TabOrder = 0
  object Label1: TLabel
    Left = 8
    Top = 4
    Width = 39
    Height = 13
    Caption = 'Address'
  end
  object edStreet: TEdit
    Left = 8
    Top = 20
    Width = 220
    Height = 21
    TabOrder = 0
  end
  object edTown: TEdit
    Left = 8
    Top = 46
    Width = 130
    Height = 21
    TabOrder = 1
  end
  object btClear: TButton
    Left = 153
    Top = 45
    Width = 75
    Height = 25
    Caption = 'Clear'
    TabOrder = 2
    OnClick = btClearClick
  end
end
