//---------------------------------------------------------------------------
// AESXCL A4: a C++Builder form (its look in Unit1.dfm)
#ifndef Unit1H
#define Unit1H
//---------------------------------------------------------------------------
#include <vcl.h>
//---------------------------------------------------------------------------
class TForm1 : public TForm
{
__published:	// IDE-managed Components
    TLabel *Label1;
    TEdit *Edit1;
    TButton *Button1;
    TCheckBox *CheckBox1;
    TComboBox *ComboBox1;
    TPageControl *PageControl1;
    TMemo *Memo1;
    TRadioGroup *RadioGroup1;
    TEdit *Edit2;
    TUpDown *UpDown1;
    TListBox *ListBox1;
    TPanel *Panel1;
    TButton *Button2;
    TStatusBar *StatusBar1;
    TMainMenu *MainMenu1;
    TTimer *Timer1;
    void __fastcall FormCreate(TObject *Sender);
    void __fastcall FormClose(TObject *Sender, TCloseAction &Action);
    void __fastcall Button1Click(TObject *Sender);
    void __fastcall Button2Click(TObject *Sender);
    void __fastcall CheckBox1Click(TObject *Sender);
    void __fastcall Edit1Change(TObject *Sender);
    void __fastcall ListBox1DblClick(TObject *Sender);
    void __fastcall Timer1Timer(TObject *Sender);
private:	// User declarations
    TButton *ClearButton;                   // made in code, not in the form file
    int Greetings;
public:		// User declarations
    __fastcall TForm1(TComponent* Owner);
    // what C++Builder's RTTI says of the class: its components and handlers by name (AESBuilder writes this)
    AX_PUBLISHED(TForm1,
        AX_FIELD(Label1) AX_FIELD(Edit1) AX_FIELD(Button1) AX_FIELD(CheckBox1) AX_FIELD(ComboBox1)
        AX_FIELD(PageControl1) AX_FIELD(Memo1) AX_FIELD(RadioGroup1) AX_FIELD(Edit2) AX_FIELD(UpDown1)
        AX_FIELD(ListBox1) AX_FIELD(Panel1) AX_FIELD(Button2) AX_FIELD(StatusBar1) AX_FIELD(MainMenu1) AX_FIELD(Timer1)
        AX_HANDLER(FormCreate) AX_HANDLER(FormClose) AX_HANDLER(Button1Click) AX_HANDLER(Button2Click)
        AX_HANDLER(CheckBox1Click) AX_HANDLER(Edit1Change) AX_HANDLER(ListBox1DblClick) AX_HANDLER(Timer1Timer))
};
//---------------------------------------------------------------------------
extern PACKAGE TForm1 *Form1;
//---------------------------------------------------------------------------
#endif
