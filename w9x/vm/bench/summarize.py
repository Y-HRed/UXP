#!/usr/bin/env python3
"""Summarize a bench log: startup time per launch and median load times."""
import sys, statistics, collections
for path in sys.argv[1:]:
    ev = [l.split(' ', 1) for l in open(path) if l.strip()]
    ev = [(float(t), m.strip()) for t, m in ev]
    launches = [t for t, m in ev if m.startswith('launch')]
    out = [path]
    for k, lt in enumerate(launches):
        end = launches[k + 1] if k + 1 < len(launches) else 1e18
        seg = [(t, m) for t, m in ev if lt <= t < end]
        req = next((t for t, m in seg if m == 'request start.html'), None)
        onl = next((t for t, m in seg if m == 'onload'), None)
        loads = collections.defaultdict(list)
        scroll = None
        for t, m in seg:
            p = m.split()
            if p[0] == 'load' and int(p[2]) > 0:      # skip the cold first run
                loads[p[1]].append(int(p[3]))
            if p[0] == 'scroll60':
                scroll = int(p[1])
        out.append('  start %d: page requested %s s, home page loaded %s s' % (
            k + 1, '%.0f' % (req - lt) if req else '-', '%.0f' % (onl - lt) if onl else '-'))
        for name, v in sorted(loads.items()):
            out.append('    %-12s median %5d ms  %s' % (name, statistics.median(v), v))
        if scroll:
            out.append('    scroll 60 steps %d ms' % scroll)
    print('\n'.join(out))
