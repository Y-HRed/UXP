#!/bin/bash
# Run the Windows Me installer VM on me-pci.img (raw, written in place).
cd "$(dirname "$0")"
rm -f mon.sock
exec qemu-system-i386 -M pc -cpu pentium3,+sse2,-apic -m 256 -smp 1 \
  -drive file=me-pci.img,format=raw,if=ide,index=0 \
  -drive file=xfer.img,format=raw,if=ide,index=1 \
  -cdrom winme.iso -boot order=${BOOT:-dc} \
  -audiodev none,id=snd0 -device ${SOUNDDEV:-ES1370},audiodev=snd0 \
  -vga cirrus -nic user,model=pcnet -rtc base=localtime \
  -monitor unix:mon.sock,server,nowait -display none
