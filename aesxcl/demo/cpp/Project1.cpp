//---------------------------------------------------------------------------
// AESXCL A4: a C++Builder project's main file, as C++Builder writes it
#include <vcl.h>
#pragma hdrstop
#include <tchar.h>
#include <cstdio>
#include "Unit1.h"
//---------------------------------------------------------------------------
USEFORM("Unit1.cpp", Form1);
//---------------------------------------------------------------------------
int WINAPI _tWinMain(HINSTANCE, HINSTANCE, LPTSTR, int)
{
    std::setvbuf(stdout, NULL, _IONBF, 0);
    try
    {
        Application->Initialize();
        Application->MainFormOnTaskBar = true;
        Application->CreateForm(__classid(TForm1), &Form1);
        Application->Run();
    }
    catch (Exception &exception)
    {
        Application->ShowException(&exception);
    }
    return 0;
}
//---------------------------------------------------------------------------
