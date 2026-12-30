object FinderForm: TFinderForm
  Left = 0
  Top = 0
  Caption = 'Finder'
  ClientHeight = 201
  ClientWidth = 384
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -12
  Font.Name = 'Segoe UI'
  Font.Style = []
  OnCreate = FormCreate
  TextHeight = 15
  object SpinEdit1: TSpinEdit
    Left = 16
    Top = 16
    Width = 81
    Height = 24
    Increment = 10
    MaxValue = 200
    MinValue = 10
    TabOrder = 0
    Value = 50
    OnChange = SpinEdit1Change
  end
  object SearchBox1: TSearchBox
    Left = 16
    Top = 48
    Width = 200
    Height = 23
    TabOrder = 1
    Text = 'gem'
    TextHint = 'Find a program'
    OnInvokeSearch = SearchBox1InvokeSearch
  end
  object ButtonedEdit1: TButtonedEdit
    Left = 16
    Top = 80
    Width = 200
    Height = 23
    Images = ImageList1
    LeftButton.ImageIndex = 0
    RightButton.Hint = 'Clear it'
    RightButton.ImageIndex = 1
    RightButton.Visible = True
    TabOrder = 2
    Text = 'old words'
    OnRightButtonClick = ButtonedEdit1RightButtonClick
  end
  object LinkLabel1: TLinkLabel
    Left = 16
    Top = 112
    Width = 142
    Height = 19
    Caption = 'More on <a href="https://example.org">its page</a>'
    TabOrder = 3
    OnLinkClick = LinkLabel1LinkClick
  end
  object TrayIcon1: TTrayIcon
    BalloonHint = 'It goes on here'
    BalloonTitle = 'Finder'
    BalloonFlags = bfInfo
    Hint = 'Finder of programs'
    Icon.Data = {
      0000010001000402000001002000500000001600000028000000040000000400
      000001002000000000000000000000000000000000000000000000000000FFFF
      FFFFFFFFFFFFFFFFFFFFFFFFFFFF0080FFFF00FF00FF00000000FF0000FF0000
      000000000000}
    PopupMenu = PopupMenu1
    Visible = True
    OnDblClick = TrayIcon1DblClick
    Left = 240
    Top = 16
  end
  object PopupMenu1: TPopupMenu
    Left = 240
    Top = 64
    object Quit1: TMenuItem
      Caption = 'Quit'
      OnClick = Quit1Click
    end
  end
  object ImageList1: TImageList
    Left = 240
    Top = 112
  end
  object OpenPictureDialog1: TOpenPictureDialog
    Filter = 'Pictures|*.png'
    Left = 304
    Top = 16
  end
  object SavePictureDialog1: TSavePictureDialog
    DefaultExt = 'png'
    Left = 304
    Top = 64
  end
end
