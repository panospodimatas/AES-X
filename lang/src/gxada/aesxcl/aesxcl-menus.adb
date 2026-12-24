--  Written by tools/make-controls.py from AESXCL's component table; not to be edited.
--  SPDX-License-Identifier: GPL-2.0-or-later

with AESXCL.Raw;
with Interfaces.C;

package body AESXCL.Menus is

   use Interfaces.C;

   ---------------
   -- Menu_Item --
   ---------------

   function Caption (Self : Menu_Item) return String is
     (Get_Text (Self, "Caption"));

   procedure Set_Caption (Self : in out Menu_Item; Value : String) is
   begin
      Set_Member (Self, "Caption", Arg (Value));
   end Set_Caption;

   function Checked (Self : Menu_Item) return Boolean is
     (Get_Boolean (Self, "Checked"));

   procedure Set_Checked (Self : in out Menu_Item; Value : Boolean) is
   begin
      Set_Member (Self, "Checked", Arg (Value));
   end Set_Checked;

   function Enabled (Self : Menu_Item) return Boolean is
     (Get_Boolean (Self, "Enabled"));

   procedure Set_Enabled (Self : in out Menu_Item; Value : Boolean) is
   begin
      Set_Member (Self, "Enabled", Arg (Value));
   end Set_Enabled;

   function Visible (Self : Menu_Item) return Boolean is
     (Get_Boolean (Self, "Visible"));

   procedure Set_Visible (Self : in out Menu_Item; Value : Boolean) is
   begin
      Set_Member (Self, "Visible", Arg (Value));
   end Set_Visible;

   function Short_Cut (Self : Menu_Item) return String is
     (Get_Text (Self, "ShortCut"));

   procedure Set_Short_Cut (Self : in out Menu_Item; Value : String) is
   begin
      Set_Member (Self, "ShortCut", Arg (Value));
   end Set_Short_Cut;

   function Radio_Item (Self : Menu_Item) return Boolean is
     (Get_Boolean (Self, "RadioItem"));

   procedure Set_Radio_Item (Self : in out Menu_Item; Value : Boolean) is
   begin
      Set_Member (Self, "RadioItem", Arg (Value));
   end Set_Radio_Item;

   procedure Click (Self : in out Menu_Item) is
   begin
      Raw.ax_click (H (Self));
   end Click;

   procedure Set_Image_Index (Self : in out Menu_Item; Value : Integer) is
   begin
      Raw.ax_set_image_index (H (Self), int (Value));
   end Set_Image_Index;

   procedure On_Click (Self : in out Menu_Item; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Click_Event, Handler);
   end On_Click;

   ----------------
   -- Popup_Menu --
   ----------------

   function Count (Self : Popup_Menu) return Integer is
     (Get_Integer (Self, "Count"));

   procedure Popup (Self : in out Popup_Menu; X : Integer; Y : Integer) is
   begin
      Call (Self, "Popup", [Arg (X), Arg (Y)]);
   end Popup;

   procedure Popup_At_Cursor (Self : in out Popup_Menu) is
   begin
      Call (Self, "PopupAtCursor");
   end Popup_At_Cursor;

   procedure On_Popup (Self : in out Popup_Menu; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Popup_Event, Handler);
   end On_Popup;

   ---------------
   -- Main_Menu --
   ---------------

   procedure Add_To
     (Self      : in out Menu_Item; Parent : in out Component'Class; Caption : String;
      Handler   : Notify_Handler := null; Short_Cut : String := ""; Name : String := "") is
   begin
      Create (Self, Parent, Name);
      Self.Set_Caption (Caption);
      if Handler /= null then
         Self.On_Click (Handler);
      end if;
      if Short_Cut /= "" then
         Self.Set_Short_Cut (Short_Cut);
      end if;
   end Add_To;

   procedure Set_Popup_Menu (Self : in out Control'Class; Value : in out Popup_Menu'Class) is
   begin
      Raw.ax_set_popup_menu (H (Self), H (Value));
   end Set_Popup_Menu;

   ------------------
   -- For forms read --
   ------------------

   function New_Menu_Item return Component_Access is (new Menu_Item);
   function New_Popup_Menu return Component_Access is (new Popup_Menu);
   function New_Main_Menu return Component_Access is (new Main_Menu);

begin
   Register ("TMenuItem", New_Menu_Item'Access);
   Register ("TPopupMenu", New_Popup_Menu'Access);
   Register ("TMainMenu", New_Main_Menu'Access);
end AESXCL.Menus;
