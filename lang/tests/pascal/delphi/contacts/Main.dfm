object MainForm: TMainForm
  Left = 0
  Top = 0
  Caption = #917#960#945#966#941#962
  ClientHeight = 360
  ClientWidth = 420
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'Tahoma'
  Font.Style = []
  Menu = MainMenu1
  OldCreateOrder = False
  Position = poScreenCenter
  OnCreate = FormCreate
  OnResize = FormResize
  PixelsPerInch = 96
  TextHeight = 13
  object LblName: TLabel
    Left = 16
    Top = 19
    Width = 31
    Height = 13
    Caption = '&Name:'
    FocusControl = EdName
  end
  object LblCity: TLabel
    Left = 16
    Top = 51
    Width = 23
    Height = 13
    Caption = 'City:'
  end
  object EdName: TEdit
    Left = 80
    Top = 16
    Width = 185
    Height = 21
    Hint = 'The contact'#39's name'
    TabOrder = 0
    Text = 'Ada'
    TextHint = 'Full name'
    OnChange = EdNameChange
    OnKeyPress = EdNameKeyPress
  end
  object CbCity: TComboBox
    Left = 80
    Top = 48
    Width = 185
    Height = 21
    Style = csDropDownList
    ItemIndex = 1
    TabOrder = 1
    Text = 'Patras'
    Items.Strings = (
      'Athens'
      'Patras'
      'Thessaloniki')
  end
  object GrpContact: TGroupBox
    Left = 16
    Top = 88
    Width = 249
    Height = 49
    Caption = 'Contact by'
    TabOrder = 2
    object ChkMail: TCheckBox
      Left = 16
      Top = 20
      Width = 97
      Height = 17
      Caption = 'E-&mail'
      Checked = True
      State = cbChecked
      TabOrder = 0
    end
    object ChkPhone: TCheckBox
      Left = 128
      Top = 20
      Width = 97
      Height = 17
      Caption = 'Phone'
      TabOrder = 1
    end
  end
  object RgKind: TRadioGroup
    Left = 280
    Top = 16
    Width = 121
    Height = 121
    Caption = 'Kind'
    ItemIndex = 0
    Items.Strings = (
      'Friend'
      'Family'
      'Work')
    TabOrder = 3
  end
  object LstContacts: TListBox
    Left = 16
    Top = 152
    Width = 385
    Height = 97
    ItemHeight = 13
    Items.Strings = (
      'Grace')
    TabOrder = 4
  end
  object TbVolume: TTrackBar
    Left = 16
    Top = 256
    Width = 385
    Height = 33
    Position = 3
    TabOrder = 5
  end
  object PnlButtons: TPanel
    Left = 0
    Top = 296
    Width = 420
    Height = 41
    Align = alBottom
    BevelOuter = bvNone
    TabOrder = 6
    object BtnAdd: TBitBtn
      Left = 232
      Top = 8
      Width = 81
      Height = 25
      Caption = '&Add'
      Default = True
      Glyph.Data = {
        F6000000424DF600000000000000760000002800000010000000100000000100
        0400000000008000000000000000000000001000000000000000}
      TabOrder = 0
      OnClick = BtnAddClick
    end
    object BtnClose: TButton
      Left = 320
      Top = 8
      Width = 81
      Height = 25
      Cancel = True
      Caption = 'Close'
      TabOrder = 1
      OnClick = BtnCloseClick
    end
  end
  object StatusBar1: TStatusBar
    Left = 0
    Top = 341
    Width = 420
    Height = 19
    Panels = <>
    SimplePanel = True
    SimpleText = 'Ready'
  end
  object MainMenu1: TMainMenu
    Left = 344
    Top = 152
    object File1: TMenuItem
      Caption = '&File'
      object Save1: TMenuItem
        Caption = '&Save'
        ShortCut = 16467
        OnClick = Save1Click
      end
      object N1: TMenuItem
        Caption = '-'
      end
      object Exit1: TMenuItem
        Caption = 'E&xit'
        OnClick = Exit1Click
      end
    end
    object Help1: TMenuItem
      Caption = '&Help'
      object About1: TMenuItem
        Caption = '&About...'
        ShortCut = 112
        OnClick = About1Click
      end
    end
  end
  object Timer1: TTimer
    Interval = 50
    OnTimer = Timer1Timer
    Left = 304
    Top = 152
  end
  object OpenDialog1: TOpenDialog
    Left = 264
    Top = 152
  end
end
