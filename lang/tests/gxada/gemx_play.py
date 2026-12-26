# Window programs in GemX, one after the other on GEM's screen.  GemX's AESXCL has no AESW_INJECT: the script's steps
# (wait, clickw, dlg, close) are played with QEMU's mouse, at the places AXTRACE's lines give.
import json, re, socket, time
from vms import ssh
QMP = 55341
FORM = r'^AESXCL: form \S+ ".*" at (-?\d+),(-?\d+) (\d+)x(\d+), work (-?\d+),(-?\d+) '
ALERT = r'^AES: alert button \d+ "%s" at (-?\d+),(-?\d+) (\d+)x(\d+)$'
BUTTONS = {'1': 'OK', '6': 'Yes'}
SCREEN = 1024, 768

class Mouse:
    def __init__(self):
        self.f = socket.create_connection(('127.0.0.1', QMP), 10).makefile('rw'); self.f.readline(); self.do('qmp_capabilities')
    def do(self, what, **args):
        self.f.write(json.dumps({'execute': what, 'arguments': args}) + '\n'); self.f.flush()
        while True:
            r = json.loads(self.f.readline())
            if 'error' in r: raise RuntimeError(r)
            if 'return' in r: return
    def click(self, x, y):
        self.do('input-send-event', events=[{'type': 'abs', 'data': {'axis': a, 'value': (v * 2 + 1) * 32767 // (2 * m)}} for a, v, m in (('x', x, SCREEN[0]), ('y', y, SCREEN[1]))])
        time.sleep(0.3)
        for down in (True, False):
            self.do('input-send-event', events=[{'type': 'btn', 'data': {'down': down, 'button': 'left'}}]); time.sleep(0.15)

def play(target, log, script):
    text = lambda: ssh(target, f'cat {log}', text=True, encoding='utf-8', errors='replace').stdout
    m = Mouse(); seen = {}; waiting = []
    def wait_for(pattern, more=0):
        for _ in range(40):
            hits = re.findall(pattern, text(), re.M)
            if len(hits) > more: return [int(v) for v in hits[-1]]
            time.sleep(0.25)
        raise RuntimeError(f'{pattern}: not seen')
    def answer():
        while waiting:
            p = ALERT % BUTTONS[waiting.pop(0)]
            x, y, w, h = wait_for(p, seen.get(p, 0)); seen[p] = len(re.findall(p, text(), re.M))
            time.sleep(0.4); m.click(x + w // 2, y + h // 2); time.sleep(0.4)
    window = wait_for(FORM)                                 # the main form's: the script clicks in no other
    for op, _, arg in (s.partition(':') for s in script.split(';')):
        if op == 'wait': time.sleep(int(arg) / 1000 * 2)
        elif op == 'dlg': waiting.append(arg)                # (the box the next click opens)
        elif op == 'clickw':
            x, y = (int(v) for v in arg.split(',')); m.click(window[4] + x, window[5] + y); time.sleep(0.4); answer()
        elif op == 'close': m.click(window[0] + 8, window[1] + 9)
        else: raise RuntimeError(op)
