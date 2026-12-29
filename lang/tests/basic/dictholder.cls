' dictionary.bas's: an object with dictionaries
Option Explicit

Public D As Dictionary
Private own As New Dictionary

Public Property Get Given() As Dictionary
    Set Given = own
End Property

Public Function AnyThing() As Object
    Set AnyThing = D
End Function
