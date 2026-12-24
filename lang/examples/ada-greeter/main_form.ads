--  The form's layout is mainform.xfm (the form designer): a field here for each control the program
--  uses, a procedure for each of its events.

with AESXCL.Controls;
with AESXCL.Forms;

package Main_Form is

   use AESXCL;

   type Main is new Forms.Form with record
      Who       : Controls.Edit;
      Greeting  : Controls.Label;
      Greet     : Controls.Button;
      Greetings : Natural := 0;
   end record;

   Form : Main;

   procedure Load;

end Main_Form;
