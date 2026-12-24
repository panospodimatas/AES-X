--  What AESXCL has allocated, freed
--  SPDX-License-Identifier: GPL-2.0-or-later
--
--  The body is the system's (windows\, linux\): on Windows AESXCL is a DLL with a C library of its own
--  (UCRT), and a program's own free (msvcrt) would damage the heap.

package AESXCL.Raw.Memory is

   procedure Free (Block : System.Address);

end AESXCL.Raw.Memory;
