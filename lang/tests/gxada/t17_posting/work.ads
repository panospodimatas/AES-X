with AESXCL.Controls; with AESXCL.Forms; with AESXCL.Posting;
package Work is
   use AESXCL;
   Form : Forms.Form;
   Text : Controls.Label;
   type Progress is new Posting.Message with record
      Who, Step : Natural;
   end record;
   overriding procedure Handle (M : in out Progress);
   type Failing is new Posting.Message with null record;
   overriding procedure Handle (M : in out Failing);
   procedure Go;
end Work;
