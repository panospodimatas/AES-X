Attribute VB_Name = "Handlers"
Option Explicit

' A13 V1: a form's own events, and the keys' and the mouse's handlers of its controls (handlerstest.bas runs it
' with no window, handlersinput.bas with the AES's test script as its user)

Public Who As String
Public StayOpen As Boolean

Private Sub Form_Load()
    Debug.Print "load"
End Sub

Private Sub Form_Activate()
    Debug.Print "activate "; Who
End Sub

Private Sub Form_Deactivate()
    Debug.Print "deactivate "; Who
End Sub

Private Sub Form_Paint()
    Static told As Boolean
    If Not told Then Debug.Print "paint "; Who
    told = True
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Debug.Print "queryunload "; Who; UnloadMode
    If StayOpen Then Cancel = 1
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "unload "; Who
End Sub

Private Sub Form_Terminate()
    Debug.Print "terminate "; Who
End Sub

Private Sub Form_Click()
    Debug.Print "form click"
End Sub

Private Sub Form_DblClick()
    Debug.Print "form dblclick"
End Sub

Private Sub Form_KeyDown(KeyCode As Integer, Shift As Integer)
    Debug.Print "form keydown"; KeyCode; Shift
End Sub

Private Sub Form_KeyPress(KeyAscii As Integer)
    Debug.Print "form keypress"; KeyAscii
End Sub

Private Sub Form_KeyUp(KeyCode As Integer, Shift As Integer)
    Debug.Print "form keyup"; KeyCode; Shift
End Sub

Private Sub Form_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "form mousedown"; Button; Shift; X; Y
End Sub

Private Sub Form_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button <> 0 Then Debug.Print "form mousemove"; Button; X; Y
End Sub

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "form mouseup"; Button; Shift; X; Y
End Sub

Private Sub pic_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "pic mousedown"; Button; Shift; X; Y
End Sub

Private Sub pic_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "pic mouseup"; Button; Shift; X; Y
End Sub

Private Sub ok_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "ok mousedown"; Button; X; Y
End Sub

Private Sub ok_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "ok mouseup"; Button; X; Y
End Sub

Private Sub ok_Click()
    Debug.Print "ok click"
End Sub

' KeyCode taken back for F2 (113): no KeyPress, the text keeps nothing of it
Private Sub txt_KeyDown(KeyCode As Integer, Shift As Integer)
    Debug.Print "txt keydown"; KeyCode; Shift
    If KeyCode = 113 Then KeyCode = 0
End Sub

' KeyAscii made upper case: the text has "A"
Private Sub txt_KeyPress(KeyAscii As Integer)
    Debug.Print "txt keypress"; KeyAscii
    If KeyAscii >= 97 And KeyAscii <= 122 Then KeyAscii = KeyAscii - 32
End Sub

Private Sub txt_KeyUp(KeyCode As Integer, Shift As Integer)
    Debug.Print "txt keyup"; KeyCode; Shift; "["; txt.Text; "]"
End Sub

Private Sub txt_MouseDown(Button As Integer, Shift As Integer, ByVal X As Single, ByVal Y As Single)
    Debug.Print "txt mousedown"; Button; X; Y
End Sub

Private Sub lbl_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "lbl mousedown"; Button; X; Y
End Sub

Private Sub lbl_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "lbl mouseup"; Button; X; Y
End Sub

Private Sub lbl_Click()
    Debug.Print "lbl click"
End Sub

Private Sub bar_Scroll()
    Debug.Print "bar scroll"
End Sub

Private Sub opt_KeyDown(Index As Integer, KeyCode As Integer, Shift As Integer)
    Debug.Print "opt keydown"; Index; KeyCode
End Sub

Private Sub opt_MouseUp(Index As Integer, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "opt mouseup"; Index; Button
End Sub

Private Sub opt_Click(Index As Integer)
    Debug.Print "opt click"; Index
End Sub

Private Sub rows_ItemClick(ByVal Item As Long)
    Debug.Print "rows itemclick"; Item
End Sub

Private Sub rows_Click()
    Debug.Print "rows click"
End Sub

Private Sub tabs_Click()
    Debug.Print "tabs click"
End Sub
