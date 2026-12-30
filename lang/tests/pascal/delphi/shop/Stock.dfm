object StockData: TStockData
  OldCreateOrder = False
  OnCreate = DataModuleCreate
  Height = 150
  Width = 215
  object ActionList1: TActionList
    Left = 32
    Top = 24
    object acOrder: TAction
      Category = 'Orders'
      Caption = '&Order'
      Hint = 'Order|Orders one'
      ShortCut = 16463
      OnExecute = acOrderExecute
      OnUpdate = acOrderUpdate
    end
    object acRush: TAction
      Category = 'Orders'
      AutoCheck = True
      Caption = '&Rush'
      OnExecute = acRushExecute
    end
  end
  object Timer1: TTimer
    Enabled = False
    Left = 96
    Top = 24
  end
end
