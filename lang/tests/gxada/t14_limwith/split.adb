with Lists;
package body Split is
   procedure Go (N : Integer; Items : in out Lists.Node_Access; P : in out Lists.Pair) is
      use type Lists.Node_Access;
      procedure Add is
      begin
         if Items = null then Items := new Lists.Node; end if;
         Items.N := Items.N + N;
         P.Y := P.Y + N;
      end Add;
   begin
      Add; Add;
   end Go;
end Split;
