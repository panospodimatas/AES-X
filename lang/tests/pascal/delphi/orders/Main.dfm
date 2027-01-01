object OrdersForm: TOrdersForm
  Left = 0
  Top = 0
  Caption = 'Orders'
  ClientHeight = 300
  ClientWidth = 420
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'Tahoma'
  Font.Style = []
  OnCreate = FormCreate
  PixelsPerInch = 96
  TextHeight = 13
  object DBGrid1: TDBGrid
    Left = 8
    Top = 8
    Width = 400
    Height = 200
    DataSource = DataSource1
    TabOrder = 0
    TitleFont.Charset = DEFAULT_CHARSET
    TitleFont.Color = clWindowText
    TitleFont.Height = -11
    TitleFont.Name = 'Tahoma'
    TitleFont.Style = []
    OnKeyPress = DBGrid1KeyPress
    OnTitleClick = DBGrid1TitleClick
    Columns = <
      item
        Expanded = False
        FieldName = 'Id'
        Width = 40
        Visible = True
      end
      item
        Expanded = False
        FieldName = 'Customer'
        Title.Caption = 'Who'
        Width = 180
        Visible = True
      end>
  end
  object DBNavigator1: TDBNavigator
    Left = 8
    Top = 216
    Width = 160
    Height = 25
    DataSource = DataSource1
    VisibleButtons = [nbFirst, nbPrior, nbNext, nbLast]
    TabOrder = 1
  end
  object DBEdit1: TDBEdit
    Left = 184
    Top = 218
    Width = 121
    Height = 21
    DataField = 'Customer'
    DataSource = DataSource1
    TabOrder = 2
  end
  object ClientDataSet1: TClientDataSet
    Aggregates = <
      item
        Active = True
        AggregateName = 'Highest'
        Expression = 'Max(Price)'
        Visible = False
      end>
    AggregatesActive = True
    FieldDefs = <
      item
        Name = 'Id'
        DataType = ftInteger
      end
      item
        Name = 'Customer'
        DataType = ftString
        Size = 20
      end
      item
        Name = 'Price'
        DataType = ftFloat
      end>
    IndexDefs = <
      item
        Name = 'ByName'
        Fields = 'Customer'
        Options = [ixCaseInsensitive]
      end>
    IndexName = 'ByName'
    Params = <>
    StoreDefs = True
    AfterPost = ClientDataSet1AfterPost
    OnCalcFields = ClientDataSet1CalcFields
    Left = 40
    Top = 256
    Data = {
      480000009619E0BD010000001800000001000000000003000000480002496404
      000100000000000000}
    object ClientDataSet1Id: TIntegerField
      FieldName = 'Id'
    end
    object ClientDataSet1Customer: TStringField
      FieldName = 'Customer'
      OnChange = ClientDataSet1CustomerChange
    end
    object ClientDataSet1Price: TFloatField
      FieldName = 'Price'
      DisplayFormat = '0.00'
    end
    object ClientDataSet1Tax: TFloatField
      FieldKind = fkCalculated
      FieldName = 'Tax'
      Calculated = True
    end
    object ClientDataSet1Sum: TAggregateField
      FieldName = 'Sum'
      Active = True
      DisplayFormat = '0.00'
      Expression = 'Sum(Price)'
    end
  end
  object DataSetProvider1: TDataSetProvider
    DataSet = ClientDataSet1
    Options = [poAllowCommandText]
    UpdateMode = upWhereKeyOnly
    Left = 200
    Top = 256
  end
  object DataSource1: TDataSource
    DataSet = ClientDataSet1
    OnStateChange = DataSource1StateChange
    Left = 120
    Top = 256
  end
end
