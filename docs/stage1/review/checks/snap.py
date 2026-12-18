import os,sys,time,select,subprocess
name=sys.argv[1]
p=subprocess.Popen(['make','qemu','QEMU=qemu-system-riscv64 -snapshot','CPUS='+name[-1]],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,start_new_session=True)
start=time.monotonic()
def prompt(limit):
 end=time.monotonic()+limit
 buf=b''
 while not buf.endswith(b'$ '):
  if not select.select([p.stdout],[],[],max(0,end-time.monotonic()))[0]:raise TimeoutError
  b=os.read(p.stdout.fileno(),8192)
  if not b:raise RuntimeError
  sys.stdout.buffer.write(b);sys.stdout.flush();buf+=b
  if b'panic:' in b:raise RuntimeError
 print('elapsed %.1f'%(time.monotonic()-start),flush=True)
try:
 prompt(30)
 for cmd in ['echo lottery','ls']+(['tickettest'] if name[0]=='m' else [])+['usertests '+t for t in ['preempt','exectest','forkfork']]+(['tickettest'] if name[0]=='m' else [])+['usertests']:
  p.stdin.write((cmd+'\n').encode());p.stdin.flush();prompt(420 if cmd=='usertests' else 80)
finally:
 if p.poll()==None:
  p.stdin.write(b'\x01x');p.stdin.flush()
  try:p.wait(5)
  except subprocess.TimeoutExpired:os.killpg(p.pid,9)
