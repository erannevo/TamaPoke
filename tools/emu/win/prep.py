"""Windows build step: same as build.sh's first two lines, into OUT_DIR.

    python prep.py TamaPoke.ino OUT_DIR

Runs genproto.py (which writes proto.h to the current directory) and makes
sketch.cpp = '#include "proto.h"' + the sketch, as build.sh does.
"""
import os
import subprocess
import sys

ino, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
here = os.path.dirname(os.path.abspath(__file__))
os.makedirs(out, exist_ok=True)
subprocess.run([sys.executable, '-I', '-X', 'utf8', os.path.join(here, '..', 'genproto.py'), ino], cwd=out, check=True)
sketch = open(ino, encoding='utf-8').read()
new = '#include "proto.h"\n' + sketch
path = os.path.join(out, 'sketch.cpp')
if not os.path.exists(path) or open(path, encoding='utf-8').read() != new:
    open(path, 'w', encoding='utf-8', newline='\n').write(new)
