param($name, $out)
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @"
using System; using System.Runtime.InteropServices;
public struct RC { public int L, T, R, B; }
public class W {
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RC r);
 [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
}
"@
$h = (Get-Process $name).MainWindowHandle
$r = New-Object RC
[void][W]::GetWindowRect($h, [ref]$r)
$b = New-Object Drawing.Bitmap(($r.R - $r.L), ($r.B - $r.T))
$g = [Drawing.Graphics]::FromImage($b); $d = $g.GetHdc()
[void][W]::PrintWindow($h, $d, 2); $g.ReleaseHdc($d); $b.Save($out)
