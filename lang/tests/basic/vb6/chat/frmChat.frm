VERSION 5.00
Object = "{248DD890-BB45-11CF-9ABC-0080C7E7B78D}#1.0#0"; "MSWINSCK.OCX"
Begin VB.Form frmChat
   Caption         =   "Chat"
   ClientHeight    =   2400
   ClientWidth     =   3600
   Begin VB.ListBox lstSaid
      Height          =   1620
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   3375
   End
   Begin MSWinsockLib.Winsock sckServer
      Left            =   120
      Top             =   1920
      _ExtentX        =   741
      _ExtentY        =   741
      _Version        =   393216
      LocalPort       =   1001
   End
   Begin MSWinsockLib.Winsock sckClient
      Left            =   720
      Top             =   1920
      _ExtentX        =   741
      _ExtentY        =   741
      _Version        =   393216
   End
   Begin VB.Timer tmrLate
      Interval        =   15000
      Left            =   1320
      Top             =   1920
   End
End
Attribute VB_Name = "frmChat"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' Winsocks on a form (A13 V6): their events come while the window waits, no DoEvents
' not: web tos
' hidden: 20000

Private WithEvents mTalk As Winsock
Private connected As Boolean

Private Sub Form_Load()
    sckServer.Close
    sckServer.Bind 0, "127.0.0.1"
    sckServer.Listen
    sckClient.Connect "127.0.0.1", sckServer.LocalPort
    Say "loaded, " & sckClient.State
End Sub

Private Sub sckServer_ConnectionRequest(ByVal requestID As Long)
    Set mTalk = New Winsock
    mTalk.Accept requestID
    Say "server: a caller"
    mTalk.SendData "who is there?"
End Sub

Private Sub sckClient_Connect()
    connected = True
End Sub

Private Sub sckClient_DataArrival(ByVal bytesTotal As Long)
    Dim s As String
    sckClient.GetData s
    Say "client: heard " & s & ", " & connected
    If s = "who is there?" Then sckClient.SendData "a friend" Else sckClient.Close: mTalk.Close: Unload Me
End Sub

Private Sub mTalk_DataArrival(ByVal bytesTotal As Long)
    Dim s As String
    mTalk.GetData s, vbString
    Say "server: heard " & s & ", " & bytesTotal
    mTalk.SendData "come in"
End Sub

Private Sub sckServer_Error(ByVal Number As Integer, Description As String, ByVal Scode As Long, ByVal Source As String, ByVal HelpFile As String, ByVal HelpContext As Long, CancelDisplay As Boolean)
    Say "server: " & Description
End Sub

Private Sub tmrLate_Timer()
    Debug.Print "too long"
    Unload Me
End Sub

Private Sub Say(ByVal s As String)
    lstSaid.AddItem s
    Debug.Print s
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print lstSaid.ListCount & " lines"
End Sub
