"""Verify pure Chrono APIs against Python integers and exact fractions."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
import itertools
import math
import os
from pathlib import Path
import random
import subprocess
import tempfile

from run_tests import Case, MODES, ROOT, TEST, configuration

MAX = 2**64 - 1
PERIODS = (1, 10, 100, 125, 250, 400, 500, 1000, 2000, 10000, 333, 2**32 - 1)


def vectors(width, top, ns, full=True):
    if not top or not ns:
        return
    rng = random.Random((top << 32) + ns)
    if top > 255:
        edges = (0, 1, top - 1, top)
        pairs = list(itertools.product(edges, repeat=2))
        pairs.extend((rng.randrange(top + 1), rng.randrange(top + 1)) for _ in range(100))
        for t, d in pairs:
            yield f"2 {t} {d} {(t+d) % (top+1)} {(t-d) % (top+1)}"
    for unit, scale in enumerate((1, 1000, 10**6, 10**9)):
        values = {0, 1, 2, 3, 2**32 - 1, MAX, MAX // scale, MAX // scale + 1}
        for t in (0, 1, 2, top - 1, top, top + 1, MAX // scale):
            for offset in (-1, 0, 1):
                values.add(t * ns // scale + offset)
                values.add((2*t + 1) * ns // (2*scale) + offset)
        values.update(rng.randrange(min(MAX, top * ns // scale + 2) + 1) for _ in range(32))
        for x in sorted(values):
            if 0 <= x <= MAX // scale:
                ticks = x * scale // ns
                valid = ticks <= top
                if valid or full:
                    yield f"0 {unit} {x} {int(valid)} {min(ticks, MAX)}"
        for x in (0, 1, 10, 15, top, 2**width - 1, rng.getrandbits(width)):
            exact = float(Fraction(x * ns, scale))
            tolerance = 2 * math.ulp(exact) if x else 0
            yield f"1 {unit} {x} {exact-tolerance} {exact+tolerance}"
    yield "3"


def check(case, cc, opt):
    width, top, ns, mode = case
    full = mode == "UP" or not ns or not top
    name, config = configuration("chrono", Case("VARIABLE", mode, f"{ns}U", width, top, full))
    with tempfile.TemporaryDirectory() as work:
        path = Path(work)
        (path / name).write_text(config, encoding="utf-8")
        exe = path / "duration.exe"
        args = [cc, "-std=c11", "-O" + opt, "-I.", "-I", ROOT,
                TEST / "host/test_duration.c", "-o", exe]
        data = list(vectors(width, top, ns, full))
        try:
            subprocess.run(args, cwd=path, check=True, timeout=60)
            subprocess.run([exe], cwd=path, input="\n".join(data), text=True, check=True, timeout=30)
        except subprocess.SubprocessError as error:
            raise RuntimeError(f"Failed {case} at O{opt}") from error
        return sum(row.startswith("0 ") for row in data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default=os.environ.get("CC", "clang"))
    parser.add_argument("--opt", choices="023", default="2")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    cases = [(w, top, ns, mode) for w in (8, 16, 32, 64)
             for top in (1, 199, 2**w - 3, 2**w - 1) for ns in PERIODS for mode in MODES]
    cases.extend([(32, 0, 100, "UP"), (32, 199, 0, "DOWN")])
    with ThreadPoolExecutor(args.jobs) as pool:
        total = sum(pool.map(lambda c: check(c, args.cc, args.opt), cases))
    print(f"O{args.opt}: {len(cases)} configurations, {total} integer conversions passed")
