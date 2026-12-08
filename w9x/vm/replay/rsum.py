#!/usr/bin/env python3
"""Summarize replay logs: per page and round, onload time, requests served,
DNS lookups and main-thread lag in the 30 s after load (while scrolling)."""
import sys, statistics, collections
def parse(path):
    segs = []; cur = None
    for line in open(path):
        p = line.split()
        if len(p) < 2: continue
        t, ev = float(p[0]), p[1]
        if ev == 'nav':
            cur = {'name': p[3], 'round': None, 'req': 0, 'miss': 0, 'dns': 0, 'hosts': set()}
            segs.append(cur)
        elif cur is None:
            continue
        elif ev == 'req':
            cur['req'] += 1; cur['hosts'].add(p[4])
            if p[2] == 'miss': cur['miss'] += 1
        elif ev == 'skip':
            cur['timeout'] = True
        elif ev == 'dns':
            cur['dns'] += 1
        elif ev == 'page':
            if p[2] != cur['name']:
                continue   # a late event from the page before
            k = p[3]
            if k in ('dcl', 'onload'): cur[k] = int(p[4]) / 1000.0
            elif k == 'after':
                cur['lag'] = int(p[8]) / 1000.0; cur['worst'] = int(p[10]) / 1000.0
            elif k == 'timeout': cur['timeout'] = True
    n = collections.Counter()
    for s in segs:
        n[s['name']] += 1; s['round'] = n[s['name']]
    return segs
for path in sys.argv[1:]:
    segs = parse(path)
    print(path)
    print('  %-8s %5s %8s %8s %6s %5s %5s %6s %6s' % ('page', 'round', 'dcl s', 'onload s', 'reqs', 'miss', 'hosts', 'lag s', 'worst'))
    for s in segs:
        print('  %-8s %5d %8s %8s %6d %5d %5d %6s %6s%s' % (s['name'], s['round'],
            '%.1f' % s['dcl'] if 'dcl' in s else '-', '%.1f' % s['onload'] if 'onload' in s else '-',
            s['req'], s['miss'], len(s['hosts']), '%.1f' % s['lag'] if 'lag' in s else '-',
            '%.1f' % s['worst'] if 'worst' in s else '-', ' TIMEOUT' if s.get('timeout') else ''))
    by = collections.defaultdict(list)
    for s in segs:
        if s['round'] > 1: by[s['name']].append(s)
    for name, v in by.items():
        ol = [s['onload'] for s in v if 'onload' in s]; lg = [s['lag'] for s in v if 'lag' in s]
        print('  median rounds 2+ %-8s onload %s s, requests %d, lag %s s' % (name,
            '%.1f' % statistics.median(ol) if ol else '-', statistics.median([s['req'] for s in v]),
            '%.1f' % statistics.median(lg) if lg else '-'))
