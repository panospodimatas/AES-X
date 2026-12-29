VERSION 5.00
Begin VB.Form frmStock 
   Caption         =   "Stock"
   ClientHeight    =   3000
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4800
   Begin VB.Data datGoods 
      Align           =   2  'Align Bottom
      Caption         =   "Goods"
      Connect         =   "Access"
      DatabaseName    =   ""
      DefaultCursorType=   0  'DefaultCursor
      DefaultType     =   2  'UseODBC
      Exclusive       =   0   'False
      Height          =   345
      Left            =   0
      Options         =   0
      ReadOnly        =   0   'False
      RecordsetType   =   1  'Dynaset
      RecordSource    =   "goods"
      Top             =   2655
      Width           =   4800
   End
   Begin VB.Data datOld 
      Caption         =   "Old"
      Connect         =   "Access"
      DatabaseName    =   "C:\Data\Old.mdb"
      EOFAction       =   2  'Add New
      Height          =   345
      Left            =   2400
      ReadOnly        =   -1  'True
      RecordsetType   =   2  'Snapshot
      RecordSource    =   ""
      Top             =   1200
      Visible         =   0   'False
      Width           =   2000
   End
   Begin VB.CheckBox chkSold 
      Caption         =   "Sold"
      DataField       =   "sold"
      DataSource      =   "datGoods"
      Height          =   255
      Left            =   120
      TabIndex        =   2
      Top             =   960
      Width           =   1200
   End
   Begin VB.TextBox txtName 
      DataField       =   "name"
      DataSource      =   "datGoods"
      Height          =   285
      Left            =   120
      TabIndex        =   1
      Top             =   480
      Width           =   2400
   End
   Begin VB.Label lblPrice 
      DataField       =   "price"
      DataSource      =   "datGoods"
      Height          =   255
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   1200
   End
End
Attribute VB_Name = "frmStock"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' not: tos
' web: files in memory
Option Explicit

' The Data control's import (A13 V7): its properties, what is bound to it, and its events
Private Const DB_NAME = "stock.db"

Private Sub Form_Load()
    Dim db As Database
    If Dir$(DB_NAME) <> "" Then Kill DB_NAME
    Set db = CreateDatabase(DB_NAME, dbLangGeneral)
    db.Execute "CREATE TABLE goods (id COUNTER PRIMARY KEY, name TEXT(40), price CURRENCY, sold YESNO)"
    db.Execute "INSERT INTO goods (name, price, sold) VALUES ('Lamp', 12.5, 0)"
    db.Execute "INSERT INTO goods (name, price, sold) VALUES ('Chair', 40, 1)"
    db.Close
    datGoods.DatabaseName = DB_NAME
    datGoods.Refresh
End Sub

Private Sub Form_Activate()
    Debug.Print txtName.Text; " "; lblPrice.Caption; chkSold.Value
    datGoods.Recordset.MoveNext
    Debug.Print txtName.Text; " "; lblPrice.Caption; chkSold.Value
    txtName.Text = "Armchair"
    datGoods.Recordset.MoveFirst
    datGoods.Recordset.MoveLast
    Debug.Print txtName.Text; datGoods.Align; datOld.ReadOnly; datOld.RecordsetType; datOld.EOFAction; datOld.Visible; " "; datOld.DatabaseName
    Unload Me
    Kill DB_NAME
End Sub

Private Sub datGoods_Validate(Action As Integer, Save As Integer)
    Debug.Print "validate"; Action; Save
End Sub

Private Sub datGoods_Reposition()
    datGoods.Caption = "Record " & (datGoods.Recordset.AbsolutePosition + 1)
    Debug.Print datGoods.Caption
End Sub
