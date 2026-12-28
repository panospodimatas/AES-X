Attribute VB_Name = "Clicks"
Option Explicit

' (A13 V3) a list view's row and column as the events' objects, a form's PopupMenu, drawing as the mouse goes down

Private Sub Form_Load()
    lv.ColumnHeaders.Add , "n", "Name", 90
    lv.ColumnHeaders.Add , "s", "Size", 80
    lv.ListItems.Add(, "k1", "pear").SubItems(1) = "3"
    lv.ListItems.Add(, "k2", "apple").SubItems(1) = "7"
    ScaleMode = vbPixels
    AutoRedraw = True
End Sub

Private Sub lv_ItemClick(ByVal Item As MSComctlLib.ListItem)
    Debug.Print "item"; Item.Index; Item.Text; " "; Item.Key; " "; Item.SubItems(1); Item Is lv.SelectedItem
End Sub

Private Sub lv_ColumnClick(ByVal ColumnHeader As MSComctlLib.ColumnHeader)
    Debug.Print "column"; ColumnHeader.Index; ColumnHeader.Text; " "; ColumnHeader.Key
    lv.SortKey = ColumnHeader.Index - 1
    lv.Sorted = True
    Debug.Print lv.ListItems(1).Text
End Sub

Private Sub pic_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button = vbRightButton Then
        PopupMenu mnuEdit
        Debug.Print "after the menu"
    End If
End Sub

Private Sub mnuPaste_Click()
    Debug.Print "paste "; ActiveControl.Name
End Sub

Private Sub Form_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    PSet (X, Y), vbRed
    Line -Step(5, 0), vbBlue
    Debug.Print "at"; X; Y; Hex(Point(X, Y)); CurrentX - X
    WindowState = vbMaximized
    Debug.Print WindowState; ScaleWidth > 240;
    WindowState = vbNormal
    Debug.Print WindowState; ScaleWidth; ScaleHeight
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "windowstate"; WindowState; hWnd <> 0
End Sub
