generic
package Recursion is
   procedure Go (Ones, Twos : Natural);
   --  Recursion without end, after so many calls with one parameter and so many with two: the calls' frames differ by 4
   --  bytes on 32-bit x86, so that it starts at every multiple of 4 there
end Recursion;
