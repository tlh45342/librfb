from pathlib import Path
import os, shutil, hashlib
root=Path(__file__).resolve().parents[1]
prefix=Path(os.environ.get('RFB_PREFIX',str(Path.home()/'.local')))
ext='.exe' if os.name=='nt' else ''
pairs=[('include/rfb.h','include/rfb.h'),('lib/librfb.a','lib/librfb.a'),('bin/rfb-check'+ext,'bin/rfb-check'+ext),('bin/rfb-demo'+ext,'bin/rfb-demo'+ext)]
for src,dst in pairs:
    a,b=root/src,prefix/dst
    if b.exists() and a.read_bytes()!=b.read_bytes():raise SystemExit('Refusing to overwrite different file: '+str(b))
for src,dst in pairs:
    a,b=root/src,prefix/dst;b.parent.mkdir(parents=True,exist_ok=True)
    if not b.exists():shutil.copy2(a,b)
    assert a.read_bytes()==b.read_bytes()
    print('PASS installed',b,hashlib.sha256(b.read_bytes()).hexdigest())
