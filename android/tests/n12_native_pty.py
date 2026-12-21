import os, pty, subprocess, termios, select, time
master, slave=pty.openpty()
path=os.ttyname(slave)
old=termios.tcgetattr(slave)
subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror",
    '-DN12_TEST_TTY="'+path+'"',"android/native/n12_uart.c","-o","/tmp/n12_uart_pty"],check=True)
p=subprocess.Popen(["/tmp/n12_uart_pty"],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
def read(n):
    b=b""
    while len(b)<n:
        assert select.select([p.stdout],[],[],3)[0], "RPC timeout"
        chunk=os.read(p.stdout.fileno(),n-len(b))
        assert chunk
        b+=chunk
    return b
def rpc(op,data=b""):
    p.stdin.write(bytes([op])+len(data).to_bytes(2,"big")+data);p.stdin.flush()
    h=read(3);assert h[0]==0,h
    return read(int.from_bytes(h[1:],"big"))
try:
    assert rpc(4)==b""
    assert not select.select([master],[],[],.1)[0]
    for baud in (19200,38400):
        rpc(1,baud.to_bytes(2,"big"))
        assert termios.tcgetattr(slave)[4]==getattr(termios,"B"+str(baud))
        rpc(2,b"\x00\xff\x2e")
        assert select.select([master],[],[],2)[0]
        assert os.read(master,3)==b"\x00\xff\x2e"
        os.write(master,b"\x69\x00")
        assert rpc(3)==b"\x69\x00"
        assert rpc(3)==b""
    p.stdin.close()
    assert p.wait(timeout=3)==0
    assert termios.tcgetattr(slave)==old
finally:
    if p.poll() is None:p.kill();p.wait()
    os.close(master);os.close(slave)
print("Native PTY RPC, baud, RX/TX, probe and restore PASS")
