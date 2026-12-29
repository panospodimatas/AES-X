VERSION 5.00
Begin VB.UserControl Gauge 
   AutoRedraw      =   -1  'True
   ClientHeight    =   450
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1500
   ScaleHeight     =   450
   ScaleWidth      =   1500
   Begin VB.Label lblValue 
      Alignment       =   2  'Center
      BackStyle       =   0  'Transparent
      Caption         =   "0"
      Height          =   195
      Left            =   0
      TabIndex        =   0
      Top             =   120
      Width           =   1500
   End
End
Attribute VB_Name = "Gauge"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
'Default Property Values:
Const m_def_Value = 0
Const m_def_Unit = "%"
'Property Variables:
Dim m_Value As Integer
Dim m_Unit As String
'Event Declarations:
Event Click() 'MappingInfo=UserControl,UserControl,-1,Click
Event ValueChanged(NewValue As Integer)

'WARNING! DO NOT REMOVE OR MODIFY THE FOLLOWING COMMENTED LINES!
'MappingInfo=UserControl,UserControl,-1,BackColor
Public Property Get BackColor() As OLE_COLOR
Attribute BackColor.VB_Description = "Returns/sets the background color used to display text and graphics in an object."
    BackColor = UserControl.BackColor
End Property

Public Property Let BackColor(ByVal New_BackColor As OLE_COLOR)
    UserControl.BackColor() = New_BackColor
    PropertyChanged "BackColor"
End Property

'MappingInfo=UserControl,UserControl,-1,Font
Public Property Get Font() As Font
    Set Font = UserControl.Font
End Property

Public Property Set Font(ByVal New_Font As Font)
    Set UserControl.Font = New_Font
    PropertyChanged "Font"
End Property

Public Property Get Value() As Integer
Attribute Value.VB_UserMemId = 0
    Value = m_Value
End Property

Public Property Let Value(ByVal New_Value As Integer)
    m_Value = New_Value
    lblValue.Caption = m_Value & m_Unit
    PropertyChanged "Value"
    RaiseEvent ValueChanged(New_Value)
    If New_Value <> m_Value Then Value = New_Value
End Property

Public Property Get Unit() As String
    Unit = m_Unit
End Property

Public Property Let Unit(ByVal New_Unit As String)
    m_Unit = New_Unit
    PropertyChanged "Unit"
End Property

Public Sub Refresh()
    UserControl.Refresh
End Sub

Public Function Label() As String
    Label = lblValue.Caption
End Function

Private Sub lblValue_Click()
    RaiseEvent Click
End Sub

Private Sub UserControl_Click()
    RaiseEvent Click
End Sub

Private Sub UserControl_InitProperties()
    Set UserControl.Font = Ambient.Font
    m_Value = m_def_Value
    m_Unit = m_def_Unit
End Sub

'Load property values from storage
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    UserControl.BackColor = PropBag.ReadProperty("BackColor", &H8000000F)
    Set UserControl.Font = PropBag.ReadProperty("Font", Ambient.Font)
    m_Unit = PropBag.ReadProperty("Unit", m_def_Unit)
    Value = PropBag.ReadProperty("Value", m_def_Value)
End Sub

'Write property values to storage
Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    Call PropBag.WriteProperty("BackColor", UserControl.BackColor, &H8000000F)
    Call PropBag.WriteProperty("Unit", m_Unit, m_def_Unit)
    Call PropBag.WriteProperty("Value", m_Value, m_def_Value)
End Sub
