# Exercise original Python run() with a deterministic virtual UART.
import runpy, subprocess, contextlib, io, sys
from collections import deque
m=runpy.run_path("tools/diagnostics/raise-update.py")
g=m["run"].__globals__
size=int(sys.argv[1]) if len(sys.argv)>1 else 27740
resume=len(sys.argv)>2
image=bytes((i*37)&255 for i in range(size))
trace=[]; q=deque(); clock=0.; offset=0
def add(p):
    b=bytes([0x69,len(p)])+p
    f=b"\x2e"+b+bytes([~sum(b)&255])
    q.extend([f[:2],f[2:]])
def request():
    if offset==len(image): add(b"\x85")
    else: add(bytes([2,min(64,len(image)-offset)])+offset.to_bytes(3,"big"))
def write(fd,b):
    global offset
    trace.append(b.hex())
    if len(b)>4 and b[0]==0x2e:
        cmd=b[3]
        if cmd==6: add(b"\x01"+m["MAGIC"] if resume else b"\x86"+m["VERSION"])
        elif cmd==1: add(b"\x01"+m["MAGIC"])
        elif cmd==0x81: request()
        elif cmd==0x83:
            n=len(b)-8
            assert int.from_bytes(b[4:7],"big")==offset
            assert b[7:-1]==image[offset:offset+n]
            offset+=n;request()
    return len(b)
def select(*args):
    global clock
    clock+=.05
    return ([1] if q else [],[],[])
from types import SimpleNamespace
g.update(os=SimpleNamespace(write=write,read=lambda *a:q.popleft()),
         select=SimpleNamespace(select=select),
         time=SimpleNamespace(monotonic=lambda:clock),
         termios=SimpleNamespace(B19200=19200,B38400=38400,tcdrain=lambda fd:None),
         configure=lambda fd,baud:trace.append("BAUD "+str(baud)))
with contextlib.redirect_stdout(io.StringIO()):
    m["run"](1,image,True,resume)
actual=subprocess.check_output(["java","-cp","/tmp/bk-tests","n12.mazda.canbus.N12UpdateTest","session",str(size)]+(["resume"] if resume else []),text=True).splitlines()
assert actual==trace, next(((i,a,b) for i,(a,b) in enumerate(zip(actual,trace)) if a!=b),(len(actual),len(trace)))
print("Python/Java session parity PASS:",len(trace),"events")
