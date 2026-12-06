import socket,struct,subprocess,time,os
from pathlib import Path
exe=Path(__file__).resolve().parents[1]/'bin'/('rfb-demo.exe' if os.name=='nt' else 'rfb-demo')
def exact(s,n):
    b=b''
    while len(b)<n:
        a=s.recv(n-len(b));assert a;b+=a
    return b
p=subprocess.Popen([str(exe),'--persistent'],stdout=subprocess.PIPE,text=True)
try:
    port=int(p.stdout.readline())
    def connect():
        s=socket.create_connection(('127.0.0.1',port),timeout=8)
        assert exact(s,12)==b'RFB 003.008\n';s.sendall(b'RFB 003.008\n')
        assert exact(s,2)==b'\x01\x01';s.sendall(b'\x01');assert exact(s,4)==bytes(4)
        s.sendall(b'\x01');h=exact(s,24);exact(s,struct.unpack('!I',h[20:])[0]);return s
    def pixel(s):
        s.sendall(struct.pack('!BBHHHH',3,0,0,0,1,1))
        assert exact(s,16)==struct.pack('!BBHHHHHi',0,0,1,0,0,1,1,0)
        assert exact(s,4)==b'\0\0\xff\0'
    with connect() as s:
        s.sendall(struct.pack('!BBHI',4,1,0,0xff51)+struct.pack('!BBHI',4,0,0,0xff51)+struct.pack('!BBHH',5,3,123,234))
        pixel(s)
        assert p.stdout.readline().strip()=='KEY 65361 1'
        assert p.stdout.readline().strip()=='KEY 65361 0'
        assert p.stdout.readline().strip()=='POINTER 123 234 3'
        print('PASS key press/release and pointer callback')
        time.sleep(6)
        pixel(s)
        print('PASS idle session beyond handshake timeout')
        s.sendall(bytes(4)+struct.pack('!BBBBHHHBBBxxx',16,16,0,1,31,63,31,11,5,0))
    with connect() as s:
        pixel(s)
        print('PASS reconnect and default pixel format reset')
    with socket.create_connection(('127.0.0.1',port),timeout=8) as s:
        exact(s,12);s.sendall(b'RFB 003.003\n');assert s.recv(1)==b''
    with connect() as s:
        pixel(s)
        print('PASS recovery after invalid handshake')
finally:
    p.kill();p.wait()
