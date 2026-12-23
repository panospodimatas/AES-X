with Ax; with System;
package Handlers is
   Form, Label, Button, Timer : Ax.Control := System.Null_Address;
   Clicks, Ticks, Caught : Integer := 0;
   procedure Clicked (Sender : Ax.Control; Data : System.Address) with Convention => C;
   procedure Tick (Sender : Ax.Control; Data : System.Address) with Convention => C;
end Handlers;
