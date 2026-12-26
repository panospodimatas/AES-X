# Runs a program with message boxes.  AESXCL's test aid (AESW_INJECT's dlg:N) clicks a box's button once, and on a busy PC
# Windows loses that click now and then: the box stays, waiting.  So a box still there after some time is clicked again.
import ctypes, subprocess
from ctypes import wintypes as w
U = ctypes.WinDLL('user32'); EACH = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
U.GetDlgItem.restype = w.HWND; U.GetDlgItem.argtypes = [w.HWND, ctypes.c_int]
U.PostMessageW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]; BM_CLICK = 0xF5


def click(pid):
    """The boxes of the process: their Yes, OK or Cancel clicked; how many"""
    found = []
    def see(h, _):
        p = w.DWORD(); U.GetWindowThreadProcessId(w.HWND(h), ctypes.byref(p)); c = ctypes.create_unicode_buffer(32); U.GetClassNameW(w.HWND(h), c, 32)
        if p.value == pid and c.value == '#32770' and U.IsWindowVisible(w.HWND(h)): found.append(h)
        return True
    U.EnumWindows(EACH(see), 0)
    for h in found:
        b = next((x for x in (U.GetDlgItem(h, i) for i in (6, 1, 2)) if x), None)
        if b: U.PostMessageW(b, BM_CLICK, 0, 0)
    return len(found)


def run(args, cwd, env, first=15, tries=4):
    """(exit code, output, clicks repeated)"""
    p = subprocess.Popen(args, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT); again = 0
    for i in range(tries):
        try: return p.wait(first if i == 0 else 10) , p.stdout.read().decode('utf-8', 'replace'), again
        except subprocess.TimeoutExpired: again += click(p.pid)
    p.kill(); return 'timeout', p.stdout.read().decode('utf-8', 'replace'), again
