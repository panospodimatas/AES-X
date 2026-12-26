--  AESXCL for Ada: see aesxcl-posting.ads
--  SPDX-License-Identifier: GPL-2.0-or-later

with Ada.Containers.Doubly_Linked_Lists;
with Ada.Real_Time;
with Ada.Unchecked_Deallocation;
with AESXCL.Controls;
with AESXCL.Raw;

package body AESXCL.Posting is

   type Message_Access is access Message'Class;
   procedure Free is new Ada.Unchecked_Deallocation (Message'Class, Message_Access);

   --  One caller's wait

   type Outcome is (Waiting, Done, Failed, Dropped);

   protected type Ticket is
      procedure Finish (How : Outcome);
      procedure Fail (Error : Ada.Exceptions.Exception_Occurrence);
      entry Wait (How : out Outcome);
      procedure Raise_Error;
   private
      State : Outcome := Waiting;
      Why   : Ada.Exceptions.Exception_Occurrence;
   end Ticket;

   package Calls is
      type Call is abstract tagged limited record     --  extended where the procedure is known
         Ticket : Posting.Ticket;
      end record;
      procedure Perform (C : in out Call) is abstract;
   end Calls;
   type Call_Access is access all Calls.Call'Class;     --  (its lifetime: the caller waits)

   protected body Ticket is
      procedure Finish (How : Outcome) is
      begin
         State := How;
      end Finish;
      procedure Fail (Error : Ada.Exceptions.Exception_Occurrence) is
      begin
         Ada.Exceptions.Save_Occurrence (Why, Error);
         State := Failed;
      end Fail;
      entry Wait (How : out Outcome) when State /= Waiting is
      begin
         How := State;
      end Wait;
      procedure Raise_Error is
      begin
         Ada.Exceptions.Reraise_Occurrence (Why);
      end Raise_Error;
   end Ticket;

   type Item is record
      M : Message_Access;                  --  a message, or
      C : Call_Access;                     --  a waiting task's call
   end record;
   package Item_Lists is new Ada.Containers.Doubly_Linked_Lists (Item);

   protected Queue is
      procedure Put (I : Item; Taken : out Boolean);
      procedure Get (I : out Item; Found : out Boolean);
      procedure Open;
      procedure Close;
   private
      List   : Item_Lists.List;
      Closed : Boolean := False;
   end Queue;

   protected body Queue is
      procedure Put (I : Item; Taken : out Boolean) is
      begin
         Taken := not Closed;
         if Taken then
            List.Append (I);
         end if;
      end Put;
      procedure Get (I : out Item; Found : out Boolean) is
      begin
         I := (null, null);
         Found := not List.Is_Empty;
         if Found then
            I := List.First_Element;
            List.Delete_First;
         end if;
      end Get;
      procedure Open is
      begin
         Closed := False;
      end Open;
      procedure Close is
      begin
         Closed := True;
      end Close;
   end Queue;

   procedure Post (M : Message'Class) is
      A     : Message_Access := new Message'Class'(M);
      Taken : Boolean;
   begin
      Queue.Put ((M => A, C => null), Taken);
      if not Taken then
         Free (A);
      end if;
   end Post;

   function In_Application return Boolean;
   function In_Application return Boolean is
   begin
      Check_Task;
      return True;
   exception
      when AESXCL_Error => return False;
   end In_Application;

   procedure Run_In_Application (Action : not null access procedure) is

      package Here is
         type Action_Call is new Calls.Call with null record;
         overriding procedure Perform (C : in out Action_Call);
      end Here;
      package body Here is
         overriding procedure Perform (C : in out Action_Call) is
            pragma Unreferenced (C);
         begin
            Action.all;
         end Perform;
      end Here;

      C     : aliased Here.Action_Call;
      Taken : Boolean;
      How   : Outcome;
   begin
      if In_Application then
         Action.all;
         return;
      end if;
      begin
         pragma Abort_Defer;               --  the queue has this frame's C until its ticket is finished
         Queue.Put ((M => null, C => C'Unchecked_Access), Taken);
         if Taken then
            C.Ticket.Wait (How);
         else
            How := Dropped;
         end if;
      end;
      case How is
         when Failed  => C.Ticket.Raise_Error;
         when Dropped => raise AESXCL_Error with "the application's run has ended";
         when others  => null;
      end case;
   end Run_In_Application;

   procedure Handle_All (Drop : Boolean);
   procedure Handle_All (Drop : Boolean) is
      use Ada.Real_Time;
      Start : constant Time := Clock;
      I     : Item;
      Found : Boolean;
   begin
      loop
         --  Not until the queue is empty: tasks that post without a pause fill it as fast, and the
         --  windows would never get their turn again.  The rest is for the timer's next time.
         exit when not Drop and then Clock - Start > Milliseconds (10);
         Queue.Get (I, Found);
         exit when not Found;
         if I.M /= null then
            begin
               if not Drop then
                  I.M.Handle;
               end if;
            exception
               when E : others => Handle_Exception (E);
            end;
            Free (I.M);
         elsif Drop then
            I.C.Ticket.Finish (Dropped);
         else
            begin
               I.C.Perform;
               I.C.Ticket.Finish (Done);
            exception
               when E : others => I.C.Ticket.Fail (E);
            end;
         end if;
      end loop;
   end Handle_All;

   --  The queue is looked at by a timer of the main form's

   type Timer_Access is access AESXCL.Controls.Timer;
   Poll : Timer_Access;

   procedure Tick (Sender : in out Component'Class);
   procedure Tick (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      Handle_All (Drop => False);
   end Tick;

   procedure On_Form_Made;
   procedure On_Form_Made is
      Main : constant Component_Access := Object_Of (Raw.ax_main_form);     --  null: none yet
   begin
      if Poll = null then
         Poll := new AESXCL.Controls.Timer;
      end if;
      if Main /= null and then not Poll.Is_Created then
         Poll.Create (Main.all, "AxPostingTimer");
         Poll.Set_Interval (20);
         Poll.On_Timer (Tick'Access);
         Queue.Open;
      end if;
   end On_Form_Made;

   procedure On_Form_Saving;
   procedure On_Form_Saving is
   begin
      if Poll /= null and then Poll.Is_Created then
         Poll.Destroy;
      end if;
   end On_Form_Saving;

   procedure On_Run_Ended;
   procedure On_Run_Ended is
   begin
      Queue.Close;
      Handle_All (Drop => True);
   end On_Run_Ended;

begin
   Form_Saving := On_Form_Saving'Access;
   Form_Made := On_Form_Made'Access;
   Run_Ended := On_Run_Ended'Access;
   On_Form_Made;                           --  (there may be one already)
end AESXCL.Posting;
