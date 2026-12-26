with Ada.Exceptions;
with AESXCL.Application;
with Checks; use Checks;
package body Work is
   use AESXCL.Posting;
   Tasks : constant := 4;
   Steps : constant := 250;
   Next  : array (1 .. Tasks) of Natural := [others => 1];
   Total, Errors, Calls : Natural := 0;

   protected Results is
      procedure Refused;
      procedure Raised;
      procedure Ended;
      function Count_Refused return Natural;
      function Count_Raised return Natural;
      function Count_Ended return Natural;
   private
      R, S, E : Natural := 0;
   end Results;
   protected body Results is
      procedure Refused is begin R := R + 1; end Refused;
      procedure Raised is begin S := S + 1; end Raised;
      procedure Ended is begin E := E + 1; end Ended;
      function Count_Refused return Natural is (R);
      function Count_Raised return Natural is (S);
      function Count_Ended return Natural is (E);
   end Results;

   overriding procedure Handle (M : in out Progress) is
   begin
      Check (Next (M.Who) = M.Step, "in the order posted");
      Next (M.Who) := M.Step + 1;
      Total := Total + 1;
      Text.Set_Caption (M.Who'Image & M.Step'Image);
      if Total = Tasks * Steps then
         Application.Terminate_Run;
      end if;
   end Handle;
   overriding procedure Handle (M : in out Failing) is
   begin
      raise Program_Error with "in a message";
   end Handle;
   procedure On_Error (E : Ada.Exceptions.Exception_Occurrence) is
   begin
      Errors := Errors + 1;
      Equal (Ada.Exceptions.Exception_Message (E), "in a message", "message's error");
   end On_Error;

   procedure One_Call is
   begin
      Calls := Calls + 1;
      Text.Set_Caption ("από εργασία" & Calls'Image);
   end One_Call;
   procedure Bad_Call is
   begin
      raise Constraint_Error with "back to the task";
   end Bad_Call;

   task type Worker (Who : Positive);
   task body Worker is
   begin
      begin
         Text.Set_Caption ("not from here");
      exception
         when AESXCL_Error => Results.Refused;
      end;
      for S in 1 .. Steps loop
         Post (Progress'(Who => Who, Step => S));
         if S mod 50 = 0 then
            Run_In_Application (One_Call'Access);
            delay 0.01;
         end if;
      end loop;
      Post (Failing'(null record));
   end Worker;

   task type Caller;              --  its exception comes back; the end of the run releases it
   task body Caller is
   begin
      Run_In_Application (Bad_Call'Access);
   exception
      when Constraint_Error =>
         Results.Raised;
         begin
            loop
               Run_In_Application (One_Call'Access);
            end loop;
         exception
            when AESXCL_Error => Results.Ended;
         end;
   end Caller;

   procedure Go is
   begin
      Form.Create ("Εργασίες", 300, 80);
      Text.Create (Form, 10, 10, 250, 20);
      Application.On_Exception (On_Error'Access);
      declare
         A : Worker (1); B : Worker (2); C : Worker (3); D : Worker (4);
         Callers : array (1 .. 4) of Caller;      --  together they call without a pause: the windows must go on
      begin
         Application.Run (Form);
      end;
      Check (Total = Tasks * Steps, "messages" & Total'Image);
      Check (Calls >= Tasks * Steps / 50, "calls" & Calls'Image);
      Check (Results.Count_Refused = Tasks, "refused in other tasks" & Results.Count_Refused'Image);
      Check (Results.Count_Raised = 4, "raised in the task" & Results.Count_Raised'Image);
      Check (Results.Count_Ended = 4, "released at the end" & Results.Count_Ended'Image);
   end Go;
end Work;
