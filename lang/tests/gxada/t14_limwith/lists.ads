package Lists is
   type Node is record N : Integer := 0; end record;
   type Node_Access is access all Node;
   type Pair is record X, Y : Integer := 0; end record;
end Lists;
