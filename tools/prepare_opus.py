"""Build Xiph's portable fixed-point codec from its upstream source lists."""
Import("env")
import hashlib
import subprocess
import tarfile
from pathlib import Path

cache = Path(env.subst("$PROJECT_DIR")) / ".pio"
cache.mkdir(exist_ok=True)
root = cache / "opus-1.5.2"
archive = cache / "opus.tgz"
digest = "65c1d2f78b9f2fb20082c38cbe47c951ad5839345876e46941612ee87f9a7ce1"
if not archive.exists():
    subprocess.run(["curl", "-fsSL", "--retry", "3", "https://downloads.xiph.org/releases/opus/opus-1.5.2.tar.gz", "-o", str(archive)], check=True)
if hashlib.sha256(archive.read_bytes()).hexdigest() != digest:
    archive.unlink()
    raise ValueError("Opus checksum mismatch, rerun build")
if not (root / ".verified").exists():
    with tarfile.open(archive) as tar:
        tar.extractall(cache, members=[m for m in tar if m.isfile() and m.name.startswith(root.name + "/") and ".." not in Path(m.name).parts])
    (root / ".verified").touch()
