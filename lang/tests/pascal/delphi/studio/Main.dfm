object StudioForm: TStudioForm
  Left = 0
  Top = 0
  Caption = 'Studio'
  ClientHeight = 340
  ClientWidth = 460
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'Tahoma'
  Font.Style = []
  OnCreate = FormCreate
  PixelsPerInch = 96
  TextHeight = 13
  object Image1: TImage
    Left = 8
    Top = 8
    Width = 32
    Height = 32
    Picture.Data = {
      0954474946496D61676547494638396104000400F10000FFFFFFFF00000000FF
      00000021FF0B4E45545343415045322E30030100000021F90400050000002C00
      0000000400040000020A4C983061C284091326050021F90400050000002C0000
      00000400040000020A942851A2448912254A05003B}
  end
  object Chart1: TChart
    Left = 8
    Top = 48
    Width = 440
    Height = 240
    Title.Text.Strings = (
      'Fruit'
      'sold')
    BottomAxis.Title.Caption = 'Month'
    LeftAxis.Automatic = False
    LeftAxis.AutomaticMinimum = False
    LeftAxis.Maximum = 50.000000000000000000
    View3D = False
    TabOrder = 0
    OnClickSeries = Chart1ClickSeries
    object Series1: TBarSeries
      Marks.Visible = False
      SeriesColor = clRed
      Title = 'Apples'
      MultiBar = mbStacked
      XValues.Name = 'X'
      YValues.Name = 'Bar'
    end
    object Series2: TLineSeries
      Marks.Visible = True
      Title = 'Pears'
      LinePen.Width = 3
      Pointer.Visible = True
      XValues.Name = 'X'
      YValues.Name = 'Y'
      OnGetMarkText = Series2GetMarkText
    end
  end
  object MediaPlayer1: TMediaPlayer
    Left = 8
    Top = 296
    Width = 196
    Height = 30
    VisibleButtons = [btPlay, btPause, btStop, btNext, btPrev, btStep, btBack]
    AutoRewind = False
    TabOrder = 1
    OnClick = MediaPlayer1Click
  end
  object TaskDialog1: TTaskDialog
    Buttons = <
      item
        Caption = 'Save'
        CommandLinkHint = 'The file gets what is on the screen'
        Default = True
        ModalResult = 100
      end
      item
        Caption = 'Leave it'
        ModalResult = 101
      end>
    Caption = 'Studio'
    CommonButtons = [tcbCancel]
    Flags = [tfUseCommandLinks, tfAllowDialogCancellation]
    MainIcon = 1
    RadioButtons = <>
    Text = 'It is not saved.'
    Title = 'Save the chart?'
    OnButtonClicked = TaskDialog1ButtonClicked
    Left = 400
    Top = 8
  end
end
