#!/usr/bin/env python3
"""Benchmark server for the Win9x VM (guest reaches it at http://10.0.2.2:8000).

Serves www/ and appends timestamped events to the log file:
  GET /bench/start.html  -> "request start.html"
  GET /log?<message>     -> "<message>"
"""
import http.server, os, sys, time, urllib.parse

LOG = sys.argv[1] if len(sys.argv) > 1 else 'bench.log'
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'www')

def log(msg):
    with open(LOG, 'a') as f:
        f.write('%.3f %s\n' % (time.time(), msg))

class H(http.server.SimpleHTTPRequestHandler):
    extensions_map = dict(http.server.SimpleHTTPRequestHandler.extensions_map,
                          **{'.xpi': 'application/x-xpinstall'})
    def __init__(self, *a, **k):
        super().__init__(*a, directory=ROOT, **k)
    def log_message(self, *a):
        pass
    def end_headers(self):
        self.send_header('Cache-Control', 'no-store' if self.path.startswith('/bench/start') else 'max-age=3600')
        super().end_headers()
    def do_GET(self):
        p = urllib.parse.urlparse(self.path)
        if p.path == '/log':
            log(urllib.parse.unquote(p.query.split('&')[0]))  # drop the cache-buster
            self.send_response(204)
            self.end_headers()
            return
        if p.path == '/bench/start.html':
            log('request start.html')
        return super().do_GET()

http.server.ThreadingHTTPServer(('0.0.0.0', int(os.environ.get('PORT', '8000'))), H).serve_forever()
