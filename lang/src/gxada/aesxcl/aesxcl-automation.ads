--  AESXCL for Ada: the running program as a test or an assistant sees it (aesxcl.h, the AI view)
--  SPDX-License-Identifier: GPL-2.0-or-later

package AESXCL.Automation is

   function Describe return String;     --  every form, as JSON; a password's text is never in it
   function Describe (Item : Component'Class) return String;

   procedure Act (Control, Action : String; Value : String := "");
   --  What a user would do, through the same code: Act ("Form1.Button1", "click").  The actions are listed
   --  in aesxcl.h.  AESXCL_Error: no such control or action, or it cannot be done now (disabled...).

end AESXCL.Automation;
