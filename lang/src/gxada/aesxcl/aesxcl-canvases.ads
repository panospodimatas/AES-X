--  AESXCL for Ada: drawing, by the VCL's TCanvas rules
--  SPDX-License-Identifier: GPL-2.0-or-later
--
--  Whole pixels, no smoothing; a rectangle's Right and Bottom are outside it; a line leaves its last pixel
--  out.  The pen draws lines and outlines, the brush fills and is behind texts, the font is the texts'.
--  A control's canvas (a paint box's, an image's, a grid cell's) draws while its On_Paint or On_Draw_Cell
--  runs, an image's at any time; it is used in the handler and not kept.  A bitmap's belongs to the bitmap.

private with Ada.Finalization;
private with System;

package AESXCL.Canvases is

   type Canvas (<>) is tagged limited private;

   function Canvas_Of (Self : in out Control'Class) return Canvas;     --  AESXCL_Error: it has none

   type Pen_Style is (Solid, Dash, Dot, Dash_Dot, Dash_Dot_Dot, Clear);
   type Pen_Mode is
     (Always_Black, Always_White, Nop, Invert, Copy, Not_Copy, Merge_Pen_Not, Mask_Pen_Not, Merge_Not_Pen,
      Mask_Not_Pen, Merge, Not_Merge, Mask, Not_Mask, Exclusive_Or, Not_Exclusive_Or);
   type Brush_Style is (Solid, Clear);

   procedure Set_Pen (C : Canvas; Ink : Color; Width : Positive := 1; Style : Pen_Style := Solid);
   procedure Set_Pen_Mode (C : Canvas; Mode : Pen_Mode);
   procedure Set_Brush (C : Canvas; Ink : Color; Style : Brush_Style := Solid);
   procedure Set_Font
     (C : Canvas; Name : String := ""; Points : Long_Float := 0.0; Style : Font_Styles := Plain;
      Ink : Color := Window_Text_Color);     --  "" and 0.0: the system's

   function Width (C : Canvas) return Integer;
   function Height (C : Canvas) return Integer;
   function Pixel (C : Canvas; X, Y : Integer) return Color;     --  Theme_Color: outside, or while a control paints
   procedure Set_Pixel (C : Canvas; X, Y : Integer; Value : Color);
   procedure Clip (C : Canvas; Area : Rectangle);
   procedure Unclip (C : Canvas);

   type Point is record
      X, Y : Integer;
   end record;
   type Point_List is array (Positive range <>) of Point;

   procedure Line (C : Canvas; X1, Y1, X2, Y2 : Integer);
   procedure Move_To (C : Canvas; X, Y : Integer);
   procedure Line_To (C : Canvas; X, Y : Integer);
   procedure Draw_Rectangle (C : Canvas; Area : Rectangle);
   procedure Round_Rectangle (C : Canvas; Area : Rectangle; Radius_X, Radius_Y : Integer);
   procedure Ellipse (C : Canvas; Area : Rectangle);
   procedure Arc (C : Canvas; Area : Rectangle; X3, Y3, X4, Y4 : Integer);     --  counterclockwise
   procedure Pie (C : Canvas; Area : Rectangle; X3, Y3, X4, Y4 : Integer);
   procedure Chord (C : Canvas; Area : Rectangle; X3, Y3, X4, Y4 : Integer);
   procedure Polygon (C : Canvas; Points : Point_List);
   procedure Polyline (C : Canvas; Points : Point_List);
   procedure Fill (C : Canvas; Area : Rectangle);     --  the brush only
   procedure Frame (C : Canvas; Area : Rectangle);
   procedure Focus_Rectangle (C : Canvas; Area : Rectangle);
   procedure Gradient (C : Canvas; Area : Rectangle; From, To : Color; Vertical : Boolean := True);

   type Vertical_Place is (Top, Middle, Bottom);

   procedure Text_Out (C : Canvas; X, Y : Integer; Text : String);     --  X, Y: its top left
   procedure Text_In
     (C    : Canvas; Area : Rectangle; Text : String; Align : Text_Alignment := Left;
      Place : Vertical_Place := Top; Wrap : Boolean := False; Ellipsis : Boolean := False);
   function Text_Width (C : Canvas; Text : String) return Natural;
   function Text_Height (C : Canvas; Text : String) return Natural;

   -------------
   -- Bitmaps --
   -------------

   type Bitmap is tagged limited private;     --  empty at first

   procedure Set_Size (B : in out Bitmap; Width, Height : Natural);     --  what is new is white
   function Width (B : Bitmap) return Natural;
   function Height (B : Bitmap) return Natural;
   function Canvas_Of (B : in out Bitmap'Class) return Canvas;
   procedure Load (B : in out Bitmap; File : String);     --  PNG, JPEG, GIF, BMP; AESXCL_Error: not read
   procedure Save (B : Bitmap; File : String);     --  PNG, or BMP by the name; AESXCL_Error: not written
   procedure Assign (B : in out Bitmap; From : Bitmap);

   procedure Draw (C : Canvas; X, Y : Integer; Picture : Bitmap'Class);
   procedure Stretch (C : Canvas; Area : Rectangle; Picture : Bitmap'Class);

   -------------------
   -- The clipboard --
   -------------------

   function Clipboard_Has_Text return Boolean;
   function Clipboard_Text return String;     --  "": none
   procedure Set_Clipboard_Text (Value : String);

private

   type Canvas is tagged limited record
      Cv : System.Address := System.Null_Address;
   end record;

   type Bitmap is new Ada.Finalization.Limited_Controlled with record
      Cv : System.Address := System.Null_Address;
   end record;
   overriding procedure Finalize (B : in out Bitmap);

end AESXCL.Canvases;
