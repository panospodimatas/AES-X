object Form1: TForm1
  Left = 0
  Top = 0
  Caption = 'AESXCL: a C++Builder form'
  ClientHeight = 360
  ClientWidth = 520
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -12
  Font.Name = 'Segoe UI'
  Font.Style = []
  Menu = MainMenu1
  Position = poScreenCenter
  OnClose = FormClose
  OnCreate = FormCreate
  PixelsPerInch = 96
  TextHeight = 15
  object Label1: TLabel
    Left = 16
    Top = 16
    Width = 39
    Height = 15
    Caption = '&Name:'
    FocusControl = Edit1
  end
  object Edit1: TEdit
    Left = 96
    Top = 12
    Width = 161
    Height = 23
    TabOrder = 0
    Text = 'World'
    OnChange = Edit1Change
  end
  object Button1: TButton
    Left = 272
    Top = 11
    Width = 75
    Height = 25
    Caption = '&Greet'
    Default = True
    TabOrder = 1
    OnClick = Button1Click
  end
  object CheckBox1: TCheckBox
    Left = 16
    Top = 48
    Width = 161
    Height = 17
    Caption = '&Upper case'
    TabOrder = 2
    OnClick = CheckBox1Click
  end
  object ComboBox1: TComboBox
    Left = 192
    Top = 45
    Width = 155
    Height = 23
    Style = csDropDownList
    ItemIndex = 1
    TabOrder = 3
    Text = 'Hello'
    Items.Strings = (
      'Hi'
      'Hello'
      'Good day')
  end
  object PageControl1: TPageControl
    Left = 16
    Top = 80
    Width = 331
    Height = 201
    ActivePage = TabSheet1
    TabOrder = 4
    object TabSheet1: TTabSheet
      Caption = 'Log'
      object Memo1: TMemo
        Left = 0
        Top = 0
        Width = 323
        Height = 171
        Align = alClient
        Lines.Strings = (
          'Greetings appear here.')
        ScrollBars = ssVertical
        TabOrder = 0
      end
    end
    object TabSheet2: TTabSheet
      Caption = 'Options'
      object RadioGroup1: TRadioGroup
        Left = 8
        Top = 8
        Width = 185
        Height = 105
        Caption = 'Repeat'
        ItemIndex = 0
        Items.Strings = (
          'Once'
          'Twice'
          'Three times')
        TabOrder = 0
      end
      object Edit2: TEdit
        Left = 208
        Top = 16
        Width = 49
        Height = 23
        TabOrder = 1
        Text = '1'
      end
      object UpDown1: TUpDown
        Left = 257
        Top = 16
        Width = 16
        Height = 23
        Associate = Edit2
        Min = 1
        Max = 9
        Position = 1
        TabOrder = 2
      end
    end
  end
  object ListBox1: TListBox
    Left = 360
    Top = 12
    Width = 145
    Height = 269
    ItemHeight = 15
    Items.Strings = (
      'Ada'
      'Grace'
      'Linus')
    TabOrder = 5
    OnDblClick = ListBox1DblClick
  end
  object Panel1: TPanel
    Left = 0
    Top = 296
    Width = 520
    Height = 41
    Align = alBottom
    BevelOuter = bvNone
    TabOrder = 6
    object Button2: TButton
      Left = 432
      Top = 8
      Width = 75
      Height = 25
      Anchors = [akTop, akRight]
      Cancel = True
      Caption = 'Close'
      TabOrder = 0
      OnClick = Button2Click
    end
    object Image1: TImage
      Left = 16
      Top = 4
      Width = 32
      Height = 32
      Picture.Data = {
        0954506E67496D61676589504E470D0A1A0A}
    end
  end
  object StatusBar1: TStatusBar
    Left = 0
    Top = 337
    Width = 520
    Height = 23
    Panels = <
      item
        Text = 'Ready'
        Width = 120
      end
      item
        Width = 50
      end>
  end
  object MainMenu1: TMainMenu
    Left = 296
    Top = 152
    object File1: TMenuItem
      Caption = '&File'
      object Greet1: TMenuItem
        Caption = '&Greet'
        ShortCut = 16455
        OnClick = Button1Click
      end
      object N1: TMenuItem
        Caption = '-'
      end
      object Exit1: TMenuItem
        Caption = 'E&xit'
        OnClick = Button2Click
      end
    end
  end
  object Timer1: TTimer
    Enabled = False
    Interval = 500
    OnTimer = Timer1Timer
  end
end
