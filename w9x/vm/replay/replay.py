"""mitmproxy addon: replay recorded flows to the Me VM by Host header and path,
inject a measuring harness into the test pages, and drive the page sequence.

Environment:
  REPLAY_FLOWS   recorded .flows file
  REPLAY_LOG     event log (shared with the bench server)
  REPLAY_SEQ     file with lines "<name> <url>", visited in order, REPLAY_ROUNDS times
  REPLAY_ROUNDS  default 3
  REPLAY_DELAY   server think time per response in ms (default 60)
"""
import asyncio, collections, os, time, urllib.parse
from mitmproxy import http, io

LOG = os.environ['REPLAY_LOG']
DELAY = int(os.environ.get('REPLAY_DELAY', '60')) / 1000.0
ROUNDS = int(os.environ.get('REPLAY_ROUNDS', '3'))
SEQ = [l.split() for l in open(os.environ['REPLAY_SEQ']) if l.strip()]
ORDER = [s for _ in range(ROUNDS) for s in SEQ]
HARNESS = open(os.path.join(os.path.dirname(__file__), 'harness.js')).read()
DROP = {'content-security-policy', 'content-security-policy-report-only',
        'strict-transport-security', 'alt-svc', 'expect-ct', 'report-to', 'nel'}

def log(msg):
    with open(LOG, 'a') as f:
        f.write('%.3f %s\n' % (time.time(), msg))

exact = collections.defaultdict(list)
bypath = collections.defaultdict(list)
for fl in io.FlowReader(open(os.environ['REPLAY_FLOWS'], 'rb')).stream():
    if not isinstance(fl, http.HTTPFlow) or fl.response is None:
        continue
    rq = fl.request
    host = rq.pretty_host.lower()
    exact[(host, rq.path)].append(fl.response)
    bypath[(host, rq.path.split('?')[0])].append(fl.response)
counters = collections.Counter()
state = {'pos': 0}
pages = {url: name for name, url in SEQ}

def pick(lst, key):
    i = counters[key] % len(lst)
    counters[key] += 1
    return lst[i]

class Replay:
    async def request(self, flow: http.HTTPFlow):
        rq = flow.request
        host = (rq.host_header or rq.pretty_host).split(':')[0].lower()
        path = rq.path
        if path.startswith('/__ds/'):
            q = urllib.parse.parse_qs(urllib.parse.urlsplit(path).query)
            if path.startswith('/__ds/log'):
                log('page ' + q.get('m', [''])[0])
                flow.response = http.Response.make(204)
            else:  # next
                state['pos'] += 1
                if state['pos'] < len(ORDER):
                    name, url = ORDER[state['pos']]
                    log('nav %d %s' % (state['pos'], name))
                    flow.response = http.Response.make(302, b'', {'Location': url})
                else:
                    log('done')
                    flow.response = http.Response.make(200, b'<p>done</p>', {'Content-Type': 'text/html'})
            return
        resp = None
        if (host, path) in exact:
            resp = pick(exact[(host, path)], ('e', host, path))
            kind = 'hit'
        elif (host, path.split('?')[0]) in bypath:
            resp = pick(bypath[(host, path.split('?')[0])], ('p', host, path.split('?')[0]))
            kind = 'near'
        log('req %s %s %s %s' % (kind if resp else 'miss', rq.method, host, path[:120]))
        await asyncio.sleep(DELAY)
        if resp is None:
            flow.response = http.Response.make(404, b'', {'Content-Type': 'text/plain'})
            return
        r = resp.copy()
        for h in list(r.headers.keys()):
            if h.lower() in DROP:
                del r.headers[h]
        url = '%s://%s%s' % (rq.scheme, host, path)
        if url in pages and 'html' in r.headers.get('content-type', ''):
            name = pages[url]
            txt = r.get_text(strict=False) or ''
            js = '<script>' + HARNESS.replace('%NAME%', name) + '</script>'
            low = txt[:20000].lower()
            i = low.find('<head')
            j = low.find('>', i) + 1 if i >= 0 else 0
            r.set_text(txt[:j] + js + txt[j:])
            r.headers['Cache-Control'] = 'no-store'
        flow.response = r

log('nav 0 %s' % ORDER[0][0])
addons = [Replay()]
