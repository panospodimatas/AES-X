' error: 4: label not defined: 'Nowhere'
Sub Main()
    Dim n As Integer
    On n GoTo Here, Nowhere
Here:
End Sub
