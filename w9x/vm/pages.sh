#!/bin/bash
# Visit several real sites, screenshot each.
cd "$(dirname "$0")"
i=0
for u in 'https://en.wikipedia.org/wiki/Windows_Me' 'https://html.duckduckgo.com/html/?q=windows+me' 'https://duckduckgo.com/?q=kernelex' 'https://www.palemoon.org/' 'https://news.ycombinator.com/'; do
  i=$((i+1))
  ./vm.py keys ctrl-l; sleep 2
  ./vm.py type "$u{ENTER}"; sleep 120
  ./vm.py shot p$i >/dev/null
done
