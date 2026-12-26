--  AESXCL for Ada: axcode.h as it is -- written by tools/make-raw.py; not to be edited.
--  Functions have their C names, constants are in Const.  See the C header for what they do.
--  SPDX-License-Identifier: GPL-2.0-or-later

pragma Style_Checks (Off);

package AESXCL.Raw.Code is

   package Const is
      AX_CODE_ADA : constant := 1;
      AX_LANG_TEXT : constant := 0;
      AX_LANG_C : constant := 1;
      AX_LANG_CPP : constant := 2;
      AX_LANG_PASCAL : constant := 3;
      AX_LANG_BASIC : constant := 4;
      AX_LANG_DFM : constant := 5;
      AX_LANG_ADA : constant := 6;
      AX_CODE_COLORS : constant := 1;
      AX_CODE_WINDOW_BARS : constant := 1;
      AX_FIND_CASE : constant := 1;
      AX_FIND_WORD : constant := 2;
      AX_FIND_BACK : constant := 4;
      AX_FIND_WRAP : constant := 8;
      AX_MARK_ERROR : constant := 0;
      AX_MARK_WARNING : constant := 1;
      AX_MARK_HERE : constant := 2;
   end Const;

   type AxCodeNotify is access procedure
     (c : AxControl; code : int; a : ptrdiff_t; b : ptrdiff_t; data : System.Address)
     with Convention => C;

   procedure ax_code_set_language (c : AxControl; lang : int)
     with Import, Convention => C, External_Name => "ax_code_set_language";
   function ax_code_language (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_code_language";
   function ax_code_language_of (path : char_array) return int
     with Import, Convention => C, External_Name => "ax_code_language_of";
   function ax_code_language_of (path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_code_language_of";
   function ax_code_set_colors (c : AxControl; scheme : char_array) return int
     with Import, Convention => C, External_Name => "ax_code_set_colors";
   function ax_code_set_colors (c : AxControl; scheme : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_code_set_colors";
   function ax_code_colors (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_code_colors";
   procedure ax_code_set_window_bars (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_code_set_window_bars";
   function ax_code_window_bars (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_code_window_bars";
   function ax_code_load_file (c : AxControl; path : char_array) return int
     with Import, Convention => C, External_Name => "ax_code_load_file";
   function ax_code_load_file (c : AxControl; path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_code_load_file";
   function ax_code_save_file (c : AxControl; path : char_array) return int
     with Import, Convention => C, External_Name => "ax_code_save_file";
   function ax_code_save_file (c : AxControl; path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_code_save_file";
   function ax_code_modified (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_code_modified";
   procedure ax_code_set_unmodified (c : AxControl)
     with Import, Convention => C, External_Name => "ax_code_set_unmodified";
   procedure ax_code_set_read_only (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_code_set_read_only";
   function ax_code_can_undo (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_code_can_undo";
   function ax_code_can_redo (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_code_can_redo";
   procedure ax_code_undo (c : AxControl)
     with Import, Convention => C, External_Name => "ax_code_undo";
   procedure ax_code_redo (c : AxControl)
     with Import, Convention => C, External_Name => "ax_code_redo";
   procedure ax_code_empty_undo (c : AxControl)
     with Import, Convention => C, External_Name => "ax_code_empty_undo";
   procedure ax_code_cut (c : AxControl)
     with Import, Convention => C, External_Name => "ax_code_cut";
   procedure ax_code_copy (c : AxControl)
     with Import, Convention => C, External_Name => "ax_code_copy";
   procedure ax_code_paste (c : AxControl)
     with Import, Convention => C, External_Name => "ax_code_paste";
   procedure ax_code_select_all (c : AxControl)
     with Import, Convention => C, External_Name => "ax_code_select_all";
   function ax_code_line (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_code_line";
   function ax_code_column (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_code_column";
   function ax_code_line_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_code_line_count";
   procedure ax_code_goto (c : AxControl; line : int; column : int)
     with Import, Convention => C, External_Name => "ax_code_goto";
   function ax_code_find (c : AxControl; what : char_array; flags : int) return int
     with Import, Convention => C, External_Name => "ax_code_find";
   function ax_code_find (c : AxControl; what : chars_ptr; flags : int) return int
     with Import, Convention => C, External_Name => "ax_code_find";
   function ax_code_replace_all (c : AxControl; what : char_array; with_C : char_array; flags : int) return int
     with Import, Convention => C, External_Name => "ax_code_replace_all";
   function ax_code_replace_all (c : AxControl; what : chars_ptr; with_C : chars_ptr; flags : int) return int
     with Import, Convention => C, External_Name => "ax_code_replace_all";
   procedure ax_code_mark (c : AxControl; line : int; kind : int)
     with Import, Convention => C, External_Name => "ax_code_mark";
   function ax_code_send (c : AxControl; msg : unsigned; wp : size_t; lp : ptrdiff_t) return ptrdiff_t
     with Import, Convention => C, External_Name => "ax_code_send";
   procedure ax_on_status_change (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_status_change";
   procedure ax_code_on_notify (c : AxControl; fn : AxCodeNotify; data : System.Address)
     with Import, Convention => C, External_Name => "ax_code_on_notify";

end AESXCL.Raw.Code;
