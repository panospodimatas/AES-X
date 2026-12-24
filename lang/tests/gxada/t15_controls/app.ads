with AESXCL.Controls; with AESXCL.Forms; with AESXCL.Menus;
package App is
   use AESXCL;
   type Counter_Button is new Controls.Button with record     --  a component of the program's own
      Count : Natural := 0;
   end record;
   type Main_Form is new Forms.Form with record
      Name_Edit : Controls.Edit;
      Hello     : Counter_Button;
      Agree     : Controls.Check_Box;
      List      : Controls.List_Box;
      Combo     : Controls.Combo_Box;
      Notes     : Controls.Memo;
      Bar       : Controls.Track_Bar;
      Grid      : Controls.String_Grid;
      Tree      : Controls.Tree_View;
      Shape     : Controls.Shape_Control;
      Area      : Controls.Paint_Box;
      Clock     : Controls.Timer;
      Menu      : Menus.Main_Menu;
      File, Quit : Menus.Menu_Item;
      Greeting  : Controls.Label;
   end record;
   Form : Main_Form;
   procedure Go;
end App;
