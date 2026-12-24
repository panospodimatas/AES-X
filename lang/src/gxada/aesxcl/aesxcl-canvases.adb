--  AESXCL for Ada: see aesxcl-canvases.ads
--  SPDX-License-Identifier: GPL-2.0-or-later

with AESXCL.Raw;
with Interfaces.C;

package body AESXCL.Canvases is

   use Interfaces.C;
   use type System.Address;

   package K renames Raw.Const;

   subtype U32 is Interfaces.Unsigned_32;

   function Canvas_Of (Self : in out Control'Class) return Canvas is
   begin
      return C : Canvas do
         C.Cv := Raw.ax_canvas (H (Self));
         if C.Cv = System.Null_Address then
            raise AESXCL_Error with "this " & Self.Class_Name & " has no canvas";
         end if;
      end return;
   end Canvas_Of;

   procedure Set_Pen (C : Canvas; Ink : Color; Width : Positive := 1; Style : Pen_Style := Solid) is
   begin
      Raw.ax_cv_pen (C.Cv, U32 (Ink), int (Width), Pen_Style'Pos (Style));
   end Set_Pen;

   procedure Set_Pen_Mode (C : Canvas; Mode : Pen_Mode) is
   begin
      Raw.ax_cv_pen_mode (C.Cv, Pen_Mode'Pos (Mode));
   end Set_Pen_Mode;

   procedure Set_Brush (C : Canvas; Ink : Color; Style : Brush_Style := Solid) is
   begin
      Raw.ax_cv_brush (C.Cv, U32 (Ink), Brush_Style'Pos (Style));
   end Set_Brush;

   procedure Set_Font
     (C : Canvas; Name : String := ""; Points : Long_Float := 0.0; Style : Font_Styles := Plain;
      Ink : Color := Window_Text_Color)
   is
      Bits : int := 0;
   begin
      for F in Font_Style loop
         Bits := Bits + (if Style (F) then 2 ** Font_Style'Pos (F) else 0);
      end loop;
      Raw.ax_cv_font (C.Cv, To_C (Name), double (Points), Bits, U32 (Ink));
   end Set_Font;

   function Width (C : Canvas) return Integer is
     (Integer (Raw.ax_cv_width (C.Cv)));

   function Height (C : Canvas) return Integer is
     (Integer (Raw.ax_cv_height (C.Cv)));

   function Pixel (C : Canvas; X, Y : Integer) return Color is
     (Color (Raw.ax_cv_pixel (C.Cv, int (X), int (Y))));

   procedure Set_Pixel (C : Canvas; X, Y : Integer; Value : Color) is
   begin
      Raw.ax_cv_set_pixel (C.Cv, int (X), int (Y), U32 (Value));
   end Set_Pixel;

   procedure Clip (C : Canvas; Area : Rectangle) is
   begin
      Raw.ax_cv_clip (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom));
   end Clip;

   procedure Unclip (C : Canvas) is
   begin
      Raw.ax_cv_unclip (C.Cv);
   end Unclip;

   procedure Line (C : Canvas; X1, Y1, X2, Y2 : Integer) is
   begin
      Raw.ax_cv_line (C.Cv, int (X1), int (Y1), int (X2), int (Y2));
   end Line;

   procedure Move_To (C : Canvas; X, Y : Integer) is
   begin
      Raw.ax_cv_move_to (C.Cv, int (X), int (Y));
   end Move_To;

   procedure Line_To (C : Canvas; X, Y : Integer) is
   begin
      Raw.ax_cv_line_to (C.Cv, int (X), int (Y));
   end Line_To;

   procedure Draw_Rectangle (C : Canvas; Area : Rectangle) is
   begin
      Raw.ax_cv_rectangle (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom));
   end Draw_Rectangle;

   procedure Round_Rectangle (C : Canvas; Area : Rectangle; Radius_X, Radius_Y : Integer) is
   begin
      Raw.ax_cv_round_rect
        (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom), int (Radius_X), int (Radius_Y));
   end Round_Rectangle;

   procedure Ellipse (C : Canvas; Area : Rectangle) is
   begin
      Raw.ax_cv_ellipse (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom));
   end Ellipse;

   procedure Arc (C : Canvas; Area : Rectangle; X3, Y3, X4, Y4 : Integer) is
   begin
      Raw.ax_cv_arc
        (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom),
         int (X3), int (Y3), int (X4), int (Y4));
   end Arc;

   procedure Pie (C : Canvas; Area : Rectangle; X3, Y3, X4, Y4 : Integer) is
   begin
      Raw.ax_cv_pie
        (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom),
         int (X3), int (Y3), int (X4), int (Y4));
   end Pie;

   procedure Chord (C : Canvas; Area : Rectangle; X3, Y3, X4, Y4 : Integer) is
   begin
      Raw.ax_cv_chord
        (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom),
         int (X3), int (Y3), int (X4), int (Y4));
   end Chord;

   type C_Points is array (Positive range <>) of int with Convention => C;

   function To_C_Points (Points : Point_List) return C_Points;
   function To_C_Points (Points : Point_List) return C_Points is
      P : C_Points (1 .. 2 * Points'Length);
      I : Positive := 1;
   begin
      for Q of Points loop
         P (I .. I + 1) := [int (Q.X), int (Q.Y)];
         I := I + 2;
      end loop;
      return P;
   end To_C_Points;

   procedure Polygon (C : Canvas; Points : Point_List) is
      P : aliased constant C_Points := To_C_Points (Points);
   begin
      Raw.ax_cv_polygon (C.Cv, P'Address, Points'Length);
   end Polygon;

   procedure Polyline (C : Canvas; Points : Point_List) is
      P : aliased constant C_Points := To_C_Points (Points);
   begin
      Raw.ax_cv_polyline (C.Cv, P'Address, Points'Length);
   end Polyline;

   procedure Fill (C : Canvas; Area : Rectangle) is
   begin
      Raw.ax_cv_fill_rect (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom));
   end Fill;

   procedure Frame (C : Canvas; Area : Rectangle) is
   begin
      Raw.ax_cv_frame_rect (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom));
   end Frame;

   procedure Focus_Rectangle (C : Canvas; Area : Rectangle) is
   begin
      Raw.ax_cv_focus_rect (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom));
   end Focus_Rectangle;

   procedure Gradient (C : Canvas; Area : Rectangle; From, To : Color; Vertical : Boolean := True) is
   begin
      Raw.ax_cv_gradient
        (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom),
         U32 (From), U32 (To), Boolean'Pos (Vertical));
   end Gradient;

   procedure Text_Out (C : Canvas; X, Y : Integer; Text : String) is
   begin
      Raw.ax_cv_text_out (C.Cv, int (X), int (Y), To_C (Text));
   end Text_Out;

   procedure Text_In
     (C    : Canvas; Area : Rectangle; Text : String; Align : Text_Alignment := Left;
      Place : Vertical_Place := Top; Wrap : Boolean := False; Ellipsis : Boolean := False)
   is
      Format : constant int :=
        (case Align is when Left => K.AX_TFLEFT, when Center => K.AX_TFCENTER, when Right => K.AX_TFRIGHT)
        + (case Place is when Top => 0, when Middle => K.AX_TFVCENTER, when Bottom => K.AX_TFBOTTOM)
        + (if Wrap then K.AX_TFWORDBREAK else 0) + (if Ellipsis then K.AX_TFENDELLIPSIS else 0);
   begin
      Raw.ax_cv_text_rect
        (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom),
         To_C (Text), Format);
   end Text_In;

   function Text_Width (C : Canvas; Text : String) return Natural is
     (Natural (Raw.ax_cv_text_width (C.Cv, To_C (Text))));

   function Text_Height (C : Canvas; Text : String) return Natural is
     (Natural (Raw.ax_cv_text_height (C.Cv, To_C (Text))));

   -------------
   -- Bitmaps --
   -------------

   overriding procedure Finalize (B : in out Bitmap) is
      Cv : constant System.Address := B.Cv;
   begin
      if Cv /= System.Null_Address then
         B.Cv := System.Null_Address;
         Raw.ax_cv_free (Cv);
      end if;
   end Finalize;

   procedure Need (B : in out Bitmap'Class);     --  its canvas, made when it is first used
   procedure Need (B : in out Bitmap'Class) is
   begin
      if B.Cv = System.Null_Address then
         Start;
         B.Cv := Raw.ax_cv_new (0, 0);
      end if;
   end Need;

   procedure Set_Size (B : in out Bitmap; Width, Height : Natural) is
   begin
      Need (B);
      Raw.ax_cv_set_size (B.Cv, int (Width), int (Height));
   end Set_Size;

   function Width (B : Bitmap) return Natural is
     (if B.Cv = System.Null_Address then 0 else Natural (Raw.ax_cv_width (B.Cv)));
   function Height (B : Bitmap) return Natural is
     (if B.Cv = System.Null_Address then 0 else Natural (Raw.ax_cv_height (B.Cv)));

   function Canvas_Of (B : in out Bitmap'Class) return Canvas is
   begin
      Need (B);
      return (Cv => B.Cv);
   end Canvas_Of;

   procedure Load (B : in out Bitmap; File : String) is
   begin
      Need (B);
      if Raw.ax_cv_load (B.Cv, To_C (File)) = 0 then
         raise AESXCL_Error with "picture " & File & ": not read";
      end if;
   end Load;

   procedure Save (B : Bitmap; File : String) is
   begin
      if B.Cv = System.Null_Address or else Raw.ax_cv_save (B.Cv, To_C (File)) = 0 then
         raise AESXCL_Error with "picture " & File & ": not written";
      end if;
   end Save;

   procedure Assign (B : in out Bitmap; From : Bitmap) is
   begin
      if From.Cv = System.Null_Address then
         Finalize (B);
      else
         Need (B);
         Raw.ax_cv_assign (B.Cv, From.Cv);
      end if;
   end Assign;

   procedure Draw (C : Canvas; X, Y : Integer; Picture : Bitmap'Class) is
   begin
      if Picture.Cv /= System.Null_Address then
         Raw.ax_cv_draw (C.Cv, int (X), int (Y), Picture.Cv);
      end if;
   end Draw;

   procedure Stretch (C : Canvas; Area : Rectangle; Picture : Bitmap'Class) is
   begin
      if Picture.Cv /= System.Null_Address then
         Raw.ax_cv_stretch_draw
           (C.Cv, int (Area.Left), int (Area.Top), int (Area.Right), int (Area.Bottom), Picture.Cv);
      end if;
   end Stretch;

   -------------------
   -- The clipboard --
   -------------------

   function Clipboard_Has_Text return Boolean is
   begin
      Start;
      return Raw.ax_clipboard_has (K.AX_CFTEXT) /= 0;
   end Clipboard_Has_Text;

   function Clipboard_Text return String is
   begin
      Start;
      return Value_And_Free (Raw.ax_clipboard_text);
   end Clipboard_Text;

   procedure Set_Clipboard_Text (Value : String) is
   begin
      Start;
      if Raw.ax_clipboard_set_text (To_C (Value)) = 0 then
         raise AESXCL_Error with "the clipboard did not take the text";
      end if;
   end Set_Clipboard_Text;

end AESXCL.Canvases;
