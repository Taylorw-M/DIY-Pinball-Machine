"""Run with Python 3 and Clang + wasm-ld."""
import base64,os,subprocess,shutil
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
compiler=os.environ.get('CXX') or shutil.which('clang++')
if not compiler: raise SystemExit('Install LLVM Clang and LLD, then put clang++ and wasm-ld on PATH.')
cmd=[compiler,'--target=wasm32-unknown-unknown']
subprocess.run(cmd+['-std=c++11','-O2','-ffp-contract=off','-nostdlib','-ffreestanding','-fno-builtin','-fno-exceptions','-fno-rtti','-Wl,--no-entry']+['-Wl,--export='+f for f in 'reset step buttons tap value geometry restore crowd'.split()]+['wasm.cpp','-o','engine.wasm'],check=True)
data=base64.b64encode(Path('engine.wasm').read_bytes()).decode()
template=Path('template.html').read_text(encoding='utf8')
assert template.count('WASM_DATA')==1
Path('pinball.html').write_text(template.replace('WASM_DATA',data),encoding='utf8')
