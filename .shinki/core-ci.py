"""Build a single target. CoreKit verifies the closure and stages release artifacts."""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SHINKI = Path(__file__).resolve().parent


def digest(path):
    value = hashlib.sha256()
    with open(path, "rb") as stream:
        for chunk in iter(lambda: stream.read(1 << 20), b""):
            value.update(chunk)
    return value.hexdigest()


def release_worker(target, archive):
    """Fetch the reviewed worker bundle published with the previous adapter revision."""
    pin = json.loads((SHINKI / "worker-inputs.json").read_bytes())
    record = pin["assets"][target]
    attribution = Path(os.environ.get("CORE_ATTRIBUTION", ""))
    if not attribution.is_absolute():
        attribution = ROOT / attribution
    allocation = json.loads(attribution.read_bytes())
    upstream = allocation["upstream_identity"]["commit"]
    if upstream != pin["upstream_commit"]:
        raise SystemExit("Worker bundle pin differs from the tracked upstream commit")
    archive.parent.mkdir(parents=True, exist_ok=True)
    url = f"https://github.com/{pin['repo']}/releases/download/{record['release']}/{record['name']}"
    print(f"Downloading reviewed worker bundle {url}", flush=True)
    request = urllib.request.Request(url, headers={"User-Agent": "ShinkiEMU-core-ci"})
    with urllib.request.urlopen(request, timeout=300) as source, archive.open("wb") as sink:
        shutil.copyfileobj(source, sink)
    if digest(archive) != record["sha256"]:
        archive.unlink(missing_ok=True)
        raise SystemExit("Worker bundle digest differs from .shinki/worker-inputs.json")
    bundle = zipfile.ZipFile(archive)
    manifest = json.loads(bundle.read("core.json"))
    if manifest.get("identity", {}).get("upstream", {}).get("commit") != pin["upstream_commit"]:
        bundle.close()
        archive.unlink(missing_ok=True)
        raise SystemExit("Worker bundle manifest upstream differs from the tracked identity")
    return bundle


parser = argparse.ArgumentParser()
parser.add_argument("--target", required=True, choices=[row["target"] for row in json.loads(Path(__file__).with_name("targets.json").read_bytes())])
parser.add_argument("--mode", required=True, choices=["standalone"])
parser.add_argument("--out", required=True, type=Path)
args = parser.parse_args()
args.out.mkdir(parents=True, exist_ok=True)
if args.target == "x86_64-pc-windows-msvc" and os.environ.get("CORE_ATTRIBUTION") and not os.environ.get("SHINKI_XSYSTEM4_WORKER"):
    work = args.out.resolve() / "worker-inputs" / "xsystem4"
    work.mkdir(parents=True, exist_ok=True)
    archive = args.out.resolve() / "worker-xsystem4.zip"
    bundle = release_worker(args.target, archive)
    try:
        prefix = "Resources/xsystem4/"
        for item in bundle.infolist():
            if item.is_dir() or not item.filename.startswith(prefix):
                continue
            relative = item.filename[len(prefix):]
            if not relative or Path(relative).is_absolute() or ".." in Path(relative).parts:
                raise SystemExit(f"Unsafe worker bundle path: {item.filename}")
            destination = work / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_bytes(bundle.read(item))
        for required in ("xsystem4.exe", "fonts", "shaders", "debugger.scm"):
            if not (work / required).exists():
                raise SystemExit(f"Worker bundle is missing {required}")
    finally:
        bundle.close()
        archive.unlink(missing_ok=True)
    os.environ["SHINKI_XSYSTEM4_WORKER"] = str(work.resolve())
with (args.out / "cargo.jsonl").open("wb") as log:
    subprocess.run(["cargo", "build", "--locked", "--release", "--lib",
                    "--target", args.target, "--message-format=json-render-diagnostics"],
                   cwd=ROOT, stdout=log, check=True)
