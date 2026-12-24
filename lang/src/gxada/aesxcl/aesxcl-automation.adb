--  AESXCL for Ada: see aesxcl-automation.ads
--  SPDX-License-Identifier: GPL-2.0-or-later

with AESXCL.Raw;
with Interfaces.C.Strings;

package body AESXCL.Automation is

   use Interfaces.C;

   function Describe return String is
   begin
      Check_Task;
      return Value_And_Free (Raw.ax_describe (No_Handle));
   end Describe;

   function Describe (Item : Component'Class) return String is
     (Value_And_Free (Raw.ax_describe (H (Item))));

   procedure Act (Control, Action : String; Value : String := "") is
      Code : int;
   begin
      Check_Task;
      Code := Raw.ax_act (To_C (Control), To_C (Action), To_C (Value));
      if Code /= Raw.Const.AX_ACT_OK then
         raise AESXCL_Error with
           Control & ", " & Action & ": " & Interfaces.C.Strings.Value (Raw.ax_act_error (Code));
      end if;
   end Act;

end AESXCL.Automation;
