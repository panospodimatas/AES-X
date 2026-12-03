VERSION 5.00
Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.0#0"; "MSCOMCTL.OCX"
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "COMDLG32.OCX"
Begin VB.Form frmMain
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "Customer"
   ClientHeight    =   3600
   ClientLeft      =   45
   ClientTop       =   330
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   StartUpPosition =   2  'CenterScreen
   Begin VB.Timer tmrClock
      Interval        =   1000
      Left            =   4200
      Top             =   3000
   End
   Begin VB.TextBox txtName
      Height          =   315
      Left            =   1440
      TabIndex        =   1
      Text            =   "Ann"
      ToolTipText     =   "The customer's name"
      Top             =   210
      Width           =   3015
   End
   Begin VB.Label lblName
      Caption         =   "&Name:"
      Height          =   255
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   1095
   End
   Begin VB.Label lblCity
      Caption         =   "&City:"
      Height          =   255
      Left            =   240
      TabIndex        =   2
      Top             =   720
      Width           =   1095
   End
   Begin VB.ComboBox cboCity
      Height          =   315
      ItemData        =   "Main.frx":0000
      Left            =   1440
      List            =   "Main.frx":000A
      Style           =   2  'Dropdown List
      TabIndex        =   3
      Top             =   690
      Width           =   3015
   End
   Begin VB.Frame fraKind
      Caption         =   "Kind"
      Height          =   855
      Left            =   240
      TabIndex        =   4
      Top             =   1200
      Width           =   4215
      Begin VB.OptionButton optCompany
         Caption         =   "Company"
         Height          =   255
         Left            =   1800
         TabIndex        =   6
         Top             =   360
         Width           =   1335
      End
      Begin VB.OptionButton optPerson
         Caption         =   "Person"
         Height          =   255
         Left            =   240
         TabIndex        =   5
         Top             =   360
         Value           =   -1  'True
         Width           =   1335
      End
   End
   Begin VB.CheckBox chkVip
      Caption         =   "VIP"
      BeginProperty Font
         Name            =   "MS Sans Serif"
         Size            =   9.75
         Charset         =   0
         Weight          =   700
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Height          =   255
      Left            =   240
      TabIndex        =   7
      Top             =   2160
      Value           =   1  'Checked
      Width           =   1215
   End
   Begin VB.CommandButton cmdOK
      Caption         =   "OK"
      Default         =   -1  'True
      Height          =   375
      Left            =   2160
      TabIndex        =   8
      Top             =   2880
      Width           =   1095
   End
   Begin VB.CommandButton cmdCancel
      Cancel          =   -1  'True
      Caption         =   "Cancel"
      Enabled         =   0   'False
      Height          =   375
      Left            =   3360
      TabIndex        =   9
      Top             =   2880
      Width           =   1095
   End
   Begin MSComDlg.CommonDialog dlgOpen
      Left            =   4560
      Top             =   120
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   393216
   End
   Begin VB.Menu mnuFile
      Caption         =   "&File"
      Begin VB.Menu mnuSave
         Caption         =   "&Save"
         Shortcut        =   ^S
      End
      Begin VB.Menu mnuSep1
         Caption         =   "-"
      End
      Begin VB.Menu mnuRecent
         Caption         =   "&Recent"
         Begin VB.Menu mnuRecentNone
            Caption         =   "(none)"
            Enabled         =   0   'False
         End
         Begin VB.Menu mnuMRU
            Caption         =   "One"
            Index           =   0
         End
         Begin VB.Menu mnuMRU
            Caption         =   "Two"
            Index           =   1
         End
      End
      Begin VB.Menu mnuExit
         Caption         =   "E&xit"
      End
   End
   Begin VB.Menu mnuView
      Caption         =   "&View"
      Begin VB.Menu mnuToolbar
         Caption         =   "&Toolbar"
         Checked         =   -1  'True
         Shortcut        =   {F5}
      End
   End
End
Attribute VB_Name = "frmMain"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    Dim a As New Account
    Debug.Print "load "; txtName.Text; chkVip.Value; optPerson.Value; cmdCancel.Enabled
    Greet txtName.Text
    Debug.Print Shout("hi")
    a.Deposit 10
    a.Deposit 2.5
    Debug.Print a.Balance
    cmdOK.Value = True
    Debug.Print mnuSave.Caption; mnuToolbar.Checked; mnuRecentNone.Enabled; tmrClock.Interval
    dlgOpen.Filter = "All files|*.*"
    Debug.Print dlgOpen.Filter; " "; mnuMRU(1).Caption; mnuMRU.Count
End Sub

Private Sub mnuMRU_Click(Index As Integer)
    Debug.Print "recent"; Index
End Sub

Private Sub cmdOK_Click()
    Debug.Print "ok"
End Sub

Private Sub cmdCancel_Click()
    Unload Me
End Sub

Private Sub tmrClock_Timer()
    Debug.Print "tick"
End Sub

Private Sub mnuExit_Click()
    Unload Me
End Sub
