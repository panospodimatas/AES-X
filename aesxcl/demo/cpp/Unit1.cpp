//---------------------------------------------------------------------------
// AESXCL A4: a C++Builder form's code, as C++Builder has it; it prints what happens (the tests read it)
#include <vcl.h>
#pragma hdrstop

#include "Unit1.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TForm1 *Form1;
//---------------------------------------------------------------------------
__fastcall TForm1::TForm1(TComponent* Owner)
    : TForm(Owner), ClearButton(NULL), Greetings(0)
{
    LoadForm(this, "Unit1.dfm");            // (AESBuilder writes it: C++Builder loads the form by its RTTI)
}
//---------------------------------------------------------------------------
void __fastcall TForm1::FormCreate(TObject *Sender)
{
    // a component made in code, its Parent a panel of the form file's, its event a lambda
    ClearButton = new TButton(this);
    ClearButton->Parent = Panel1;
    ClearButton->Caption = "C&lear";
    ClearButton->SetBounds(344, 8, 75, 25);
    ClearButton->Anchors = TAnchors() << akTop << akRight;
    ClearButton->OnClick = [this](TObject *) {
        Memo1->Lines->Clear();
        std::printf("cleared: %d lines\n", Memo1->Lines->Count);
    };
    // A6a: a bitmap drawn through its Canvas (Pen, Brush, MoveTo/LineTo, Rectangle) and read by Pixels
    TBitmap *bmp = new TBitmap;
    bmp->SetSize(20, 20);
    bmp->Canvas->Pen->Color = clRed;
    bmp->Canvas->MoveTo(0, 0);
    bmp->Canvas->LineTo(10, 0);
    bmp->Canvas->Pen->Color = clBlack;
    bmp->Canvas->Brush->Color = clBlue;
    bmp->Canvas->Rectangle(2, 2, 8, 8);
    std::printf("bitmap: %06X %06X %06X %06X\n", (unsigned)bmp->Canvas->Pixels[9][0], (unsigned)bmp->Canvas->Pixels[10][0],
                (unsigned)bmp->Canvas->Pixels[4][4], (unsigned)bmp->Canvas->Pixels[2][2]);
    Clipboard()->Assign(bmp);               // A6c: the bitmap onto the clipboard and back, the text after it
    TBitmap *back = new TBitmap;
    bool got = Clipboard()->HasFormat(CF_BITMAP) && Clipboard()->GetBitmap(back);
    std::printf("clipboard picture: %d %dx%d %06X\n", got, back->Width, back->Height, (unsigned)back->Canvas->Pixels[4][4]);
    Clipboard()->AsText = "C++ clipboard";
    std::printf("clipboard text: \"%s\" %d %d\n", Clipboard()->AsText.c_str(), Clipboard()->HasFormat(CF_TEXT),
                Clipboard()->HasFormat(CF_BITMAP));
    delete back;
    delete bmp;
    TDrawGrid *grid = new TDrawGrid(this);  // (OnDrawCell as C++Builder's: the cell's Rect, its State)
    grid->Visible = false;
    grid->OnDrawCell = [](TObject *Sender, int ACol, int ARow, TRect &Rect, TGridDrawState State) {
        TCanvas *c = ((TDrawGrid *)Sender)->Canvas;
        c->Brush->Color = State.Contains(gdSelected) ? clHighlight : clWindow;
        c->FillRect(Rect);
    };
    // A6d: the language changed while it runs (this form's OnLanguageChange), a word by id (none: the id)
    OnLanguageChange = [](TObject *) { std::printf("language changed: %s\n", GetLanguage().c_str()); };
    String was = GetLanguage();
    SetLanguage("de");
    SetLanguage(was);
    std::printf("word: %s\n", Tr("TXT_NO_SUCH_WORD").c_str());
    ListBox1->Items->Add("Margaret");
    ComboBox1->Items->Add("Greetings");
    std::printf("created: %d components, list %d, combo \"%s\", memo \"%s\"\n", ComponentCount,
                ListBox1->Items->Count, ComboBox1->Text.c_str(), Memo1->Lines->Strings[0].c_str());
    // the indexed properties, set and read back
    TStringGrid *cells = new TStringGrid(this);
    TTreeView *tree = new TTreeView(this);
    TValueListEditor *pairs = new TValueListEditor(this);
    cells->Visible = false, tree->Visible = false, pairs->Visible = false;
    tree->AddChild(-1, "old");
    pairs->InsertRow("Name", "Ada");
    cells->Cells[1][2] = "x";
    tree->ItemText[0] = "new";
    pairs->Values["Name"] = "Grace";
    pairs->Keys[0] = "First";
    std::printf("indexed: Cells \"%s\" ItemText \"%s\" Keys \"%s\" Values \"%s\"\n", cells->Cells[1][2].c_str(),
                tree->ItemText[0].c_str(), pairs->Keys[0].c_str(), pairs->Values["First"].c_str());
}
//---------------------------------------------------------------------------
void __fastcall TForm1::Button1Click(TObject *Sender)
{
    String who = Edit1->Text.Trim();
    String greeting = ComboBox1->Text + ", " + (who.IsEmpty() ? String("nobody") : who) + "!";
    if (CheckBox1->Checked)
        greeting = greeting.UpperCase();
    int times = RadioGroup1->ItemIndex + 1;
    for (int i = 0; i < times; i++)
        Memo1->Lines->Add(greeting);
    Greetings += times;
    StatusBar1->SimpleText = IntToStr(Greetings) + " greeting(s)";
    std::printf("greeted: %s x%d (from %s)\n", greeting.c_str(), times, ((TComponent *)Sender)->Name.c_str());
}
//---------------------------------------------------------------------------
void __fastcall TForm1::Button2Click(TObject *Sender)
{
    Close();
}
//---------------------------------------------------------------------------
void __fastcall TForm1::CheckBox1Click(TObject *Sender)
{
    std::printf("upper case: %d\n", CheckBox1->Checked ? 1 : 0);
}
//---------------------------------------------------------------------------
void __fastcall TForm1::Edit1Change(TObject *Sender)
{
    Button1->Enabled = !Edit1->Text.IsEmpty();
}
//---------------------------------------------------------------------------
void __fastcall TForm1::ListBox1DblClick(TObject *Sender)
{
    if (ListBox1->ItemIndex >= 0)
        Edit1->Text = ListBox1->Items->Strings[ListBox1->ItemIndex];
    std::printf("picked: %s\n", Edit1->Text.c_str());
}
//---------------------------------------------------------------------------
void __fastcall TForm1::Timer1Timer(TObject *Sender)
{
}
//---------------------------------------------------------------------------
void __fastcall TForm1::FormClose(TObject *Sender, TCloseAction &Action)
{
    std::printf("closed: %d greetings, memo %d lines, repeat %s\n", Greetings, Memo1->Lines->Count,
                RadioGroup1->Items->Strings[RadioGroup1->ItemIndex].c_str());
}
//---------------------------------------------------------------------------
