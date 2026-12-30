"""Check the binary64 contract independently with exact Python rationals."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
import math
import os
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile

from run_duration import PERIODS, MAX
from run_tests import Case, ROOT, TEST, configuration

SCALES = (1, 1000, 10**6, 10**9)


def reference(x, unit, ns):
    if not math.isfinite(x) or x >= 2**96:
        return None
    if x < 0:
        return None
    # Round each operation separately to binary64 before truncating.
    product = float(Fraction(x) * unit)
    ticks = int(float(Fraction(product) / ns))
    return ticks


def vectors(case, stats):
    ns, top = int(case.ns[:-1]), case.top
    rng = random.Random(top ^ ns)

    def row(u, x, t=0):
        bits, = struct.unpack('=Q', struct.pack('=d', x))
        q = reference(x, 1000 if u == 5 else SCALES[u], ns)
        if q is None or q > top:
            if not case.full:
                return
            q = 0
        if u == 5:
            stats[0] += 1
            stats[1] += int(q != t)
        yield f"{u} {bits} {q} {t}"

    if not ns or not top:
        yield "4 0 0 0"
        return
    for u, scale in enumerate(SCALES):
        values = [0., -0., -1., -math.ulp(0.), math.nan, math.inf, -math.inf,
                  math.ulp(0.), sys.float_info.min, sys.float_info.max,
                  .1, .2, .3, .4, .5, .8, 1., 1.2, 1.25, 1.5, 2., 12.75]
        for t in (0, 1, 2, 3, top-1, top, top+1, 2**32, 2**53, 2**64):
            for h in (2*t, 2*t+1):
                x = float(Fraction(h*ns, 2*scale))
                values.extend((math.nextafter(x, 0.), x, math.nextafter(x, math.inf)))
        for e in range(-32, 97):
            values.extend((2.**e, math.ldexp(1+rng.random(), e)))
        # Include grid midpoints that round to an even significand.
        for e in (-3, -2, 0, 3, 10, 20, 30):
            t = (2**(52+e) * scale) // ns
            for h in range(2*t, 2*t+10):
                x = float(Fraction(h*ns, 2*scale))
                values.extend((math.nextafter(x, 0.), x, math.nextafter(x, math.inf)))
        for x in values:
            yield from row(u, x)
    if top == 2**case.width-1:
        ticks = range(top+1) if case.width <= 16 else [
            0, 1, top-1, top, *[rng.randrange(top+1) for _ in range(1000)],
            *[2**i+j for i in range(1, case.width) for j in (-1, 0, 1)]]
        for t in ticks:
            yield from row(5, t * (ns / 1000.), t)
    yield "4 0 0 0"


def check(case, args):
    stats = [0, 0]
    with tempfile.TemporaryDirectory() as work:
        name, config = configuration("chrono", case)
        (Path(work) / name).write_text(config, encoding="utf8")
        exe = Path(work) / "check.exe"
        subprocess.run([args.cc, "-std=c11", "-O"+args.opt, "-I.", "-I", ROOT,
                        TEST / "host/test_double.c", "-o", exe], cwd=work, check=True)
        data = list(vectors(case, stats))
        result = subprocess.run([exe], input="\n".join(data), text=True, timeout=60)
        if result.returncode:
            raise RuntimeError(case)
    return case.width, len(data)-1, stats


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default=os.environ.get("CC", "clang"))
    parser.add_argument("--opt", default="2", choices="023")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    cases = [Case("VARIABLE", "UP" if i % 2 else "DOWN", f"{p}U", w, top, i == 3 or bool((i+j)%2))
             for w in (8, 16, 32, 64) for j, p in enumerate(PERIODS)
             for i, top in enumerate((1, 199, 2**w-3, 2**w-1))]
    cases.extend([Case("VARIABLE", "UP", "0U"), Case("VARIABLE", "DOWN", "1U", top=0)])
    cases.extend(Case("VARIABLE", "UP", f"{p}U", 64, MAX-1)
                 for p in (9, 1125, 3125000, 2**31, 2**32-2))
    with ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(lambda c: check(c, args), cases))
    print(args.opt, len(results), "configurations,", sum(r[1] for r in results), "conversions passed")
    for w in (8, 16, 32, 64):
        print(w, "round trips, truncation differences:",
              *map(sum, zip(*(s for width, _, s in results if width == w))))
