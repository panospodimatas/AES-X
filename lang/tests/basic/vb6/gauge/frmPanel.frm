VERSION 5.00
Begin VB.Form frmPanel 
   Caption         =   "Gauges"
   ClientHeight    =   2400
   ClientWidth     =   4500
   LinkTopic       =   "Form1"
   ScaleHeight     =   2400
   ScaleWidth      =   4500
   Begin Gauges.Gauge Gauge1 
      Height          =   450
      Left            =   150
      TabIndex        =   0
      ToolTipText     =   "the first"
      Top             =   150
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   794
      BackColor       =   65535
      Unit            =   " ""l"""
      Value           =   12
   End
   Begin VB.Frame fraMore 
      Caption         =   "More"
      Height          =   1200
      Left            =   150
      TabIndex        =   1
      Top             =   900
      Width           =   4200
      Begin Gauges.Gauge ggMore 
         Height          =   450
         Index           =   0
         Left            =   150
         TabIndex        =   2
         Top             =   300
         Width           =   1500
         _ExtentX        =   2646
         _ExtentY        =   794
      End
      Begin Gauges.Gauge ggMore 
         Height          =   450
         Index           =   1
         Left            =   1800
         TabIndex        =   3
         Top             =   300
         Visible         =   0   'False
         Width           =   1500
         _ExtentX        =   2646
         _ExtentY        =   794
         Value           =   7
      End
   End
End
Attribute VB_Name = "frmPanel"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' A13 V7: a VB6 project with a user control, as VB6 and its interface wizard write one

Private Sub Form_Load()
    Dim i As Integer
    Debug.Print Gauge1.Label; " "; Hex(Gauge1.BackColor); Gauge1.Width; Gauge1.ToolTipText
    For i = ggMore.LBound To ggMore.UBound
        Debug.Print i; ggMore(i).Label; ggMore(i).Visible; ggMore(i).Container.Caption; ggMore(i).Left
    Next
    Gauge1.Value = 101
    ggMore(1).Value = 8
    ggMore(1).Refresh
    Gauge1.Font.Bold = True
    Debug.Print Gauge1.Font.Bold; ggMore(0).Font.Bold; Me.FontBold
    Debug.Print TypeName(Gauge1); TypeOf Gauge1 Is Gauge
    Unload Me
End Sub

Private Sub Gauge1_ValueChanged(NewValue As Integer)
    Debug.Print "Gauge1"; NewValue
    If NewValue > 100 Then NewValue = 100
End Sub

Private Sub Gauge1_Click()
    Debug.Print "click"
End Sub

Private Sub ggMore_ValueChanged(Index As Integer, NewValue As Integer)
    Debug.Print "ggMore"; Index; NewValue
End Sub
