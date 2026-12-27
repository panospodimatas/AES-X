' modules: members.frm
' only: windows
' inject: wait:1500;clickw:230,150;wait:300;clickw:230,150;wait:300;clickw:230,150;movew:20,20;wait:400;movew:150,100;wait:400;movew:30,50;wait:400;movew:300,30;wait:400;close
' trace: pointer
Option Explicit

' A13 V2 shown, the AES's test script its user: two option buttons in one place, the click the upper one's (ZOrder
' puts it under), and the mouse's form over a control with a MousePointer, one in it by its container's

Sub Main()
    Load Members
    Members.opt(1).Move Members.opt(0).Left, Members.opt(0).Top
    Members.ok.MousePointer = vbHourglass
    Members.pic.MousePointer = vbCrosshair
    Members.Show
    Debug.Print Members.ok.hWnd <> 0
End Sub
