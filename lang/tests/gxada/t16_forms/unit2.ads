with AESXCL.Controls; with AESXCL.Forms;
package Unit2 is
   use AESXCL;
   type Form_2 is new Forms.Form with record
      Edit_1   : Controls.Edit;
      Button_1 : Controls.Button;
      Clicks   : Natural := 0;
   end record;
   Form : Form_2;
   procedure Go;
end Unit2;
