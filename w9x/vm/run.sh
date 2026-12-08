#!/bin/bash
# Start the Windows Me VM on the work.qcow2 overlay (base: me-pci.img, read-only).
# Reset to a clean install: ./reset.sh   Usage: run.sh [floppy]
cd "$(dirname "$0")"
rm -f mon.sock
FLOPPY=()
BOOT="c"
if [ "${1:-}" = "floppy" ]; then FLOPPY=(-drive file=bootnojo.img,format=raw,if=floppy); BOOT="a"; fi
exec taskset -c ${VMPIN:-0} qemu-system-i386 \
  -M pc -cpu ${VMCPU:-pentium3,+sse2},-apic -m ${VMRAM:-256} -smp 1 \
  -drive file=work.qcow2,format=qcow2,if=ide,index=0 \
  -drive file=xfer.img,format=raw,if=ide,index=1 \
  -cdrom "${CD:-winme.iso}" "${FLOPPY[@]}" -boot order=$BOOT \
  -audiodev ${AUDIODEV:-none},id=snd0 -device ${SOUNDDEV:-ES1370},audiodev=snd0 \
  -vga cirrus -nic user,model=pcnet -rtc base=localtime \
  -monitor unix:mon.sock,server,nowait \
  -display none
