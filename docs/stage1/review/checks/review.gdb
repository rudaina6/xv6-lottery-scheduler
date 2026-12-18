set pagination off
set confirm off
target remote | qemu-system-riscv64 -S -gdb stdio -display none -monitor none -serial pipe:/tmp/stage1.9Z16hk/dbg/tty -machine virt -bios none -kernel kernel/kernel -m 128M -smp 1 -global virtio-mmio.force-legacy=false -drive file=fs.img,if=none,format=raw,id=x0 -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0
set $count=0
break kernel/proc.c:133
commands
silent
printf "allocated slot=%ld pid=%d tickets=%d\n",p-proc,p->pid,p->tickets
continue
end
break kexec
commands
silent
printf "exec %s before=%d\n",path,cpus[0].proc->tickets
continue
end
break kernel/exec.c:140
commands
silent
printf "exec %s after=%d\n",cpus[0].proc->name,cpus[0].proc->tickets
continue
end
break sys_settickets
commands
silent
set $p=cpus[0].proc
printf "pid=%d before settickets(%d) tickets=%d\n",$p->pid,(int)$p->trapframe->a0,$p->tickets
continue
end
break kernel/proc.c:176
commands
silent
set $count=$count+1
printf "cleanup slot=%ld tickets=%d\n",p-proc,p->tickets
if proc[2].tickets == 0 && $count == 4
quit
end
continue
end
continue
