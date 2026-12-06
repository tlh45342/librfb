import subprocess,os
from pathlib import Path
r=Path(__file__).resolve().parents[1]/'bin'
e='.exe' if os.name=='nt' else ''
p=subprocess.Popen([str(r/('rfb-demo'+e)),'--pattern'],stdout=subprocess.PIPE,text=True)
try:
    port=p.stdout.readline().strip()
    subprocess.run([str(r/('rfb-check'+e)),port],check=True,timeout=10)
    assert p.wait(timeout=7)==0
finally:
    if p.poll() is None:p.kill();p.wait()
