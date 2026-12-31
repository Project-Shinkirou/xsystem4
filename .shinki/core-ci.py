"""Build a single target. CoreKit verifies the closure and stages release artifacts."""
import argparse
import json
from pathlib import Path
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument("--target", required=True, choices=[row["target"] for row in json.loads(Path(__file__).with_name("targets.json").read_bytes())])
parser.add_argument("--mode", required=True, choices=["standalone"])
parser.add_argument("--out", required=True, type=Path)
args = parser.parse_args()
args.out.mkdir(parents=True, exist_ok=True)
with (args.out / "cargo.jsonl").open("wb") as log:
    subprocess.run(["cargo", "build", "--locked", "--release", "--lib",
                    "--target", args.target, "--message-format=json-render-diagnostics"],
                   cwd=Path(__file__).resolve().parents[1], stdout=log, check=True)
