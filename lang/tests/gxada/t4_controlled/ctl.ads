with Ada.Finalization;
package Ctl is
   Live, Finals : Integer := 0;
   type Res is new Ada.Finalization.Controlled with record
      Id : Integer := 0;
   end record;
   overriding procedure Initialize (R : in out Res);
   overriding procedure Adjust (R : in out Res);
   overriding procedure Finalize (R : in out Res);
   type Shape is interface;
   function Area (S : Shape) return Integer is abstract;
   type Box is new Shape with record W, H : Integer; end record;
   overriding function Area (S : Box) return Integer is (S.W * S.H);
end Ctl;
