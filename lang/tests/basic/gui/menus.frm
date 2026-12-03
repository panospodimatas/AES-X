Attribute VB_Name = "Menus"
Option Explicit

' A menu bar and timers from the .nform: a menu item's Caption, Enabled and
' Checked; a timer that ticks three times, then unloads the form, and one disabled

Private ticks As Long

Private Sub Form_Load()
    Debug.Print mnuOpen.Caption; mnuOpen.Enabled; mnuAuto.Checked; tmrTick.Interval; tmrTick.Enabled; tmrOff.Enabled
    mnuAuto.Checked = False
    mnuOpen.Caption = "&Open file..."
    mnuOpen.Enabled = False
    Debug.Print mnuOpen.Caption; mnuOpen.Enabled; mnuAuto.Checked; mnuFile.Caption
    Debug.Print mnuMRU(1).Caption; mnuMRU.Count; mnuMRU(0).Index
End Sub

Private Sub tmrTick_Timer()
    ticks = ticks + 1
    Debug.Print "tick"; ticks
    If ticks = 3 Then
        tmrTick.Enabled = False
        Unload Me
    End If
End Sub

Private Sub tmrOff_Timer()
    Debug.Print "never"
End Sub

Private Sub mnuMRU_Click(Index As Integer)
    Debug.Print "recent"; Index
End Sub

Private Sub mnuExit_Click()
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "unload"; ticks
End Sub
