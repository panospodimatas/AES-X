package body Ctl is
   overriding procedure Initialize (R : in out Res) is
   begin Live := Live + 1; R.Id := Live; end Initialize;
   overriding procedure Adjust (R : in out Res) is
   begin Live := Live + 1; end Adjust;
   overriding procedure Finalize (R : in out Res) is
   begin Live := Live - 1; Finals := Finals + 1; end Finalize;
end Ctl;
