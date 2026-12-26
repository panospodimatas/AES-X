--  Contracts that GNAT's front end rejected though they are legal (ACATS B611011 and B611018)
package Shapes is
   type Root is tagged record
      I : Natural := 0;
      Honest : Boolean := True;
   end record;
   type Root_Access is access all Root;

   --  Formal'Old as an access value: the object is seen as it is after the call
   procedure Count (Obj : access Root; N : in out Natural)
     with Post'Class => Obj'Old.I = N;
   function Self (Obj : access Root) return access Root
     with Post'Class => Self'Result.I = Obj.I;

   type Child is new Root with record
      Extra : Natural := 0;
   end record;
   overriding procedure Count (Obj : access Child; N : in out Natural);
   overriding function Self (Obj : access Child) return access Child;

   type Named is interface;
   function Size (N : Named) return Natural is abstract with Pre'Class => Is_Named (N);
   function Is_Named (N : Named) return Boolean is abstract;

   type Box is tagged record
      Side : Natural := 3;
   end record;
   function Is_Closed (B : Box) return Boolean;
   function Size (B : Box) return Natural with Pre'Class => Is_Closed (B);

   --  Size comes from both, with other contracts: abstract in this type
   type Label is abstract new Box and Named with null record;
   overriding function Is_Named (N : Label) return Boolean;

   type Tag is new Label with null record;
   overriding function Size (T : Tag) return Natural;

   --  This one has the interface already, so Size stays as it is
   type Crate is new Named with null record;
   function Is_Named (N : Crate) return Boolean;
   function Is_Closed (N : Crate) return Boolean;
   function Size (N : Crate) return Natural with Pre'Class => Is_Closed (N);
   type Big_Crate is new Crate and Named with null record;
   type Any_Crate is abstract new Crate and Named with null record;
   function Plain_Size (N : Any_Crate'Class) return Natural is (Size (Any_Crate (N)));
   type Real_Crate is new Any_Crate with null record;
end Shapes;
