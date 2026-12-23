"""Fetch only the locked MSYS2 development packages into the producer build tree."""
from hashlib import sha256
from pathlib import Path
import subprocess
import sys

base = Path("out/deps")
base.mkdir(exist_ok=True, parents=True)
extractor = Path(sys.argv[1]) / "usr/bin/bsdtar.exe"
for line in Path("shinki/msys.lock").read_text().splitlines():
    digest, name = line.split()
    archive = base / name
    if not archive.exists():
        part = archive.with_suffix(".part")
        repo = "mingw/mingw64" if name.startswith("mingw-w64-") else "msys/x86_64"
        subprocess.run(["curl.exe", "-fsSL", "--retry", "2", "--max-time", "90",
                        "-o", str(part), f"https://repo.msys2.org/{repo}/{name}"], check=True)
        if sha256(part.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Checksum failed for {name}")
        part.rename(archive)
    if sha256(archive.read_bytes()).hexdigest() != digest:
        raise SystemExit(f"Checksum failed for {name}")
    subprocess.run([extractor, "-xf", archive, "-C", base, "--exclude=.BUILDINFO",
                    "--exclude=.MTREE", "--exclude=.PKGINFO"], check=True)
