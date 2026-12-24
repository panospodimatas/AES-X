--  Written by tools/make-controls.py from AESXCL's component table; not to be edited.
--  SPDX-License-Identifier: GPL-2.0-or-later

package AESXCL.Menus is


   --  Menu item: A menu of the menu bar, or an item of one
   type Menu_Item is new Component with private;
   overriding function Class_Name (Self : Menu_Item) return String is ("TMenuItem");
   function Caption (Self : Menu_Item) return String;
   procedure Set_Caption (Self : in out Menu_Item; Value : String);
   function Checked (Self : Menu_Item) return Boolean;
   procedure Set_Checked (Self : in out Menu_Item; Value : Boolean);
   function Enabled (Self : Menu_Item) return Boolean;
   procedure Set_Enabled (Self : in out Menu_Item; Value : Boolean);
   function Visible (Self : Menu_Item) return Boolean;
   procedure Set_Visible (Self : in out Menu_Item; Value : Boolean);
   function Short_Cut (Self : Menu_Item) return String;
   procedure Set_Short_Cut (Self : in out Menu_Item; Value : String);
   function Radio_Item (Self : Menu_Item) return Boolean;
   procedure Set_Radio_Item (Self : in out Menu_Item; Value : Boolean);
   procedure Click (Self : in out Menu_Item);
   procedure Set_Image_Index (Self : in out Menu_Item; Value : Integer);
   procedure On_Click (Self : in out Menu_Item; Handler : Notify_Handler);

   --  Popup menu: A menu of its own items, shown where the program says (Popup); each item's Click as for
   --  the menu bar's
   type Popup_Menu is new Component with private;
   overriding function Class_Name (Self : Popup_Menu) return String is ("TPopupMenu");
   function Count (Self : Popup_Menu) return Integer;
   procedure Popup (Self : in out Popup_Menu; X : Integer; Y : Integer);
   procedure Popup_At_Cursor (Self : in out Popup_Menu);
   procedure On_Popup (Self : in out Popup_Menu; Handler : Notify_Handler);

   --  Main menu: a form's menu bar
   type Main_Menu is new Component with private;
   overriding function Class_Name (Self : Main_Menu) return String is ("TMainMenu");

   procedure Add_To
     (Self      : in out Menu_Item; Parent : in out Component'Class; Caption : String;
      Handler   : Notify_Handler := null; Short_Cut : String := ""; Name : String := "");
   --  Create in one call: an item of a menu, or of another item (a submenu).  Caption "-" is a line.

   procedure Set_Popup_Menu (Self : in out Control'Class; Value : in out Popup_Menu'Class);
   --  The right button shows it

private

   type Menu_Item is new Component with null record;
   type Popup_Menu is new Component with null record;
   type Main_Menu is new Component with null record;

end AESXCL.Menus;
