' modules: scrolls.frm
' only: windows
' inject: wait:1500;clickw:220,18;clickw:18,18;clickw:150,18;downw:115,18;movew:130,18;movew:145,18;upw:145,18;clickw:298,20;downw:298,85;movew:298,120;upw:298,120;clickw:90,140;wshot:t-scrolls.png;close
Option Explicit

' A13 V7 shown, the AES's test script its user: a scroll bar's arrows and its track (Change alone), its thumb dragged
' (Scroll as it moves, Change once it is let go), an upright one with Min above Max, a button under two lines clicked

Sub Main()
    Scrolls.Show
End Sub
