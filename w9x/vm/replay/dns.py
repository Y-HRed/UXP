#!/usr/bin/env python3
"""Tiny DNS server for the Me VM replay tests: every A query gets 10.0.2.2
(the host, where the replay server listens) after a delay that stands in for
a real DNS round trip. Queries are logged to the replay log.
   dns.py <log> [delay ms]"""
import sys, time, socket, threading
from dnslib import DNSRecord, RR, A, QTYPE, RCODE
LOG = sys.argv[1]; DELAY = (int(sys.argv[2]) if len(sys.argv) > 2 else 30) / 1000.0
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.bind(('127.0.0.1', 53))
def handle(data, addr):
    try:
        q = DNSRecord.parse(data)
    except Exception:
        return
    name = str(q.q.qname).rstrip('.')
    r = q.reply()
    if q.q.qtype in (QTYPE.A, QTYPE.ANY):
        r.add_answer(RR(q.q.qname, QTYPE.A, rdata=A('10.0.2.2'), ttl=300))
    time.sleep(DELAY)
    s.sendto(r.pack(), addr)
    with open(LOG, 'a') as f:
        f.write('%.3f dns %s %s\n' % (time.time(), QTYPE[q.q.qtype], name))
while True:
    data, addr = s.recvfrom(4096)
    threading.Thread(target=handle, args=(data, addr), daemon=True).start()
