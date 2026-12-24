--  See aesxcl-raw-memory.ads
--  SPDX-License-Identifier: GPL-2.0-or-later

package body AESXCL.Raw.Memory is

   procedure Free (Block : System.Address) is
      procedure C_Free (Block : System.Address)
        with Import, Convention => C, External_Name => "ax_ada_free";
   begin
      C_Free (Block);
   end Free;

end AESXCL.Raw.Memory;
