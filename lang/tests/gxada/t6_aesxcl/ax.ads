--  A thin hand-made binding to a few of aesxcl.h's functions (stage 0 only)
with Interfaces.C; use Interfaces.C;
with Interfaces.C.Strings; use Interfaces.C.Strings;
with System;
package Ax is
   subtype Control is System.Address;
   type Notify is access procedure (Sender : Control; Data : System.Address)
     with Convention => C;
   Kind_Form : constant int := 1;
   Kind_Label : constant int := 2;
   Kind_Button : constant int := 3;
   Kind_Timer : constant int := 64;
   function Init (Argc : int; Argv : System.Address) return int
     with Import, Convention => C, External_Name => "ax_init";
   procedure Run with Import, Convention => C, External_Name => "ax_run";
   procedure Terminate_App with Import, Convention => C, External_Name => "ax_terminate";
   procedure Done with Import, Convention => C, External_Name => "ax_done";
   function Create (Kind : int; Parent : Control; Name : char_array) return Control
     with Import, Convention => C, External_Name => "ax_create";
   procedure Set_Bounds (C : Control; L, T, W, H : int)
     with Import, Convention => C, External_Name => "ax_set_bounds";
   procedure Set_Caption (C : Control; S : char_array)
     with Import, Convention => C, External_Name => "ax_set_caption";
   function Caption (C : Control) return chars_ptr
     with Import, Convention => C, External_Name => "ax_caption";
   procedure On_Click (C : Control; Fn : Notify; Data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_click";
   procedure On_Timer (C : Control; Fn : Notify; Data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_timer";
   procedure Set_Interval (C : Control; Ms : int)
     with Import, Convention => C, External_Name => "ax_set_interval";
   procedure Click (C : Control)
     with Import, Convention => C, External_Name => "ax_click";
end Ax;
