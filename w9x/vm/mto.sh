#!/bin/bash
# Move the guest mouse to absolute (x,y): slam into the top-left corner, then
# walk in steps of at most 5 so Windows' pointer acceleration never kicks in.
cd "$(dirname "$0")"
./vm.py mouse -2000 -2000
# the VM doubles relative motion, so halve the target
x=$(( $1 / 2 )); y=$(( $2 / 2 ))
while [ $x -gt 0 ] || [ $y -gt 0 ]; do
  sx=$(( x > 5 ? 5 : x )); sy=$(( y > 5 ? 5 : y ))
  ./vm.py mouse $sx $sy; x=$((x-sx)); y=$((y-sy))
done
[ -n "$3" ] && ./vm.py mouse 0 0 $3
true
