# emenv.py - Emscripten's environment for AES-X's web tools (A10): its SDK (AXWEB_EMSDK, default D:\claudelocal\emsdk,
# "emsdk install latest" and "emsdk activate latest" done), its Python and Node, its compiler drivers
#
# SPDX-License-Identifier: GPL-2.0-or-later
import glob, os

EMSDK = os.environ.get('AXWEB_EMSDK', r'D:\claudelocal\emsdk')
EMSCRIPTEN = os.path.join(EMSDK, 'upstream', 'emscripten')


def _one(pattern):
    found = sorted(glob.glob(os.path.join(EMSDK, *pattern.split('/'))))
    return found[-1] if found else None


def environ():
    """the process's environment with the SDK's: its config, Python, Node and the drivers on the PATH"""
    if not os.path.isdir(EMSCRIPTEN):
        raise SystemExit('emenv: no %s (AXWEB_EMSDK: an activated emsdk)' % EMSCRIPTEN)
    env = dict(os.environ)
    py = _one('python/*/python.exe')
    node = node_exe()
    env['EMSDK'] = EMSDK
    env['EM_CONFIG'] = os.path.join(EMSDK, '.emscripten')
    if py:
        env['EMSDK_PYTHON'] = py
    if node:
        env['EMSDK_NODE'] = node
    path = [EMSDK, EMSCRIPTEN] + [os.path.dirname(p) for p in (py, node) if p]
    env['PATH'] = os.pathsep.join(path + [env.get('PATH', '')])
    return env


def tools():
    """the drivers by name (emcc, em++, emar, emranlib): on Windows the SDK's launchers, .exe (4.x) or .bat (older)"""
    def find(n):
        for ext in (('.exe', '.bat') if os.name == 'nt' else ('',)):
            p = os.path.join(EMSCRIPTEN, n + ext)
            if os.path.exists(p):
                return p
        return os.path.join(EMSCRIPTEN, n)
    return {n: find(n) for n in ('emcc', 'em++', 'emar', 'emranlib')}


def node_exe():
    """emsdk's node: NODE\\node.exe on Windows, NODE/bin/node elsewhere"""
    return _one('node/*/node.exe') or _one('node/*/bin/node.exe') or _one('node/*/bin/node')


def node():
    return node_exe()
