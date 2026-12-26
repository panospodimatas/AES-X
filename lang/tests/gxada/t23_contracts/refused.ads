--  What must still be refused: every line marked ERROR, and no other line
package Refused is
   type Named is interface;
   function Is_Named (N : Named) return Boolean is abstract;
   function Size (N : Named) return Natural is abstract with Pre'Class => Is_Named (N);
   type Box is tagged null record;
   function Is_Closed (B : Box) return Boolean;
   function Size (B : Box) return Natural with Pre'Class => Is_Closed (B);

   package Visible is
      type Label is abstract new Box and Named with null record;
      overriding function Is_Named (N : Label) return Boolean;
      function Call (N : Label'Class) return Natural is (Size (Label (N)));       -- ERROR: Size is abstract
   end Visible;
   package Hidden is
      type Label is abstract new Box and Named with private;
      overriding function Is_Named (N : Label) return Boolean;
      function Call (N : Label'Class) return Natural is (Size (Label (N)));       -- ERROR: Size is abstract
   private
      type Label is abstract new Box and Named with null record;
   end Hidden;
   package Concrete is
      type Label is new Visible.Label with null record;       -- ERROR: Size is not overridden
      type Other is new Box and Named with null record;       -- ERROR: Size is not overridden
      overriding function Is_Named (N : Other) return Boolean;
   end Concrete;

   type Root is tagged record I : Natural; end record;
   type Root_Access is access all Root;
   Global : Root_Access;
   function Other (Obj : access Root) return access Root;
   procedure Work (Obj : access Root) with Post'Class => Global.I = 1;       -- ERROR: not a formal
end Refused;
