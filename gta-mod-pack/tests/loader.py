"""An ELF loader on port 9021: runs what it is sent."""
import socket,os,subprocess,itertools
s=socket.socket();s.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1);s.bind(("127.0.0.1",9021));s.listen(9)
for i in itertools.count():
    c,_=s.accept();d=b""
    while b:=c.recv(1<<20): d+=b
    c.close()
    if not d: continue
    p=f"/tmp/e2e/sent{i}";open(p,"wb").write(d);os.chmod(p,0o755);subprocess.Popen([p])
