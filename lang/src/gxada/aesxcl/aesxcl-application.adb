--  AESXCL for Ada: see aesxcl-application.ads
--  SPDX-License-Identifier: GPL-2.0-or-later

with AESXCL.Raw;
with Interfaces.C.Strings;

package body AESXCL.Application is

   use Interfaces.C;
   use Interfaces.C.Strings;
   use type System.Address;

   User_Handler : Exception_Handler;

   procedure Call_User (Error : Ada.Exceptions.Exception_Occurrence);
   procedure Call_User (Error : Ada.Exceptions.Exception_Occurrence) is
   begin
      User_Handler (Error);
   end Call_User;

   procedure Run (Main : in out AESXCL.Forms.Form'Class) is
   begin
      if H (Main) /= Raw.ax_main_form then
         raise AESXCL_Error with "Run: the main form is the first one made";
      end if;
      if Form_Made /= null then
         Form_Made.all;
      end if;
      Raw.ax_run;
      if Run_Ended /= null then
         Run_Ended.all;
      end if;
   end Run;

   procedure Terminate_Run is
   begin
      Check_Task;
      Raw.ax_terminate;
   end Terminate_Run;

   procedure Process_Messages is
      More : int with Unreferenced;
   begin
      Check_Task;
      More := Raw.ax_process_messages;
   end Process_Messages;

   procedure On_Exception (Handler : Exception_Handler) is
   begin
      User_Handler := Handler;
      Exception_Hook := (if Handler = null then null else Call_User'Access);
   end On_Exception;

   procedure Load_Language (Folder : String) is
   begin
      Start;
      if Raw.ax_lang_load (To_C (Folder)) < 0 then
         raise AESXCL_Error with "no language files in " & Folder;
      end if;
   end Load_Language;

   function Translate (Id : String) return String is (Value (Raw.ax_tr (To_C (Id))));
   function Language return String is (Value (Raw.ax_language));

   procedure Set_Language (Value : String) is
   begin
      Start;
      Raw.ax_set_language (To_C (Value));
   end Set_Language;

end AESXCL.Application;
