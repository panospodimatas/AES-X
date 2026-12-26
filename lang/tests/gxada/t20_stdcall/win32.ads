--  Windows' own calls: Stdcall on x86, each the other way too (a callback)
with Interfaces.C; with System;
package Win32 is
   use Interfaces.C;
   subtype Handle is System.Address;
   type Enum_Proc is access function (Window : Handle; Data : ptrdiff_t) return int with Convention => Stdcall;
   function Enum_Windows (Proc : Enum_Proc; Data : ptrdiff_t) return int
     with Import, Convention => Stdcall, External_Name => "EnumWindows";
   function Mul_Div (A, B, C : int) return int with Import, Convention => Stdcall, External_Name => "MulDiv";
   Seen : Natural := 0;
   Sum  : ptrdiff_t := 0;
   function Each (Window : Handle; Data : ptrdiff_t) return int with Convention => Stdcall;
   type Compare is access function (A, B : System.Address) return int with Convention => C;
   procedure Sort (Base : System.Address; Count, Size : size_t; By : Compare)
     with Import, Convention => C, External_Name => "qsort";
   function Less (A, B : System.Address) return int with Convention => C;
end Win32;
