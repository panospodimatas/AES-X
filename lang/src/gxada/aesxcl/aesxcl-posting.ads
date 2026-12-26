--  AESXCL for Ada: how other tasks reach the windows
--  SPDX-License-Identifier: GPL-2.0-or-later
--
--  Only the task that runs the application may use components (another gets AESXCL_Error).  A task that
--  has something to show posts a message, and the application's task handles it among its events:
--
--     type Progress is new Message with record Percent : Natural; end record;
--     overriding procedure Handle (M : in out Progress);     --  runs in the application's task
--     ...
--     Post (Progress'(Percent => 40));                       --  from any task; does not wait
--
--  Messages are handled in the order posted, about 20 ms after, once there is a form.

package AESXCL.Posting is

   type Message is abstract tagged null record;
   procedure Handle (M : in out Message) is abstract;

   procedure Post (M : Message'Class);
   --  M is copied.  After the run has ended it is dropped.  Many messages at once are handled in parts, with the
   --  windows' own events in between.

   procedure Run_In_Application (Action : not null access procedure);
   --  Wait until the application's task has run Action; what it raises is raised here.  Called by that
   --  task itself, Action runs at once.  AESXCL_Error: the run has ended.  Not while holding what the
   --  application's task waits for.

end AESXCL.Posting;
