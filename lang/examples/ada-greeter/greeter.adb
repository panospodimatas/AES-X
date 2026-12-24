--  A form from a form file, in Ada:  gxada greeter.adb
with AESXCL.Application;
with Main_Form;

procedure Greeter is
begin
   Main_Form.Load;
   AESXCL.Application.Run (Main_Form.Form);
end Greeter;
