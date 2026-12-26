--  AESXCL for Ada: see aesxcl.ads
--  SPDX-License-Identifier: GPL-2.0-or-later

with Ada.Containers.Hashed_Maps;
with Ada.Containers.Indefinite_Hashed_Maps;
with Ada.Containers.Indefinite_Vectors;
with Ada.Containers.Vectors;
with Ada.Strings.Fixed;
with Ada.Strings.Hash;
with Ada.Unchecked_Conversion;
with Ada.Unchecked_Deallocation;
with AESXCL.Raw;
with AESXCL.Raw.Memory;
with System.Storage_Elements;

package body AESXCL is

   use Interfaces.C;
   use Interfaces.C.Strings;
   use type System.Address;

   package K renames Raw.Const;

   function To_Slot is new Ada.Unchecked_Conversion (System.Address, Slot_Access);
   function To_Address is new Ada.Unchecked_Conversion (Slot_Access, System.Address);
   procedure Free is new Ada.Unchecked_Deallocation (Slot, Slot_Access);
   procedure Free is new Ada.Unchecked_Deallocation (Component'Class, Component_Access);

   function To_Proc is new Ada.Unchecked_Conversion (Raw.AxNotifyEvent, Raw.AxProc);
   function To_Proc is new Ada.Unchecked_Conversion (Raw.AxKeyPressEvent, Raw.AxProc);
   function To_Proc is new Ada.Unchecked_Conversion (Raw.AxKeyEvent, Raw.AxProc);
   function To_Proc is new Ada.Unchecked_Conversion (Raw.AxMouseEvent, Raw.AxProc);
   function To_Proc is new Ada.Unchecked_Conversion (Raw.AxCloseEvent, Raw.AxProc);
   function To_Proc is new Ada.Unchecked_Conversion (Raw.AxCloseQueryEvent, Raw.AxProc);
   function To_Proc is new Ada.Unchecked_Conversion (Raw.AxDrawCellEvent, Raw.AxProc);

   function Hash (Ax : Handle) return Ada.Containers.Hash_Type is
     (Ada.Containers.Hash_Type'Mod (System.Storage_Elements."/" (System.Storage_Elements.To_Integer (Ax), 16)));

   package Object_Maps is new Ada.Containers.Hashed_Maps (Handle, Component_Access, Hash, "=");
   package Maker_Maps is new Ada.Containers.Indefinite_Hashed_Maps
     (String, Maker, Ada.Strings.Hash, "=");
   package Object_Vectors is new Ada.Containers.Vectors (Positive, Component_Access);
   package Text_Vectors is new Ada.Containers.Indefinite_Vectors (Natural, String);

   Objects : Object_Maps.Map;          --  each control's object
   Makers  : Maker_Maps.Map;
   Garbage : Object_Vectors.Vector;    --  proxies whose control is gone, while handlers run
   Depth   : Natural := 0;             --  handlers running
   Started : Boolean := False;

   Application_Task : Boolean := False;
   pragma Thread_Local_Storage (Application_Task);

   function "+" (S : chars_ptr) return String is (if S = Null_Ptr then "" else Value (S));
   function "+" (B : Boolean) return int is (if B then 1 else 0);
   function "-" (I : int) return Boolean is (I /= 0);

   procedure Freed (C : Raw.AxControl) with Convention => C;
   procedure Free_Slots (Self : in out Component'Class);
   procedure Collect;
   --  Free the garbage once no handler runs

   -----------
   -- Start --
   -----------

   procedure Start is
   begin
      if not Started then
         if Raw.ax_init (0, System.Null_Address) /= 0 then
            raise AESXCL_Error with "AESXCL did not start (no display?)";
         end if;
         Raw.ax_on_free (Freed'Access);
         Application_Task := True;
         Started := True;
      end if;
      Check_Task;
   end Start;

   procedure Check_Task is
   begin
      if not Application_Task then
         raise AESXCL_Error with "windows are only for the application's own task (AESXCL.Posting)";
      end if;
   end Check_Task;

   function H (Self : Component'Class) return Handle is
   begin
      if Self.Ax = No_Handle then
         raise AESXCL_Error with "this " & Self.Class_Name & " has no control (Create it first)";
      end if;
      Check_Task;
      return Self.Ax;
   end H;

   ----------------------------
   -- Controls and objects --
   ----------------------------

   procedure Adopt (Self : in out Component'Class; Ax : Handle) is
      C   : constant Object_Maps.Cursor := Objects.Find (Ax);
      Old : Component_Access;
   begin
      if Self.Ax /= No_Handle then
         raise AESXCL_Error with "this " & Self.Class_Name & " has its control already";
      end if;
      if Object_Maps.Has_Element (C) then
         Old := Object_Maps.Element (C);
         if not Old.Proxy then
            raise AESXCL_Error with "the control " & Old.Name & " has its object already";
         end if;
         Old.Ax := No_Handle;           --  the program's own object takes the proxy's place
         Garbage.Append (Old);
      end if;
      Self.Ax := Ax;
      Objects.Include (Ax, Self'Unchecked_Access);
      Collect;
   end Adopt;

   procedure Freed (C : Raw.AxControl) is
      P : Object_Maps.Cursor := Objects.Find (C);
      O : Component_Access;
   begin
      if Object_Maps.Has_Element (P) then
         O := Object_Maps.Element (P);
         Objects.Delete (P);
         O.Ax := No_Handle;
         if O.Proxy then
            Garbage.Append (O);         --  freed later: this may be in one of its own handlers
         end if;
      end if;
   exception
      when others => null;              --  (Storage_Error: nothing may reach C)
   end Freed;

   procedure Collect is
      O : Component_Access;
   begin
      if Depth = 0 then
         while not Garbage.Is_Empty loop
            O := Garbage.Last_Element;
            Garbage.Delete_Last;
            Free (O);
         end loop;
      end if;
   end Collect;

   procedure Free_Slots (Self : in out Component'Class) is
      S : Slot_Access;
   begin
      while Self.Slots /= null loop
         S := Self.Slots;
         Self.Slots := S.Next;
         Free (S);
      end loop;
   end Free_Slots;

   overriding procedure Finalize (Self : in out Component) is
      Ax : constant Handle := Self.Ax;
   begin
      if Ax /= No_Handle then
         Self.Ax := No_Handle;
         Objects.Exclude (Ax);
         Raw.ax_free (Ax);
      end if;
      Free_Slots (Self);
   end Finalize;

   procedure Destroy (Self : in out Component) is
      Ax : constant Handle := H (Self);
   begin
      Raw.ax_free (Ax);                 --  Freed forgets it
      if Depth = 0 then
         Free_Slots (Self);
         Collect;
      end if;
   end Destroy;

   procedure Register (Class : String; Make : Maker) is
   begin
      Makers.Include (Class, Make);
   end Register;

   function Object_Of (Ax : Handle) return Component_Access is
      C : constant Object_Maps.Cursor := Objects.Find (Ax);
      O : Component_Access;
   begin
      if Ax = No_Handle then
         return null;
      elsif Object_Maps.Has_Element (C) then
         return Object_Maps.Element (C);
      end if;
      declare
         M : constant Maker_Maps.Cursor := Makers.Find (+Raw.ax_class_name (Ax));
      begin
         if Maker_Maps.Has_Element (M) then
            O := Maker_Maps.Element (M).all;
         elsif Raw.ax_kind (Ax) >= K.AX_TIMER then
            O := new Component;
         else
            O := new Window_Control;
         end if;
      end;
      O.Proxy := True;
      O.Ax := Ax;
      Objects.Include (Ax, O);
      return O;
   end Object_Of;

   ----------------
   -- Components --
   ----------------

   function Class_Name (Self : Component) return String is
     (if Self.Ax = No_Handle then "TComponent" else +Raw.ax_class_name (Self.Ax));

   procedure Create (Self : in out Component; Parent : in out Component'Class; Name : String := "") is
      Ax : Handle;
      P  : constant Handle := H (Parent);
      Class : constant String := Component'Class (Self).Class_Name;
   begin
      if Self.Ax /= No_Handle then
         raise AESXCL_Error with "this " & Class & " has its control already";
      end if;
      Ax := Raw.ax_create_component (To_C (Class), P, To_C (Name));
      if Ax = No_Handle then
         raise AESXCL_Error with "no " & Class & " made";
      end if;
      Adopt (Self, Ax);
   end Create;

   function Is_Created (Self : Component) return Boolean is (Self.Ax /= No_Handle);

   function Name (Self : Component) return String is (+Raw.ax_name (H (Self)));

   procedure Set_Name (Self : in out Component; Value : String) is
   begin
      Raw.ax_set_name (H (Self), To_C (Value));
   end Set_Name;

   function Tag (Self : Component) return Long_Long_Integer is
     (Long_Long_Integer (Raw.ax_tag (H (Self))));

   procedure Set_Tag (Self : in out Component; Value : Long_Long_Integer) is
   begin
      Raw.ax_set_tag (H (Self), ptrdiff_t (Value));
   end Set_Tag;

   ------------
   -- Events --
   ------------

   function Shift_Of (Bits : unsigned) return Shift_State is
     ((Shift      => (Bits and K.AX_SSSHIFT) /= 0,
       Ctrl       => (Bits and K.AX_SSCTRL) /= 0,
       Alt        => (Bits and K.AX_SSALT) /= 0,
       Horizontal => (Bits and K.AX_SSHWHEEL) /= 0));

   function Button_Of (B : int) return Mouse_Button is
     (if B in -1 .. 2 then Mouse_Button'Val (B + 1) else None);

   procedure Handle_Exception (Error : Ada.Exceptions.Exception_Occurrence) is
      use Ada.Exceptions;
   begin
      if Exception_Hook /= null then
         Exception_Hook (Error);
      else
         declare
            Answer : constant int := Raw.ax_message_dlg
              (To_C (Exception_Name (Error) & ASCII.LF & Exception_Message (Error)), K.AX_MTERROR, K.AX_MBOK);
            pragma Unreferenced (Answer);
         begin
            null;
         end;
      end if;
   exception
      when others => null;              --  a handler of errors with an error of its own
   end Handle_Exception;

   --  AESXCL calls these with the slot; the slot may be gone after the handler, so what is needed is
   --  read before.  Each handles every exception: none may go through C.

   procedure Leave;
   procedure Leave is
   begin
      Depth := Depth - 1;
      Collect;
   exception
      when others => null;
   end Leave;

   procedure On_Notify (Sender : Raw.AxControl; Data : System.Address) with Convention => C;
   procedure On_Notify (Sender : Raw.AxControl; Data : System.Address) is
      pragma Unreferenced (Sender);
      S : constant Slot_Access := To_Slot (Data);
   begin
      Depth := Depth + 1;
      begin
         if S.Notify /= null then
            S.Notify (S.Owner.all);
         end if;
      exception
         when E : others => Handle_Exception (E);
      end;
      Leave;
   end On_Notify;

   procedure On_Key_Press_C
     (Sender : Raw.AxControl; Key : access Interfaces.Unsigned_32; Data : System.Address) with Convention => C;
   procedure On_Key_Press_C
     (Sender : Raw.AxControl; Key : access Interfaces.Unsigned_32; Data : System.Address)
   is
      pragma Unreferenced (Sender);
      use type Interfaces.Unsigned_32;
      S : constant Slot_Access := To_Slot (Data);
      C : Wide_Wide_Character;
   begin
      Depth := Depth + 1;
      begin
         if S.Key_Press /= null and then Key.all <= 16#10_FFFF# then
            C := Wide_Wide_Character'Val (Key.all);
            S.Key_Press (S.Owner.all, C);
            Key.all := Wide_Wide_Character'Pos (C);
         end if;
      exception
         when E : others => Handle_Exception (E);
      end;
      Leave;
   end On_Key_Press_C;

   procedure On_Key_C
     (Sender : Raw.AxControl; Key : access Interfaces.Unsigned_16; Shift : unsigned; Data : System.Address)
     with Convention => C;
   procedure On_Key_C
     (Sender : Raw.AxControl; Key : access Interfaces.Unsigned_16; Shift : unsigned; Data : System.Address)
   is
      pragma Unreferenced (Sender);
      S : constant Slot_Access := To_Slot (Data);
      C : Key_Code := Key_Code (Key.all);
   begin
      Depth := Depth + 1;
      begin
         if S.Key /= null then
            S.Key (S.Owner.all, C, Shift_Of (Shift));
            Key.all := Interfaces.Unsigned_16 (C);
         end if;
      exception
         when E : others => Handle_Exception (E);
      end;
      Leave;
   end On_Key_C;

   procedure On_Mouse_C
     (Sender : Raw.AxControl; Button : int; Shift : unsigned; X, Y : int; Data : System.Address)
     with Convention => C;
   procedure On_Mouse_C
     (Sender : Raw.AxControl; Button : int; Shift : unsigned; X, Y : int; Data : System.Address)
   is
      pragma Unreferenced (Sender);
      S : constant Slot_Access := To_Slot (Data);
   begin
      Depth := Depth + 1;
      begin
         if S.Mouse /= null then
            S.Mouse (S.Owner.all, Button_Of (Button), Shift_Of (Shift), Integer (X), Integer (Y));
         end if;
      exception
         when E : others => Handle_Exception (E);
      end;
      Leave;
   end On_Mouse_C;

   procedure On_Wheel_C
     (Sender : Raw.AxControl; Shift : unsigned; Lines, X, Y : int; Handled : access int; Data : System.Address)
     with Convention => C;
   procedure On_Wheel_C
     (Sender : Raw.AxControl; Shift : unsigned; Lines, X, Y : int; Handled : access int; Data : System.Address)
   is
      pragma Unreferenced (Sender);
      S : constant Slot_Access := To_Slot (Data);
      D : Boolean := Handled.all /= 0;
   begin
      Depth := Depth + 1;
      begin
         if S.Wheel /= null then
            S.Wheel (S.Owner.all, Shift_Of (Shift), Integer (Lines), Integer (X), Integer (Y), D);
            Handled.all := +D;
         end if;
      exception
         when E : others => Handle_Exception (E);
      end;
      Leave;
   end On_Wheel_C;

   procedure On_Close_C (Sender : Raw.AxControl; Action : access int; Data : System.Address)
     with Convention => C;
   procedure On_Close_C (Sender : Raw.AxControl; Action : access int; Data : System.Address) is
      pragma Unreferenced (Sender);
      S : constant Slot_Access := To_Slot (Data);
      A : Close_Action := Close_Action'Val (Action.all);
   begin
      Depth := Depth + 1;
      begin
         if S.Close /= null then
            S.Close (S.Owner.all, A);
            Action.all := Close_Action'Pos (A);
         end if;
      exception
         when E : others => Handle_Exception (E);
      end;
      Leave;
   end On_Close_C;

   procedure On_Close_Query_C (Sender : Raw.AxControl; Can_Close : access int; Data : System.Address)
     with Convention => C;
   procedure On_Close_Query_C (Sender : Raw.AxControl; Can_Close : access int; Data : System.Address) is
      pragma Unreferenced (Sender);
      S : constant Slot_Access := To_Slot (Data);
      B : Boolean := Can_Close.all /= 0;
   begin
      Depth := Depth + 1;
      begin
         if S.Close_Query /= null then
            S.Close_Query (S.Owner.all, B);
            Can_Close.all := +B;
         end if;
      exception
         when E : others => Handle_Exception (E);
      end;
      Leave;
   end On_Close_Query_C;

   procedure On_Draw_Cell_C
     (Sender : Raw.AxControl; Col, Row, X1, Y1, X2, Y2, State : int; Data : System.Address)
     with Convention => C;
   procedure On_Draw_Cell_C
     (Sender : Raw.AxControl; Col, Row, X1, Y1, X2, Y2, State : int; Data : System.Address)
   is
      pragma Unreferenced (Sender);
      S : constant Slot_Access := To_Slot (Data);
      B : constant unsigned := unsigned (State);
   begin
      Depth := Depth + 1;
      begin
         if S.Draw_Cell /= null then
            S.Draw_Cell
              (S.Owner.all, Integer (Col), Integer (Row),
               (Integer (X1), Integer (Y1), Integer (X2), Integer (Y2)),
               (Selected => (B and K.AX_GDSELECTED) /= 0, Focused => (B and K.AX_GDFOCUSED) /= 0,
                Fixed    => (B and K.AX_GDFIXED) /= 0));
         end if;
      exception
         when E : others => Handle_Exception (E);
      end;
      Leave;
   end On_Draw_Cell_C;

   function Slot_For (Self : in out Component'Class; Event : Event_Id) return Slot_Access;
   function Slot_For (Self : in out Component'Class; Event : Event_Id) return Slot_Access is
      S : Slot_Access := Self.Slots;
   begin
      while S /= null and then S.Event /= Event loop
         S := S.Next;
      end loop;
      if S = null then
         S := new Slot;
         S.Owner := Self'Unchecked_Access;
         S.Event := Event;
         S.Next := Self.Slots;
         Self.Slots := S;
      end if;
      return S;
   end Slot_For;

   function Event_Name (E : Event_Id) return String is
     (case E is
         when Click_Event           => "OnClick",
         when Dbl_Click_Event       => "OnDblClick",
         when Change_Event          => "OnChange",
         when Enter_Event           => "OnEnter",
         when Exit_Event            => "OnExit",
         when Resize_Event          => "OnResize",
         when Show_Event            => "OnShow",
         when Hide_Event            => "OnHide",
         when Timer_Event           => "OnTimer",
         when Select_Event          => "OnSelect",
         when Drop_Down_Event       => "OnDropDown",
         when Close_Up_Event        => "OnCloseUp",
         when Click_Check_Event     => "OnClickCheck",
         when Scroll_Event          => "OnScroll",
         when Popup_Event           => "OnPopup",
         when Moved_Event           => "OnMoved",
         when Column_Click_Event    => "OnColumnClick",
         when Section_Resize_Event  => "OnSectionResize",
         when Expanded_Event        => "OnExpanded",
         when Collapsed_Event       => "OnCollapsed",
         when Find_Event            => "OnFind",
         when Replace_Event         => "OnReplace",
         when Execute_Event         => "OnExecute",
         when Update_Event          => "OnUpdate",
         when Paint_Event           => "OnPaint",
         when Activate_Event        => "OnActivate",
         when Deactivate_Event      => "OnDeactivate",
         when Language_Change_Event => "OnLanguageChange",
         when Key_Press_Event       => "OnKeyPress",
         when Key_Down_Event        => "OnKeyDown",
         when Key_Up_Event          => "OnKeyUp",
         when Mouse_Down_Event      => "OnMouseDown",
         when Mouse_Move_Event      => "OnMouseMove",
         when Mouse_Up_Event        => "OnMouseUp",
         when Mouse_Over_Event      => "OnMouseOver",
         when Mouse_Wheel_Event     => "OnMouseWheel",
         when Close_Event           => "OnClose",
         when Close_Query_Event     => "OnCloseQuery",
         when Draw_Cell_Event       => "OnDrawCell");

   procedure Connect (Self : in out Component'Class; S : Slot_Access; Proc : Raw.AxProc);
   procedure Connect (Self : in out Component'Class; S : Slot_Access; Proc : Raw.AxProc) is
      Name : constant String := Event_Name (S.Event);
   begin
      if Raw.ax_on_event (H (Self), To_C (Name), Proc, To_Address (S)) = 0 then
         raise AESXCL_Error with "no event " & Name;
      end if;
   end Connect;

   procedure Set_Handler (Self : in out Component'Class; Event : Notify_Event_Id; Handler : Notify_Handler) is
      Ax : constant Handle := H (Self) with Unreferenced;
      S  : constant Slot_Access := Slot_For (Self, Event);
   begin
      S.Notify := Handler;
      Connect (Self, S, (if Handler = null then null else To_Proc (On_Notify'Access)));
   end Set_Handler;

   procedure Set_Handler (Self : in out Component'Class; Event : Mouse_Event_Id; Handler : Mouse_Handler) is
      Ax : constant Handle := H (Self);
      S  : constant Slot_Access := Slot_For (Self, Event);
   begin
      S.Mouse := Handler;
      if Event = Mouse_Over_Event then
         Raw.ax_on_mouse_over (Ax, (if Handler = null then null else On_Mouse_C'Access), To_Address (S));
      else
         Connect (Self, S, (if Handler = null then null else To_Proc (On_Mouse_C'Access)));
      end if;
   end Set_Handler;

   procedure Set_Handler (Self : in out Component'Class; Handler : Key_Press_Handler) is
      Ax : constant Handle := H (Self) with Unreferenced;
      S  : constant Slot_Access := Slot_For (Self, Key_Press_Event);
   begin
      S.Key_Press := Handler;
      Connect (Self, S, (if Handler = null then null else To_Proc (On_Key_Press_C'Access)));
   end Set_Handler;

   procedure Set_Handler (Self : in out Component'Class; Event : Key_Event_Id; Handler : Key_Handler) is
      Ax : constant Handle := H (Self) with Unreferenced;
      S  : constant Slot_Access := Slot_For (Self, Event);
   begin
      S.Key := Handler;
      Connect (Self, S, (if Handler = null then null else To_Proc (On_Key_C'Access)));
   end Set_Handler;

   procedure Set_Handler (Self : in out Component'Class; Handler : Key_Handler) is
   begin
      Set_Handler (Self, Key_Down_Event, Handler);
   end Set_Handler;

   procedure Set_Handler (Self : in out Component'Class; Handler : Wheel_Handler) is
      Ax : constant Handle := H (Self);
      S  : constant Slot_Access := Slot_For (Self, Mouse_Wheel_Event);
   begin
      S.Wheel := Handler;
      Raw.ax_on_mouse_wheel (Ax, (if Handler = null then null else On_Wheel_C'Access), To_Address (S));
   end Set_Handler;

   procedure Set_Handler (Self : in out Component'Class; Handler : Close_Handler) is
      Ax : constant Handle := H (Self) with Unreferenced;
      S  : constant Slot_Access := Slot_For (Self, Close_Event);
   begin
      S.Close := Handler;
      Connect (Self, S, (if Handler = null then null else To_Proc (Raw.AxCloseEvent'(On_Close_C'Access))));
   end Set_Handler;

   procedure Set_Handler (Self : in out Component'Class; Handler : Close_Query_Handler) is
      Ax : constant Handle := H (Self) with Unreferenced;
      S  : constant Slot_Access := Slot_For (Self, Close_Query_Event);
   begin
      S.Close_Query := Handler;
      Connect (Self, S, (if Handler = null then null else To_Proc (Raw.AxCloseQueryEvent'(On_Close_Query_C'Access))));
   end Set_Handler;

   procedure Set_Handler (Self : in out Component'Class; Handler : Draw_Cell_Handler) is
      Ax : constant Handle := H (Self) with Unreferenced;
      S  : constant Slot_Access := Slot_For (Self, Draw_Cell_Event);
   begin
      S.Draw_Cell := Handler;
      Connect (Self, S, (if Handler = null then null else To_Proc (On_Draw_Cell_C'Access)));
   end Set_Handler;

   --------------
   -- Controls --
   --------------

   procedure Create
     (Self : in out Control; Parent : in out Component'Class;
      Left, Top, Width, Height : Integer; Caption : String := ""; Name : String := "") is
   begin
      Control'Class (Self).Create (Parent, Name);
      Raw.ax_set_bounds (Self.Ax, int (Left), int (Top), int (Width), int (Height));
      if Caption /= "" then
         Raw.ax_set_caption (Self.Ax, To_C (Caption));
      end if;
   end Create;

   function Left (Self : Control) return Integer is (Integer (Raw.ax_left (H (Self))));
   function Top (Self : Control) return Integer is (Integer (Raw.ax_top (H (Self))));
   function Width (Self : Control) return Integer is (Integer (Raw.ax_width (H (Self))));
   function Height (Self : Control) return Integer is (Integer (Raw.ax_height (H (Self))));
   function Client_Width (Self : Control) return Integer is (Integer (Raw.ax_client_width (H (Self))));
   function Client_Height (Self : Control) return Integer is (Integer (Raw.ax_client_height (H (Self))));

   procedure Set_Left (Self : in out Control; Value : Integer) is
   begin
      Raw.ax_set_left (H (Self), int (Value));
   end Set_Left;

   procedure Set_Top (Self : in out Control; Value : Integer) is
   begin
      Raw.ax_set_top (H (Self), int (Value));
   end Set_Top;

   procedure Set_Width (Self : in out Control; Value : Integer) is
   begin
      Raw.ax_set_width (H (Self), int (Value));
   end Set_Width;

   procedure Set_Height (Self : in out Control; Value : Integer) is
   begin
      Raw.ax_set_height (H (Self), int (Value));
   end Set_Height;

   procedure Set_Bounds (Self : in out Control; Left, Top, Width, Height : Integer) is
   begin
      Raw.ax_set_bounds (H (Self), int (Left), int (Top), int (Width), int (Height));
   end Set_Bounds;

   procedure Set_Client_Size (Self : in out Control; Width, Height : Integer) is
   begin
      Raw.ax_set_client_size (H (Self), int (Width), int (Height));
   end Set_Client_Size;

   function Align (Self : Control) return Align_Mode is (Align_Mode'Val (Raw.ax_align (H (Self))));

   procedure Set_Align (Self : in out Control; Value : Align_Mode) is
   begin
      Raw.ax_set_align (H (Self), Align_Mode'Pos (Value));
   end Set_Align;

   function Anchors (Self : Control) return Anchor_Set is
      Bits : constant unsigned := unsigned (Raw.ax_anchors (H (Self)));
   begin
      return S : Anchor_Set do
         for A in Anchor loop
            S (A) := (Bits and 2 ** Anchor'Pos (A)) /= 0;
         end loop;
      end return;
   end Anchors;

   procedure Set_Anchors (Self : in out Control; Value : Anchor_Set) is
      Bits : int := 0;
   begin
      for A in Anchor loop
         Bits := Bits + (if Value (A) then 2 ** Anchor'Pos (A) else 0);
      end loop;
      Raw.ax_set_anchors (H (Self), Bits);
   end Set_Anchors;

   function Caption (Self : Control) return String is (+Raw.ax_caption (H (Self)));
   function Text (Self : Control) return String is (+Raw.ax_text (H (Self)));
   function Hint (Self : Control) return String is (+Raw.ax_hint (H (Self)));

   procedure Set_Caption (Self : in out Control; Value : String) is
   begin
      Raw.ax_set_caption (H (Self), To_C (Value));
   end Set_Caption;

   procedure Set_Text (Self : in out Control; Value : String) is
   begin
      Raw.ax_set_text (H (Self), To_C (Value));
   end Set_Text;

   procedure Set_Hint (Self : in out Control; Value : String) is
   begin
      Raw.ax_set_hint (H (Self), To_C (Value));
   end Set_Hint;

   function Enabled (Self : Control) return Boolean is (-Raw.ax_enabled (H (Self)));
   function Visible (Self : Control) return Boolean is (-Raw.ax_visible (H (Self)));

   procedure Set_Enabled (Self : in out Control; Value : Boolean) is
   begin
      Raw.ax_set_enabled (H (Self), +Value);
   end Set_Enabled;

   procedure Set_Visible (Self : in out Control; Value : Boolean) is
   begin
      Raw.ax_set_visible (H (Self), +Value);
   end Set_Visible;

   procedure Show (Self : in out Control) is
   begin
      Raw.ax_show (H (Self));
   end Show;

   procedure Hide (Self : in out Control) is
   begin
      Raw.ax_hide (H (Self));
   end Hide;

   procedure Repaint (Self : in out Control) is
   begin
      Raw.ax_repaint (H (Self));
   end Repaint;

   procedure Begin_Update (Self : in out Control) is
   begin
      Raw.ax_begin_update (H (Self));
   end Begin_Update;

   procedure End_Update (Self : in out Control) is
   begin
      Raw.ax_end_update (H (Self));
   end End_Update;

   procedure Set_Parent (Self : in out Control; Parent : in out Component'Class) is
   begin
      Raw.ax_set_parent (H (Self), H (Parent));
   end Set_Parent;

   function Ground (Self : Control) return Color is (Color (Raw.ax_color (H (Self))));

   procedure Set_Ground (Self : in out Control; Value : Color) is
   begin
      Raw.ax_set_color (H (Self), Interfaces.Unsigned_32 (Value));
   end Set_Ground;

   function Font_Name (Self : Control) return String is (+Raw.ax_font_name (H (Self)));
   function Font_Size (Self : Control) return Natural is (Natural (Raw.ax_font_size (H (Self))));
   function Font_Color (Self : Control) return Color is (Color (Raw.ax_font_color (H (Self))));

   function Font_Style_Of (Self : Control) return Font_Styles is
      Bits : constant unsigned := unsigned (Raw.ax_font_style (H (Self)));
   begin
      return S : Font_Styles do
         for F in Font_Style loop
            S (F) := (Bits and 2 ** Font_Style'Pos (F)) /= 0;
         end loop;
      end return;
   end Font_Style_Of;

   procedure Set_Font
     (Self : in out Control; Name : String := ""; Size : Natural := 0; Style : Font_Styles := Plain)
   is
      Ax   : constant Handle := H (Self);
      Bits : int := 0;
      Text : chars_ptr := (if Name = "" then Null_Ptr else New_String (Name));
   begin
      for F in Font_Style loop
         Bits := Bits + (if Style (F) then 2 ** Font_Style'Pos (F) else 0);
      end loop;
      Raw.ax_set_font (Ax, Text, int (Size), Bits);
      Free (Text);
   end Set_Font;

   procedure Set_Font_Color (Self : in out Control; Value : Color) is
   begin
      Raw.ax_set_font_color (H (Self), Interfaces.Unsigned_32 (Value));
   end Set_Font_Color;

   procedure On_Click (Self : in out Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Click_Event, Handler);
   end On_Click;

   procedure On_Dbl_Click (Self : in out Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Dbl_Click_Event, Handler);
   end On_Dbl_Click;

   procedure On_Change (Self : in out Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Change_Event, Handler);
   end On_Change;

   procedure On_Resize (Self : in out Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Resize_Event, Handler);
   end On_Resize;

   procedure On_Paint (Self : in out Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Paint_Event, Handler);
   end On_Paint;

   procedure On_Mouse_Down (Self : in out Control; Handler : Mouse_Handler) is
   begin
      Set_Handler (Self, Mouse_Down_Event, Handler);
   end On_Mouse_Down;

   procedure On_Mouse_Move (Self : in out Control; Handler : Mouse_Handler) is
   begin
      Set_Handler (Self, Mouse_Move_Event, Handler);
   end On_Mouse_Move;

   procedure On_Mouse_Up (Self : in out Control; Handler : Mouse_Handler) is
   begin
      Set_Handler (Self, Mouse_Up_Event, Handler);
   end On_Mouse_Up;

   procedure On_Mouse_Over (Self : in out Control; Handler : Mouse_Handler) is
   begin
      Set_Handler (Self, Mouse_Over_Event, Handler);
   end On_Mouse_Over;

   procedure On_Mouse_Wheel (Self : in out Control; Handler : Wheel_Handler) is
   begin
      Set_Handler (Self, Handler);
   end On_Mouse_Wheel;

   ---------------------
   -- Window controls --
   ---------------------

   function Tab_Order (Self : Window_Control) return Integer is (Integer (Raw.ax_tab_order (H (Self))));
   function Tab_Stop (Self : Window_Control) return Boolean is (-Raw.ax_tab_stop (H (Self)));
   function Focused (Self : Window_Control) return Boolean is (-Raw.ax_focused (H (Self)));
   function Can_Focus (Self : Window_Control) return Boolean is (-Raw.ax_can_focus (H (Self)));

   procedure Set_Tab_Order (Self : in out Window_Control; Value : Integer) is
   begin
      Raw.ax_set_tab_order (H (Self), int (Value));
   end Set_Tab_Order;

   procedure Set_Tab_Stop (Self : in out Window_Control; Value : Boolean) is
   begin
      Raw.ax_set_tab_stop (H (Self), +Value);
   end Set_Tab_Stop;

   procedure Set_Focus (Self : in out Window_Control) is
   begin
      Raw.ax_set_focus (H (Self));
   end Set_Focus;

   procedure On_Enter (Self : in out Window_Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Enter_Event, Handler);
   end On_Enter;

   procedure On_Exit (Self : in out Window_Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Exit_Event, Handler);
   end On_Exit;

   procedure On_Key_Press (Self : in out Window_Control; Handler : Key_Press_Handler) is
   begin
      Set_Handler (Self, Handler);
   end On_Key_Press;

   procedure On_Key_Down (Self : in out Window_Control; Handler : Key_Handler) is
   begin
      Set_Handler (Self, Handler);
   end On_Key_Down;

   procedure On_Key_Up (Self : in out Window_Control; Handler : Key_Handler) is
   begin
      Set_Handler (Self, Key_Up_Event, Handler);
   end On_Key_Up;

   -----------
   -- Lists --
   -----------

   --  AESXCL's list calls for the components that have them; for the others the member's text, a line
   --  an item (as aesxcl\cpp\ax_vcl.cpp's TStrings).

   function List_Of (Self : Component'Class; Member : String) return Item_List is
      Ax   : constant Handle := H (Self);
      Kind : constant int := Raw.ax_kind (Ax);
   begin
      return (Ax     => Ax,
              Member => SU.To_Unbounded_String (Member),
              Direct => Member in "Items" | "Lines" | "Tabs"
                and then Kind in K.AX_LISTBOX | K.AX_CHECKLISTBOX | K.AX_COMBOBOX | K.AX_COLORBOX
                               | K.AX_MEMO | K.AX_TABCONTROL | K.AX_LISTVIEW);
   end List_Of;

   function Lines_Of (List : Item_List) return Text_Vectors.Vector;
   procedure Set_Lines (List : Item_List; Lines : Text_Vectors.Vector);
   procedure Check_Index (List : Item_List; Index : Integer; Last : Integer);

   function Lines_Of (List : Item_List) return Text_Vectors.Vector is
      T : constant String := Get_Text (Object_Of (List.Ax).all, SU.To_String (List.Member));
      F : Positive := T'First;
      E : Natural;
      V : Text_Vectors.Vector;
   begin
      while F <= T'Last loop
         E := Ada.Strings.Fixed.Index (T, [ASCII.LF], F);
         E := (if E = 0 then T'Last + 1 else E);
         V.Append (T (F .. E - 1));
         F := E + 1;
      end loop;
      return V;
   end Lines_Of;

   procedure Set_Lines (List : Item_List; Lines : Text_Vectors.Vector) is
      T : SU.Unbounded_String;
   begin
      for I in Lines.First_Index .. Lines.Last_Index loop
         SU.Append (T, (if I = 0 then "" else [ASCII.LF]) & Lines (I));
      end loop;
      Set_Member (Object_Of (List.Ax).all, SU.To_String (List.Member), Arg (SU.To_String (T)));
   end Set_Lines;

   procedure Check_Index (List : Item_List; Index : Integer; Last : Integer) is
   begin
      if Index not in 0 .. Last then
         raise Constraint_Error with
           SU.To_String (List.Member) & ": no item" & Index'Image & " (the last is" & Last'Image & ")";
      end if;
   end Check_Index;

   function Count (List : Item_List) return Natural is
   begin
      Check_Task;
      return (if List.Direct then Natural (Raw.ax_items_count (List.Ax)) else Natural (Lines_Of (List).Length));
   end Count;

   function Item (List : Item_List; Index : Integer) return String is
   begin
      Check_Index (List, Index, List.Count - 1);
      return (if List.Direct then +Raw.ax_item (List.Ax, int (Index)) else Lines_Of (List) (Index));
   end Item;

   function Index_Of (List : Item_List; Value : String) return Integer is
   begin
      Check_Task;
      return (if List.Direct then Integer (Raw.ax_items_index_of (List.Ax, To_C (Value)))
              else Integer (Lines_Of (List).Find_Index (Value)));
   end Index_Of;

   function Text (List : Item_List) return String is
      T : SU.Unbounded_String;
   begin
      Check_Task;
      if not List.Direct then
         return Get_Text (Object_Of (List.Ax).all, SU.To_String (List.Member));
      elsif Raw.ax_kind (List.Ax) = K.AX_MEMO then
         return +Raw.ax_text (List.Ax);
      end if;
      for I in 0 .. List.Count - 1 loop
         SU.Append (T, List.Item (I) & ASCII.LF);
      end loop;
      return SU.To_String (T);
   end Text;

   function Add (List : Item_List; Value : String) return Integer is
   begin
      Check_Task;
      if List.Direct then
         return Integer (Raw.ax_items_add (List.Ax, To_C (Value)));
      end if;
      declare
         V : Text_Vectors.Vector := Lines_Of (List);
      begin
         V.Append (Value);
         Set_Lines (List, V);
         return V.Last_Index;
      end;
   end Add;

   procedure Add (List : Item_List; Value : String) is
      Where : constant Integer := List.Add (Value) with Unreferenced;
   begin
      null;
   end Add;

   procedure Insert (List : Item_List; Index : Integer; Value : String) is
   begin
      Check_Index (List, Index, List.Count);
      if List.Direct then
         Raw.ax_items_insert (List.Ax, int (Index), To_C (Value));
      else
         declare
            V : Text_Vectors.Vector := Lines_Of (List);
         begin
            V.Insert (Before => Index, New_Item => Value);
            Set_Lines (List, V);
         end;
      end if;
   end Insert;

   procedure Set_Item (List : Item_List; Index : Integer; Value : String) is
   begin
      Check_Index (List, Index, List.Count - 1);
      if List.Direct then
         Raw.ax_set_item (List.Ax, int (Index), To_C (Value));
      else
         declare
            V : Text_Vectors.Vector := Lines_Of (List);
         begin
            V.Replace_Element (Index, Value);
            Set_Lines (List, V);
         end;
      end if;
   end Set_Item;

   procedure Delete (List : Item_List; Index : Integer) is
   begin
      Check_Index (List, Index, List.Count - 1);
      if List.Direct then
         Raw.ax_items_delete (List.Ax, int (Index));
      else
         declare
            V : Text_Vectors.Vector := Lines_Of (List);
         begin
            V.Delete (Index);
            Set_Lines (List, V);
         end;
      end if;
   end Delete;

   procedure Clear (List : Item_List) is
   begin
      Check_Task;
      if List.Direct then
         Raw.ax_items_clear (List.Ax);
      else
         Set_Lines (List, Text_Vectors.Empty_Vector);
      end if;
   end Clear;

   procedure Set_Text (List : Item_List; Value : String) is
   begin
      Check_Task;
      if not List.Direct then
         Set_Member (Object_Of (List.Ax).all, SU.To_String (List.Member), Arg (Value));
      elsif Raw.ax_kind (List.Ax) = K.AX_MEMO then
         Raw.ax_set_text (List.Ax, To_C (Value));
      else
         Raw.ax_set_items_text (List.Ax, To_C (Value));
      end if;
   end Set_Text;

   -----------
   -- Parts --
   -----------

   function Part_Of (Self : Component'Class; Prefix : String) return Part is
     (Owner => Object_Of (H (Self)), Prefix => SU.To_Unbounded_String (Prefix & "."));

   function M (P : Part; Name : String) return String is (SU.To_String (P.Prefix) & Name);

   function Get_Color (P : Part) return Color is (Get_Color (P.Owner.all, M (P, "Color")));
   function Width (P : Part) return Integer is (Get_Integer (P.Owner.all, M (P, "Width")));
   function Name (P : Part) return String is (Get_Text (P.Owner.all, M (P, "Name")));
   function Caption (P : Part) return String is (Get_Text (P.Owner.all, M (P, "Caption")));
   function Size (P : Part) return Integer is (Get_Integer (P.Owner.all, M (P, "Size")));

   function Style (P : Part) return Font_Styles is
     [Bold      => Get_Boolean (P.Owner.all, M (P, "Bold")),
      Italic    => Get_Boolean (P.Owner.all, M (P, "Italic")),
      Underline => Get_Boolean (P.Owner.all, M (P, "Underline")),
      Strikeout => Get_Boolean (P.Owner.all, M (P, "StrikeOut"))];

   procedure Set_Color (P : Part; Value : Color) is
   begin
      Set_Color_Member (P.Owner.all, M (P, "Color"), Value);
   end Set_Color;

   procedure Set_Width (P : Part; Value : Integer) is
   begin
      Set_Member (P.Owner.all, M (P, "Width"), Arg (Value));
   end Set_Width;

   procedure Set_Name (P : Part; Value : String) is
   begin
      Set_Member (P.Owner.all, M (P, "Name"), Arg (Value));
   end Set_Name;

   procedure Set_Caption (P : Part; Value : String) is
   begin
      Set_Member (P.Owner.all, M (P, "Caption"), Arg (Value));
   end Set_Caption;

   procedure Set_Size (P : Part; Value : Integer) is
   begin
      Set_Member (P.Owner.all, M (P, "Size"), Arg (Value));
   end Set_Size;

   procedure Set_Style (P : Part; Value : Font_Styles) is
   begin
      Set_Member (P.Owner.all, M (P, "Bold"), Arg (Value (Bold)));
      Set_Member (P.Owner.all, M (P, "Italic"), Arg (Value (Italic)));
      Set_Member (P.Owner.all, M (P, "Underline"), Arg (Value (Underline)));
      Set_Member (P.Owner.all, M (P, "StrikeOut"), Arg (Value (Strikeout)));
   end Set_Style;

   ---------------------
   -- Members by name --
   ---------------------

   function Arg (Value : String) return Argument is
     (Kind => Text_Argument, S => SU.To_Unbounded_String (Value), others => <>);
   function Arg (Value : Integer) return Argument is
     (Integer_Argument, Long_Long_Integer (Value), Long_Float (Value), others => <>);
   function Arg (Value : Long_Float) return Argument is
     (Real_Argument, Long_Long_Integer (Value), Value, others => <>);
   function Arg (Value : Boolean) return Argument is
     (Boolean_Argument, Boolean'Pos (Value), (if Value then 1.0 else 0.0), others => <>);

   type Value_Array is array (Positive range <>) of aliased Raw.AxValue with Convention => C;

   type C_Values (Last : Natural) is new Ada.Finalization.Limited_Controlled with record
      V : aliased Value_Array (1 .. Last);
   end record;
   overriding procedure Finalize (C : in out C_Values);
   overriding procedure Finalize (C : in out C_Values) is
   begin
      for V of C.V loop
         Free (V.s);
      end loop;
   end Finalize;

   function To_C_Values (Args : Argument_List) return C_Values;
   function To_C_Values (Args : Argument_List) return C_Values is
   begin
      return C : C_Values (Args'Length) do
         for V of C.V loop
            V.s := Null_Ptr;
         end loop;
         for I in Args'Range loop
            declare
               A : Argument renames Args (I);
               V : Raw.AxValue renames C.V (I - Args'First + 1);
            begin
               V.i := Interfaces.Integer_64 (A.I);
               V.r := double (A.R);
               case A.Kind is
                  when Text_Argument =>
                     V.type_C := K.AXV_STR;
                     V.s := New_String (SU.To_String (A.S));
                  when Integer_Argument => V.type_C := K.AXV_INT;
                  when Real_Argument    => V.type_C := K.AXV_REAL;
                  when Boolean_Argument => V.type_C := K.AXV_BOOL;
               end case;
            end;
         end loop;
      end return;
   end To_C_Values;

   procedure Check (Self : Component'Class; Member : String; Code : int);
   procedure Check (Self : Component'Class; Member : String; Code : int) is
      Where : constant String := Self.Class_Name & "." & Member;
   begin
      case Code is
         when K.AX_MEMBER_OK | K.AX_MEMBER_KEPT => null;
         when K.AX_MEMBER_BADINDEX => raise Constraint_Error with Where & ": no such index";
         when K.AX_MEMBER_NONE     => raise AESXCL_Error with Where & ": no such member";
         when K.AX_MEMBER_BADVALUE => raise AESXCL_Error with Where & ": not a value for it";
         when K.AX_MEMBER_READONLY => raise AESXCL_Error with Where & ": cannot be set";
         when K.AX_MEMBER_NOTNOW   => raise AESXCL_Error with Where & ": not at this time";
         when others               => raise AESXCL_Error with Where & ": error" & Code'Image;
      end case;
   end Check;

   function Get (Self : Component'Class; Member : String; Args : Argument_List) return Raw.AxValue;
   function Get (Self : Component'Class; Member : String; Args : Argument_List) return Raw.AxValue is
      A : constant C_Values := To_C_Values (Args);
      R : aliased Raw.AxValue := (K.AXV_NONE, 0, 0.0, Null_Ptr);
   begin
      Check (Self, Member, Raw.ax_member_get (H (Self), To_C (Member), A.V'Address, Args'Length, R'Access));
      return R;
   end Get;

   function Do_Call (Self : Component'Class; Member : String; Args : Argument_List) return Raw.AxValue;
   function Do_Call (Self : Component'Class; Member : String; Args : Argument_List) return Raw.AxValue is
      A : constant C_Values := To_C_Values (Args);
      R : aliased Raw.AxValue := (K.AXV_NONE, 0, 0.0, Null_Ptr);
   begin
      Check (Self, Member, Raw.ax_member_call (H (Self), To_C (Member), A.V'Address, Args'Length, R'Access));
      return R;
   end Do_Call;

   function Image (V : Long_Long_Integer) return String is
     (Ada.Strings.Fixed.Trim (V'Image, Ada.Strings.Left));

   function Text_Of (V : Raw.AxValue) return String is
     (case V.type_C is
         when K.AXV_STR  => +V.s,
         when K.AXV_BOOL => (if Interfaces."/=" (V.i, 0) then "True" else "False"),
         when K.AXV_REAL =>
           (if Long_Float (V.r) = Long_Float'Rounding (Long_Float (V.r)) and then abs V.r < 1.0E15
            then Image (Long_Long_Integer (V.r))
            else Ada.Strings.Fixed.Trim (Long_Float (V.r)'Image, Ada.Strings.Left)),
         when others     => Image (Long_Long_Integer (V.i)));

   function Real_Of (V : Raw.AxValue) return Long_Float is
     (case V.type_C is
         when K.AXV_REAL => Long_Float (V.r),
         when K.AXV_STR  => (if +V.s = "" then 0.0 else Long_Float'Value (+V.s)),
         when others     => Long_Float (V.i));

   function Integer_Of (V : Raw.AxValue) return Integer is
     (if V.type_C in K.AXV_REAL | K.AXV_STR then Integer (Real_Of (V)) else Integer (V.i));

   function Get_Text
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return String is
     (Text_Of (Get (Self, Member, Args)));
   function Get_Integer
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return Integer is
     (Integer_Of (Get (Self, Member, Args)));
   function Get_Real
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return Long_Float is
     (Real_Of (Get (Self, Member, Args)));
   function Get_Boolean
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return Boolean is
     (Integer_Of (Get (Self, Member, Args)) /= 0);

   --  The members' colours are Delphi's: 16#BBGGRR#, the system's 16#FF0000nn#, clNone 16#1FFFFFFF#

   function Swap (C : Interfaces.Unsigned_32) return Interfaces.Unsigned_32;
   function Swap (C : Interfaces.Unsigned_32) return Interfaces.Unsigned_32 is
      use Interfaces;
   begin
      return Shift_Left (C and 16#FF#, 16) or (C and 16#FF00#) or (Shift_Right (C, 16) and 16#FF#);
   end Swap;

   function To_Delphi (C : Color) return Interfaces.Unsigned_32 is
     (case C is
         when Window_Color           => 16#FF00_0005#,
         when Window_Text_Color      => 16#FF00_0008#,
         when Button_Face_Color      => 16#FF00_000F#,
         when Highlight_Color        => 16#FF00_000D#,
         when Accent_Color           => 16#FF00_001A#,
         when Button_Shadow_Color    => 16#FF00_0010#,
         when Button_Highlight_Color => 16#FF00_0014#,
         when Gray_Text_Color        => 16#FF00_0011#,
         when Theme_Color            => 16#1FFF_FFFF#,
         when others                 => Swap (Interfaces.Unsigned_32 (C)));

   function From_Delphi (C : Interfaces.Unsigned_32) return Color is
     (case C is
         when 0 .. 16#FF_FFFF# => Color (Swap (C)),
         when 16#FF00_0005#    => Window_Color,
         when 16#FF00_0008#    => Window_Text_Color,
         when 16#FF00_000F#    => Button_Face_Color,
         when 16#FF00_000D#    => Highlight_Color,
         when 16#FF00_001A#    => Accent_Color,
         when 16#FF00_0010#    => Button_Shadow_Color,
         when 16#FF00_0014#    => Button_Highlight_Color,
         when 16#FF00_0011#    => Gray_Text_Color,
         when others           => Theme_Color);

   function Get_Color
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return Color
   is
      V : constant Raw.AxValue := Get (Self, Member, Args);
   begin
      if V.type_C = K.AXV_STR then      --  "#RRGGBB", or none
         declare
            S : constant String := +V.s;
         begin
            return (if S'Length = 7 and then S (S'First) = '#'
                    then Color'Value ("16#" & S (S'First + 1 .. S'Last) & "#") else Theme_Color);
         end;
      end if;
      return From_Delphi (Interfaces.Unsigned_32'Mod (V.i));
   end Get_Color;

   procedure Set (Self : Component'Class; Member : String; Value : in out Raw.AxValue; Args : Argument_List);
   procedure Set (Self : Component'Class; Member : String; Value : in out Raw.AxValue; Args : Argument_List) is
      A : constant C_Values := To_C_Values (Args);
   begin
      Check (Self, Member, Raw.ax_member_set
        (H (Self), To_C (Member), A.V'Address, Args'Length, Value'Address));
   end Set;

   procedure Set_Member
     (Self : in out Component'Class; Member : String; Value : Argument; Args : Argument_List := No_Arguments)
   is
      V : C_Values := To_C_Values ([1 => Value]);
   begin
      Set (Self, Member, V.V (1), Args);
   end Set_Member;

   procedure Set_Color_Member
     (Self : in out Component'Class; Member : String; Value : Color; Args : Argument_List := No_Arguments)
   is
      V : Raw.AxValue := (K.AXV_INT, Interfaces.Integer_64 (To_Delphi (Value)), 0.0, Null_Ptr);
   begin
      Set (Self, Member, V, Args);
   end Set_Color_Member;

   procedure Call (Self : in out Component'Class; Member : String; Args : Argument_List := No_Arguments) is
      V : constant Raw.AxValue := Do_Call (Self, Member, Args) with Unreferenced;
   begin
      null;
   end Call;

   function Call_Integer
     (Self : in out Component'Class; Member : String; Args : Argument_List := No_Arguments) return Integer is
     (Integer_Of (Do_Call (Self, Member, Args)));
   function Call_Text
     (Self : in out Component'Class; Member : String; Args : Argument_List := No_Arguments) return String is
     (Text_Of (Do_Call (Self, Member, Args)));

   function Value_And_Free (Text : chars_ptr) return String is
      function To_Address is new Ada.Unchecked_Conversion (chars_ptr, System.Address);
      S : constant String := +Text;
   begin
      if Text /= Null_Ptr then
         Raw.Memory.Free (To_Address (Text));
      end if;
      return S;
   end Value_And_Free;

   --  The last object of this package goes first at the program's end: AESXCL left, its forms freed

   type Ending is new Ada.Finalization.Limited_Controlled with null record;
   overriding procedure Finalize (E : in out Ending);
   overriding procedure Finalize (E : in out Ending) is
      pragma Unreferenced (E);
   begin
      if Started then
         Started := False;
         Raw.ax_done;
      end if;
   end Finalize;

   At_End : Ending with Unreferenced;

end AESXCL;
