VERSION 5.00
Begin VB.Form frmPaint
   Caption         =   "Paint"
   ClientHeight    =   3600
   ClientWidth     =   4800
   ScaleMode       =   3  'Pixel
   Begin VB.PictureBox picCanvas
      BackColor       =   &H00FFFFFF&
      ForeColor       =   &H00800000&
      Height          =   1500
      Left            =   120
      ScaleHeight     =   96
      ScaleMode       =   3  'Pixel
      ScaleWidth      =   192
      TabIndex        =   0
      Top             =   120
      Width           =   3000
   End
   Begin VB.Image imgLogo
      Height          =   720
      Left            =   3360
      Stretch         =   -1  'True
      Top             =   120
      Width           =   960
   End
   Begin VB.Shape shpBall
      BackColor       =   &H8000000F&
      BorderColor     =   &H000000C0&
      BorderWidth     =   3
      FillColor       =   &H0000FFFF&
      FillStyle       =   0  'Solid
      Height          =   600
      Left            =   120
      Shape           =   3  'Circle
      Top             =   1800
      Width           =   600
   End
   Begin VB.VScrollBar vsbSize
      Height          =   1500
      LargeChange     =   10
      Left            =   4440
      Max             =   0
      Min             =   100
      TabIndex        =   4
      Top             =   120
      Value           =   25
      Width           =   255
   End
   Begin VB.HScrollBar hsbPlain
      Height          =   255
      Left            =   3360
      TabIndex        =   5
      Top             =   960
      Width           =   975
   End
   Begin VB.Line linCorner
      BorderColor     =   &H000000FF&
      BorderWidth     =   2
      X1              =   3300
      X2              =   4650
      Y1              =   2340
      Y2              =   1800
   End
   Begin VB.Line linDots
      BorderStyle     =   3  'Dot
      X1              =   3300
      X2              =   4650
      Y1              =   1800
      Y2              =   2340
   End
   Begin VB.DirListBox dirPick
      Height          =   1215
      Left            =   120
      TabIndex        =   2
      Top             =   2520
      Width           =   2055
   End
   Begin VB.FileListBox filPick
      Height          =   1215
      Left            =   2280
      Pattern         =   "*.frm"
      TabIndex        =   3
      Top             =   2520
      Width           =   2055
   End
   Begin VB.DriveListBox drvPick
      Height          =   315
      Left            =   1080
      TabIndex        =   1
      Top             =   1800
      Width           =   2055
   End
End
Attribute VB_Name = "frmPaint"
Option Explicit

Private Sub Form_Load()
    picCanvas.Line (0, 0)-(20, 20), , BF
    picCanvas.Circle Step(10, 10), 5
    Debug.Print picCanvas.CurrentX; picCanvas.CurrentY; Hex(picCanvas.ForeColor); " "; Hex(picCanvas.BackColor)
    Debug.Print shpBall.Shape; shpBall.BorderWidth; Hex(shpBall.BorderColor); " "; Hex(shpBall.FillColor); shpBall.FillStyle
    Debug.Print imgLogo.Stretch; drvPick.ListCount > 0
    Debug.Print filPick.Pattern; dirPick.ListCount >= 0; dirPick.Path = filPick.Path
    Debug.Print TypeName(vsbSize); vsbSize.Min; vsbSize.Max; vsbSize.LargeChange; vsbSize.Value; vsbSize.Width; vsbSize.Height
    vsbSize.Value = 75
    Debug.Print TypeName(hsbPlain); hsbPlain.Min; hsbPlain.Max; hsbPlain.LargeChange; hsbPlain.Value
    Debug.Print TypeName(linCorner); linCorner.X1; linCorner.Y1; linCorner.X2; linCorner.Y2; Hex(linCorner.BorderColor); linCorner.BorderWidth
    Debug.Print linDots.Y1; linDots.Y2; linDots.BorderStyle; linDots.BorderWidth
    Unload Me
End Sub

Private Sub vsbSize_Change()
    Debug.Print "size"; vsbSize.Value
End Sub

Private Sub vsbSize_Scroll()
    Debug.Print "never"
End Sub

Private Sub drvPick_Change()
    Debug.Print "never"
End Sub
