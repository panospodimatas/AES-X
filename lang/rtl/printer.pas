{
  AESBuilder
  Printer: Turbo Pascal's (and Pure Pascal's) Lst, the printer as a text file. Here it is the
  program's standard output (a program started from a terminal prints there; on GemX the system
  prints to PDF, which a program reaches through its own dialogs).
}
unit Printer;

{$MODE FPC}

interface

var
  Lst: Text;

implementation

initialization
  Assign(Lst, '');
  Rewrite(Lst);
end.
