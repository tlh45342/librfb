import socket, struct, subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
exe=root/'bin'/('rfb-demo.exe' if __import__('os').name=='nt' else 'rfb-demo')
def exact(s,n):
    b=b''
    while len(b)<n:
        p=s.recv(n-len(b))
        assert p, 'unexpected EOF'
        b+=p
    return b
def probe(mode):
    p=subprocess.Popen([str(exe)],stdout=subprocess.PIPE,text=True)
    try:
        port=int(p.stdout.readline())
        with socket.create_connection(('127.0.0.1',port),timeout=6) as s:
            assert exact(s,12)==b'RFB 003.008\n'
            if mode=='bad-version':
                s.sendall(b'RFB 003.003\n')
            else:
                for byte in b'RFB 003.008\n': s.sendall(bytes([byte]))
                assert exact(s,2)==b'\x01\x01'
                s.sendall(b'\x02' if mode=='bad-security' else b'\x01')
                if mode=='valid':
                    assert exact(s,4)==bytes(4)
                    s.sendall(b'\x01')
                    h=exact(s,24)
                    assert struct.unpack('!HH',h[:4])==(640,480)
                    assert h[4:20]==bytes.fromhex('2018000100ff00ff00ff100800000000')
                    assert exact(s,struct.unpack('!I',h[20:])[0])==b'RFB demo'
            assert s.recv(1)==b''
        assert p.wait(timeout=7)==(0 if mode=='valid' else 1)
        print('PASS',mode)
    finally:
        if p.poll() is None: p.kill(); p.wait()
for mode in ('valid','bad-version','bad-security'): probe(mode)
