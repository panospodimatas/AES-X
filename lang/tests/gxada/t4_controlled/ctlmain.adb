with Ada.Text_IO; use Ada.Text_IO;
with Ctl; use Ctl;
procedure Ctlmain is
   S : constant Shape'Class := Box'(W => 6, H => 7);
begin
   declare
      A, B : Res;
      C : Res := A;
   begin
      B := C;
      C.Id := 9;
   end;
   begin
      declare X : Res; begin raise Program_Error; end;
   exception when Program_Error => null;
   end;
   Put_Line ((if Live = 0 and Finals >= 5 and S.Area = 42 then "PASS" else "FAIL")
     & " controlled" & Live'Image & Finals'Image);
end Ctlmain;
