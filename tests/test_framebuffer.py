import socket,struct,subprocess,os
from pathlib import Path
exe=Path(__file__).resolve().parents[1]/'bin'/('rfb-demo.exe' if os.name=='nt' else 'rfb-demo')
def exact(s,n):
    b=bytearray()
    while len(b)<n:
        p=s.recv(n-len(b));assert p,'EOF';b.extend(p)
    return bytes(b)
p=subprocess.Popen([str(exe),'--pattern'],stdout=subprocess.PIPE,text=True)
try:
    with socket.create_connection(('127.0.0.1',int(p.stdout.readline())),timeout=6) as s:
        assert exact(s,12)==b'RFB 003.008\n';s.sendall(b'RFB 003.008\n')
        assert exact(s,2)==b'\x01\x01';s.sendall(b'\x01');assert exact(s,4)==bytes(4)
        s.sendall(b'\x01');h=exact(s,24);exact(s,struct.unpack('!I',h[20:])[0])
        s.sendall(struct.pack('!BBHii',2,0,2,0,-223))
        def update(x,y,w,h,bpp,incremental=0):
            s.sendall(struct.pack('!BBHHHH',3,incremental,x,y,w,h))
            assert exact(s,4)==b'\0\0\0\1'
            assert struct.unpack('!HHHHi',exact(s,12))==(x,y,min(w,640-x),min(h,480-y),0)
            return exact(s,min(w,640-x)*min(h,480-y)*bpp)
        data=update(0,0,640,480,4)
        row=b''.join(struct.pack('<I',c)*80 for c in [0xff0000,0xff00,0xff,0xffffff,0xffff00,0xffff,0xff00ff,0])
        assert data==row*480
        print('PASS full frame 1228800 bytes')
        assert update(79,10,2,2,4,0)==(struct.pack('<II',0xff0000,0xff00))*2
        assert update(639,479,5,5,4)==bytes(4)
        print('PASS partial incremental and clipped rectangle')
        def fmt(bits,depth,big,m,sh):
            s.sendall(bytes(4)+struct.pack('!BBBBHHHBBBxxx',bits,depth,big,1,*m,*sh))
        fmt(16,16,0,(31,63,31),(11,5,0))
        assert update(79,0,2,1,2)==struct.pack('<HH',0xf800,0x07e0)
        fmt(32,24,1,(255,255,255),(16,8,0))
        assert update(160,0,1,1,4)==b'\0\0\0\xff'
        fmt(8,8,0,(7,7,3),(5,2,0))
        assert update(0,0,1,1,1)==b'\xe0'
        print('PASS RGB565, big endian XRGB8888, RGB332')
        fmt(16,16,0,(31,63,31),(11,5,11))
        assert s.recv(1)==b''
        print('PASS invalid overlapping pixel format rejected')
    assert p.wait(timeout=7)==0
finally:
    if p.poll() is None:p.kill();p.wait()
