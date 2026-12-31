object AddressFrame: TAddressFrame
  Left = 0
  Top = 0
  Width = 200
  Height = 60
  TabOrder = 0
  object Town: TEdit
    Left = 8
    Top = 8
    Width = 120
    Height = 23
    TabOrder = 0
    Text = 'Athens'
  end
  object Show: TButton
    Left = 134
    Top = 8
    Width = 50
    Height = 23
    Caption = 'Show'
    TabOrder = 1
    OnClick = ShowClick
  end
end
