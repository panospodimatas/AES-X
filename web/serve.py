# serve.py - AESXCL's pages for the web (A10) on http://localhost:PORT, and their output
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\serve.py [--port N] [--dir DIR] [--log FILE] [--until TEXT] [--timeout S]
#
# Serves DIR (default AXWEB_TOP\out); a page opened with ?log POSTs its output's lines to /__log (each appended to
# FILE, and printed) and its end to /__exit.  --until: stop once a line starts with TEXT (or /__exit came); --timeout:
# stop after S seconds anyway (exit code 2).  A page's picture (its steps' shot:NAME, web/shell.html) POSTed to
# /__shot?NAME is written to DIR/NAME.png.  Only on localhost.
import argparse, base64, http.server, os, re, sys, threading

WRITING = threading.Lock()      # (one POST's taking at a time: the log's lines in their order)

TOP = os.environ.get('AXWEB_TOP', r'D:\claudelocal\aesxcl-web')


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = dict(http.server.SimpleHTTPRequestHandler.extensions_map,
                          **{'.wasm': 'application/wasm', '.js': 'text/javascript', '.data': 'application/octet-stream'})

    def log_message(self, fmt, *args):
        pass

    def end_headers(self):
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()

    def do_POST(self):
        n = int(self.headers.get('Content-Length') or 0)
        text = self.rfile.read(n).decode('utf-8', 'replace')
        with WRITING:               # (written, then answered: the page sends its next line on the answer -- answered
            self.take(text)         # first, two threads wrote one log at once and its lines came out mixed)
        self.send_response(204)
        self.end_headers()

    def take(self, text):
        srv = self.server
        m = re.match(r'^/__shot\?([A-Za-z0-9_-]+)$', self.path)
        if m and text.startswith('data:image/png;base64,'):
            with open(os.path.join(self.directory, m.group(1) + '.png'), 'wb') as f:
                f.write(base64.b64decode(text.split(',', 1)[1]))
        elif self.path == '/__log':
            print(text, flush=True)
            if srv.logfile:
                with open(srv.logfile, 'a', encoding='utf-8') as f:
                    f.write(text + '\n')
            if srv.until and text.startswith(srv.until):
                srv.done.set()
        elif self.path == '/__exit':
            print('exit: ' + text, flush=True)
            srv.done.set()


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--port', type=int, default=8790)
    ap.add_argument('--dir', default=os.path.join(TOP, 'out'))
    ap.add_argument('--log')
    ap.add_argument('--until')
    ap.add_argument('--timeout', type=float)
    a = ap.parse_args(argv)
    if a.log and os.path.exists(a.log):
        os.remove(a.log)
    handler = lambda *x, **k: Handler(*x, directory=a.dir, **k)
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', a.port), handler)
    srv.logfile, srv.until, srv.done = a.log, a.until, threading.Event()
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    print('serve: http://localhost:%d/ (%s)' % (a.port, a.dir), flush=True)
    try:
        ok = srv.done.wait(a.timeout)
    except KeyboardInterrupt:
        ok = True
    srv.shutdown()
    return 0 if ok else 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
