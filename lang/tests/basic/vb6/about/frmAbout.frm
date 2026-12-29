VERSION 5.00
Begin VB.Form frmAbout 
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "About"
   ClientHeight    =   3600
   ClientLeft      =   2340
   ClientTop       =   1935
   ClientWidth     =   5760
   ScaleHeight     =   2400
   ScaleMode       =   0  'User
   ScaleWidth      =   2880
   Begin VB.PictureBox picIcon 
      AutoSize        =   -1  'True
      Height          =   540
      Left            =   240
      ScaleHeight     =   10
      ScaleMode       =   0  'User
      ScaleWidth      =   10
      TabIndex        =   1
      Top             =   240
      Width           =   540
   End
   Begin VB.CommandButton cmdOK 
      Caption         =   "OK"
      Height          =   345
      Left            =   4245
      TabIndex        =   0
      Top             =   2625
      Width           =   1260
   End
   Begin VB.Line linTop 
      BorderColor     =   &H00808080&
      X1              =   60.5
      X2              =   2819.5
      Y1              =   1600
      Y2              =   1600
   End
End
Attribute VB_Name = "frmAbout"
Option Explicit

' (A13 V7) VB6 keeps the places of controls in twips whatever the form's ScaleMode, but a Line's ends in its units

Private Sub Form_Load()
    Debug.Print ScaleWidth; ScaleHeight; cmdOK.Left; cmdOK.Top; cmdOK.Width; cmdOK.Height
    Debug.Print linTop.X1; linTop.Y1; linTop.X2; linTop.Y2
    Scale (0, 0)-(2880, 2400)
    Debug.Print linTop.X1; linTop.Y1; linTop.X2; linTop.Y2
    Load frmSplash
    Unload frmSplash
    Unload Me
End Sub
