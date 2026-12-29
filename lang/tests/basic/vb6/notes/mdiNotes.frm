VERSION 5.00
Begin VB.MDIForm mdiNotes
   BackColor       =   &H8000000C&
   Caption         =   "Notes"
   ClientHeight    =   4500
   ClientLeft      =   165
   ClientTop       =   735
   ClientWidth     =   6000
   LinkTopic       =   "MDIForm1"
   StartUpPosition =   3  'Windows Default
   Begin VB.PictureBox picTools
      Align           =   1  'Align Top
      Height          =   450
      Left            =   0
      ScaleHeight     =   390
      ScaleWidth      =   5940
      TabIndex        =   0
      Top             =   0
      Width           =   6000
      Begin VB.CommandButton cmdNew
         Caption         =   "New"
         Height          =   330
         Left            =   60
         TabIndex        =   1
         Top             =   30
         Width           =   900
      End
   End
   Begin VB.Menu mnuFile
      Caption         =   "&File"
      Begin VB.Menu mnuFileNew
         Caption         =   "&New"
         Shortcut        =   ^N
      End
      Begin VB.Menu mnuFileExit
         Caption         =   "E&xit"
      End
   End
   Begin VB.Menu mnuWindow
      Caption         =   "&Window"
      WindowList      =   -1  'True
      Begin VB.Menu mnuCascade
         Caption         =   "&Cascade"
      End
      Begin VB.Menu mnuTileH
         Caption         =   "Tile &Horizontally"
      End
      Begin VB.Menu mnuTileV
         Caption         =   "Tile &Vertically"
      End
      Begin VB.Menu mnuIcons
         Caption         =   "&Arrange Icons"
      End
   End
End
Attribute VB_Name = "mdiNotes"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' hidden: 300
Option Explicit

Private Sub MDIForm_Load()
    Me.Left = 0
    NewNote "milk"
    NewNote "bread"
    Debug.Print "window list "; mnuWindow.WindowList; ", active "; ActiveForm.Caption
    ActiveForm.txtNote.Text = "butter"
    mnuCascade_Click
    mnuTileH_Click
    mnuTileV_Click
    mnuIcons_Click
    ListNotes
    Unload Me
End Sub

Private Sub ListNotes()
    Dim i As Integer
    For i = 0 To Forms.Count - 1
        If TypeOf Forms(i) Is frmNote Then Debug.Print Forms(i).Caption; ": "; Forms(i).txtNote.Text
    Next
End Sub

Private Sub MDIForm_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    If Not ActiveForm Is Nothing Then Debug.Print "closing with "; ActiveForm.Caption; " on top"
End Sub

Private Sub MDIForm_Unload(Cancel As Integer)
    Debug.Print "notes left "; gCount; ", active "; ActiveForm Is Nothing
End Sub

Private Sub cmdNew_Click()
    NewNote ""
End Sub

Private Sub mnuFileNew_Click()
    NewNote ""
End Sub

Private Sub mnuFileExit_Click()
    Unload Me
End Sub

Private Sub mnuCascade_Click()
    Me.Arrange vbCascade
End Sub

Private Sub mnuTileH_Click()
    Me.Arrange vbTileHorizontal
End Sub

Private Sub mnuTileV_Click()
    Me.Arrange vbTileVertical
End Sub

Private Sub mnuIcons_Click()
    Me.Arrange vbArrangeIcons
End Sub
