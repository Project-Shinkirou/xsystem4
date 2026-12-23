"""Re-link the Meson worker using shared image codecs for the MSYS2 build.

libsys4's Windows subproject unconditionally requests static archives.
Keep the upstream submodule clean and select the corresponding import
libraries only on the existing final Ninja link edge.
"""
from pathlib import Path
import subprocess

root = Path('out/full')
ninja = (root / 'build.ninja').read_text(encoding='utf-8')
for lib in ('libz', 'libwebp', 'libturbojpeg', 'libpng16'):
    ninja = ninja.replace('/' + lib + '.a"', '/' + lib + '.dll.a"')
(root / 'dynamic.ninja').write_text(ninja, encoding='utf-8')
subprocess.run(['ninja', '-C', root, '-f', 'dynamic.ninja', '-j1',
                'src/xsystem4.exe'], check=True)
