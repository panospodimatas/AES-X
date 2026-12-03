VERSION 5.00
Begin VB.Form frmAbout
   Caption         =   "About"
   ClientHeight    =   1200
   ClientWidth     =   3000
   Begin VB.Label lblInfo
      Alignment       =   2  'Center
      Caption         =   "Customer 1.0"
      Height          =   255
      Index           =   0
      Left            =   120
      Top             =   120
      Width           =   2775
   End
   Begin VB.Line linSep
      X1              =   120
      X2              =   2880
      Y1              =   480
      Y2              =   480
   End
   Begin VB.CommandButton cmdClose
      Caption         =   "Close"
      Height          =   375
      Left            =   1800
      Top             =   600
      Width           =   1095
   End
End
Attribute VB_Name = "frmAbout"
Option Explicit

Private Sub cmdClose_Click()
    Unload Me
End Sub
