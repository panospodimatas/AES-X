VERSION 5.00
Begin VB.Form frmSplash 
   BorderStyle     =   0  'None
   Caption         =   "Splash"
   ClientHeight    =   1500
   ClientLeft      =   2340
   ClientTop       =   1935
   ClientWidth     =   3000
   ScaleHeight     =   100
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   200
End
Attribute VB_Name = "frmSplash"
Option Explicit

' A form without a border is as big as VB6 made it: its ClientWidth and ClientHeight, whatever its BorderStyle

Private Sub Form_Load()
    Debug.Print "splash"; ScaleWidth; ScaleHeight
End Sub
