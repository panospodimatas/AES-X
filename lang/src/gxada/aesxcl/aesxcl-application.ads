--  AESXCL for Ada: the program's run, its languages
--  SPDX-License-Identifier: GPL-2.0-or-later

with Ada.Exceptions;
with AESXCL.Forms;

package AESXCL.Application is

   procedure Run (Main : in out AESXCL.Forms.Form'Class);
   --  Main shown, and events handled until it is closed or Terminate_Run.  Main is the first form made.

   procedure Terminate_Run;
   procedure Process_Messages;     --  what has come, handled: in a long piece of work

   type Exception_Handler is access procedure (Error : Ada.Exceptions.Exception_Occurrence);
   procedure On_Exception (Handler : Exception_Handler);
   --  What an event handler did not handle itself; null: a message box says it

   --  Languages: strings.msg and po\LL.po in a folder (aesxcl.h, ax_lang_load)

   procedure Load_Language (Folder : String);     --  AESXCL_Error: no words there
   function Translate (Id : String) return String;
   function Language return String;
   procedure Set_Language (Value : String);     --  "": the system's

end AESXCL.Application;
