"""Report linked functions and optional DWT dumps from the two builds."""
import argparse
import re
import struct
from pathlib import Path

here = Path(__file__).resolve().parent
labels = """empty PRIMASK GetTick ContinuousMaker_Run ContinuousMaker_Run+PRIMASK
GetContinuousTick GetContinuousTickUs GetContinuousTickMs Start Long_Start ElapsedUs
Long_ElapsedMs Stop IsTimeout GetContinuousTick+wrap ContinuousMaker_Run+wrap
Hr_GetTick Hr_ContinuousMaker_Run Hr_GetContinuousTick Hr_GetContinuousTickNs
Hr_Start Hr_ElapsedNs Hr_GetContinuousTick+wrap Hr_ContinuousMaker_Run+wrap""".split()

parser = argparse.ArgumentParser()
parser.add_argument("--ram", action="store_true")
parser.add_argument("--double", action="store_true")
parser.add_argument("--duration", choices=("100", "333", "400", "1000"))
parser.add_argument("--opt", choices=("0", "2", "3"), default="0")
parser.add_argument("--unchecked", action="store_true", help="Run valid durations without full assertions")
args = parser.parse_args()
if args.unchecked and not args.duration:
    parser.error("--unchecked requires --duration")
if args.double and not args.duration:
    parser.error("--double requires --duration")
suffix = "" if args.opt == "0" else "_O" + args.opt
suffix += ("_ram" if args.ram else "") + ("_double" if args.double else "")
if args.duration:
    suffix += ("_unchecked" if args.unchecked else "") + "_duration_" + args.duration
    labels.extend("Store Load64 UsFixed UsVariable UsOverflow Add Sub Span TicksToUs MultiplyDivide".split())
    if args.double:
        labels.extend("DoubleFixed DoubleVariable Negative Overflow".split())
    if args.unchecked:
        labels = [label for label in labels if label not in ("UsOverflow", "Negative", "Overflow")]
for folder in ("build", "build_callback"):
    path = here / (folder + suffix)
    if (args.duration or args.ram) and folder == "build_callback" and not path.exists():
        continue
    graph = (path / "bench.htm").read_text()
    print(path.name)
    for name, size, stack in re.findall(
            r"(fChrono\w+)</STRONG> \(Thumb, (\d+) bytes, Stack size (\d+) bytes", graph):
        print(f"| {name} | {size} | {stack} |")
    dump = path / "results.bin"
    if not dump.exists():
        continue
    if dump.stat().st_mtime < (path / "bench.axf").stat().st_mtime:
        raise ValueError("Stale results")
    data = struct.unpack(f"<{7 + 101 * len(labels)}I", dump.read_bytes())
    magic, clock, flash, failures, *sizes = data[:7]
    if magic != 0x4348524F or failures or clock & 0x3FFF != 5:
        raise ValueError(data[:7])
    print("CFGR, ACR, object sizes", hex(clock), hex(flash), sizes)
    rows = [sorted(data[i:i+101]) for i in range(7, len(data), 101)]
    baseline = rows[0][50]
    for label, values in zip(labels, rows, strict=True):
        if not values[0] or values[-1] > 16000000:
            raise ValueError(label)
        net = values[50] - baseline
        print(f"| {label} | {values[0]} | {values[50]} | {values[99]} | {values[100]} | {net} | {net/16:.4f} |")
