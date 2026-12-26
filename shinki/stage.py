"""Stage the real worker and its transitive PE imports for local verification."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import pefile

root = Path(sys.argv[1])
worker = Path(sys.argv[2])
worker_only = sys.argv[3] == "--worker-only"
dll = Path(sys.argv[3])
search = [Path(p) for p in sys.argv[4:]]
system = Path(os.environ["SystemRoot"]) / "System32"
if root.exists() and any(root.iterdir()):
    raise SystemExit("Choose an empty staging directory")
root.mkdir(exist_ok=True, parents=True)
pending = [worker] if worker_only else [worker, dll]
seen = set()
while pending:
    binary = pending.pop()
    if binary.name.lower() in seen:
        continue
    seen.add(binary.name.lower())
    print(binary)
    shutil.copy2(binary, root / binary.name)
    with pefile.PE(str(binary), fast_load=True) as pe:
        if pe.FILE_HEADER.Machine != 0x8664:
            raise SystemExit(f"Expected x64 PE in {binary}")
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        for dep in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
            name = dep.dll.decode("ascii")
            if Path(name).name != name:
                raise SystemExit("Unexpected import path")
            if name.lower().startswith(("api-ms-", "ext-ms-")):
                continue
            match = next((d / name for d in search if (d / name).is_file()), None)
            if match:
                pending.append(match)
            elif not (system / name).is_file():
                raise SystemExit(f"Unresolved {name} from {binary}")
for folder in ("shaders", "fonts"):
    shutil.copytree(folder, root / folder)
for f in ("COPYING", "debugger.scm"):
    shutil.copy2(f, root / f)
env = dict(os.environ, SDL_AUDIODRIVER="dummy", PATH=str(system))
subprocess.run([str((root / "xsystem4.exe").resolve()), "--version"],
               cwd=root, env=env, check=True, timeout=30)
if not worker_only:
    subprocess.run([sys.executable, "shinki/diagnostic.py", str(root)], check=True)
