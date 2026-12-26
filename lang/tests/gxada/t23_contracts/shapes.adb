package body Shapes is
   procedure Count (Obj : access Root; N : in out Natural) is
   begin
      Obj.I := Obj.I + 1;
      N := (if Obj.Honest then Obj.I else Obj.I + 1);
   end Count;
   procedure Count (Obj : access Child; N : in out Natural) is
   begin
      Obj.I := Obj.I + 10; Obj.Extra := 1;
      N := (if Obj.Honest then Obj.I else 0);
   end Count;
   function Self (Obj : access Root) return access Root is (Obj);
   function Self (Obj : access Child) return access Child is (Obj);
   function Is_Closed (B : Box) return Boolean is (B.Side > 0);
   function Size (B : Box) return Natural is (B.Side);
   function Is_Named (N : Label) return Boolean is (N.Side < 100);
   function Size (T : Tag) return Natural is (T.Side * 2);
   function Is_Named (N : Crate) return Boolean is (True);
   function Is_Closed (N : Crate) return Boolean is (True);
   function Size (N : Crate) return Natural is (7);
end Shapes;
