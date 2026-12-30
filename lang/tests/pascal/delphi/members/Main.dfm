object Members: TMembers
  Left = 40
  Top = 40
  Caption = 'Members'
  ClientWidth = 420
  ClientHeight = 300
  Constraints.MinWidth = 300
  Constraints.MinHeight = 200
  BorderIcons = [biSystemMenu, biMinimize]
  KeyPreview = True
  ShowHint = True
  OldCreateOrder = False
  PixelsPerInch = 96
  TextHeight = 13
  AlphaBlendValue = 200
  HorzScrollBar.Range = 800
  Scaled = False
  OnActivate = FormActivate
  OnCreate = FormCreate
  OnPaint = FormPaint
  OnMouseWheel = FormMouseWheel
  OnShortCut = FormShortCut
  object Head: TPanel
    Left = 0
    Top = 0
    Width = 420
    Height = 40
    Align = alTop
    AlignWithMargins = True
    Margins.Left = 12
    Margins.Top = 4
    BevelOuter = bvLowered
    ShowHint = False
    OnMouseEnter = HeadMouseEnter
    OnContextPopup = HeadContextPopup
    object Title: TLabel
      Left = 4
      Top = 4
      Width = 200
      Height = 17
      Alignment = taRightJustify
      AutoSize = False
      Caption = 'A title'
      WordWrap = True
    end
  end
  object Tools: TToolBar
    Left = 0
    Top = 260
    Width = 420
    Height = 30
    Align = alBottom
    ShowCaptions = True
    object GoTool: TToolButton
      Left = 0
      Top = 0
      Caption = 'Go'
      OnClick = ToolClick
    end
    object CheckTool: TToolButton
      Left = 40
      Top = 0
      Caption = 'Check'
      Down = True
      Marked = True
      Style = tbsCheck
    end
    object MenuTool: TToolButton
      Left = 80
      Top = 0
      MenuItem = Item1
    end
  end
  object Pages: TPageControl
    Left = 10
    Top = 60
    Width = 200
    Height = 120
    ActivePage = Second
    object First: TTabSheet
      Caption = 'First'
      OnHide = SheetHide
      object Edit: TEdit
        Left = 5
        Top = 5
        Width = 80
        Height = 23
        CharCase = ecUpperCase
        AutoSize = False
        NumbersOnly = False
        Text = 'abc'
      end
    end
    object Second: TTabSheet
      Caption = 'Second'
      ImageIndex = -1
      OnShow = SheetShow
      object Drag: TButton
        Left = 5
        Top = 5
        Width = 80
        Height = 25
        Caption = 'Drag'
        Default = True
        DragMode = dmAutomatic
        DragCursor = crHandPoint
        OnStartDrag = DragStart
        OnDragOver = DragOver
      end
    end
  end
  object List: TListBox
    Left = 220
    Top = 60
    Width = 90
    Height = 80
    Items.Strings = (
      'pear'
      'apple')
    MultiSelect = True
    Sorted = True
    OnDragDrop = ListDrop
  end
  object Shape: TShape
    Left = 320
    Top = 60
    Width = 40
    Height = 40
    Brush.Color = clRed
    Pen.Style = psDot
    Shape = stEllipse
  end
  object Open: TOpenDialog
    Options = [ofHideReadOnly, ofAllowMultiSelect, ofFileMustExist]
    OnShow = OpenShow
    Left = 380
    Top = 60
  end
  object Fonts: TFontDialog
    MinFontSize = 8
    MaxFontSize = 24
    Options = [fdEffects, fdLimitSize]
    Left = 380
    Top = 100
  end
  object Images: TImageList
    Width = 24
    Height = 20
    ColorDepth = cd32Bit
    Masked = False
    Left = 380
    Top = 140
  end
  object Colors: TColorDialog
    CustomColors.Strings = (
      'ColorA=0000FF')
    Options = [cdPreventFullOpen]
    Left = 380
    Top = 180
  end
  object Popup: TPopupMenu
    Left = 380
    Top = 220
    object Item1: TMenuItem
      Caption = 'An item'
      OnClick = ItemClick
    end
  end
end
