"""Run from any directory with a built legacy_trace executable."""
import itertools
from pathlib import Path
import subprocess
import sys
import tempfile

ref = "595f24f3cb839c5362b638ea2e214877b4551d0c"
repo = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    for name in ("single_vault", "pairing_vault"):
        for suffix in ("hpp", "cpp"):
            file = f"{name}.{suffix}"
            (root / file).write_bytes(subprocess.check_output(
                ["git", "show", f"{ref}:model/{file}"], cwd=repo))
    old = root / "baseline"
    sdk = ["-isysroot", sys.argv[3]] if len(sys.argv) > 3 and sys.argv[3] else []
    subprocess.run([sys.argv[2], *sdk, "-std=c++17", "-I", temp, str(repo / "tests/legacy_trace.cpp"),
                    "single_vault.cpp", "pairing_vault.cpp", "-o", str(old)], cwd=temp, check=True)
    for name, binary in (("old", old), ("new", sys.argv[1])):
        with (root / name).open("wb") as out:
            subprocess.run([binary], stdout=out, check=True, timeout=60)
    with (root / "old").open() as a, (root / "new").open() as b:
        count = 0
        for count, (x, y) in enumerate(itertools.zip_longest(a, b), 1):
            if x != y:
                raise ValueError(f"{ref} record {count}, expected {x!r}, actual {y!r}")
        if count != 160192:
            raise ValueError(f"Unexpected coverage {count}")
        print(ref, count, "matching records")
