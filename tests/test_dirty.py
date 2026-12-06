import socket,struct,subprocess,os
from pathlib import Path
exe=Path(__file__).resolve().parents[1]/'bin'/('rfb-demo.exe' if os.name=='nt' else 'rfb-demo')
def exact(s,n):
    b=b''
    while len(b)<n:
        a=s.recv(n-len(b));assert a;b+=a
    return b
p=subprocess.Popen([str(exe),'--pattern'],stdout=subprocess.PIPE,text=True)
try:
    with socket.create_connection(('127.0.0.1',int(p.stdout.readline())),timeout=6) as s:
        exact(s,12);s.sendall(b'RFB 003.008\n');exact(s,2);s.sendall(b'\1');exact(s,4);s.sendall(b'\1');h=exact(s,24);exact(s,struct.unpack('!I',h[20:])[0])
        def req(x,y,w,h,inc=1):s.sendall(struct.pack('!BBHHHH',3,inc,x,y,w,h))
        def rect(x,y,w,h,bpp=4):
            assert exact(s,4)==b'\0\0\0\1'
            assert struct.unpack('!HHHHi',exact(s,12))==(x,y,w,h,0)
            return exact(s,w*h*bpp)
        req(0,0,640,480);rect(0,0,640,480)
        print('PASS initial incremental full frame')
        req(0,0,640,480)
        s.settimeout(.6)
        try:
            s.recv(1);raise AssertionError('unexpected idle update')
        except socket.timeout:pass
        s.settimeout(6)
        print('PASS unchanged frame retains pending request')
        s.sendall(struct.pack('!BBHI',4,1,0,97))
        assert rect(79,10,1,1)==b'\xff\xff\xff\0'
        print('PASS one pixel dirty rectangle, 4 bytes')
        req(79,10,1,1,0);assert rect(79,10,1,1)==b'\xff\xff\xff\0'
        print('PASS forced refresh unchanged pixel')
        s.sendall(bytes(4)+struct.pack('!BBBBHHHBBBxxx',16,16,0,1,31,63,31,11,5,0))
        req(0,0,1,1);assert rect(0,0,1,1,2)==b'\0\xf8'
        req(1,0,1,1);assert rect(1,0,1,1,2)==b'\0\xf8'
        print('PASS format invalidation and partial validity')
    assert p.wait(timeout=7)==0
finally:
    if p.poll() is None:p.kill();p.wait()
