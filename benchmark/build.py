"""Build only. Never connect to the target or write Flash."""
import argparse
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--cmsis", type=Path, default=root.parent / "fw_nucleo32_l4_faraabin_example/src/third_party/CMSIS")
parser.add_argument("--bin", type=Path, default=Path("C:/Keil_v5/ARM/ARMCLANG/bin"))
parser.add_argument("--callback", action="store_true")
parser.add_argument("--duration", choices=("100", "333", "400", "1000"), help="Add duration rows, tick period in ns")
parser.add_argument("--opt", choices=("0", "2", "3"), default="0")
args = parser.parse_args()
suffix = "" if args.opt == "0" else "_O" + args.opt
if args.duration:
    suffix += "_duration_" + args.duration
out = root / "benchmark" / (("build_callback" if args.callback else "build") + suffix)
out.mkdir(exist_ok=True)
for mod, old, new in [("chrono", "(100U)", f"({args.duration or '1000'}U)"),
                      ("chrono_hr", "(100.0 / 48.0)", "(62.5)")]:
    config = (root / "template" / (mod + "_config_template.h")).read_text(encoding="utf8")
    if config.count(old) != 1:
        raise ValueError("Check tick coefficient in " + mod)
    config = config.replace(old, new)
    if args.duration and mod == "chrono":
        config += "\n#define BENCH_DURATION 1\n"
    if args.callback:
        config = config.replace("TICK_TYPE_VARIABLE", "TICK_TYPE_FUNCTION")
    (out / (mod + "_config.h")).write_text(config, encoding="utf8")

def run(tool, *params):
    subprocess.run([args.bin / (tool + ".exe"), *params], cwd=out, check=True)

objects = []
for src in ["benchmark/main.c", "chrono.c", "hr/chrono_hr.c", "long/chrono_long.c"]:
    obj = Path(src).stem + ".o"
    run("armclang", "--target=arm-arm-none-eabi", "-mcpu=cortex-m4", "-mthumb",
        "-mfpu=fpv4-sp-d16", "-mfloat-abi=hard", "-O" + args.opt, "-std=c11",
        "-ffunction-sections", "-fdata-sections", "-I.", "-I", root,
        "-I", args.cmsis / "Core/Include", "-I", args.cmsis / "Device/ST/STM32L4xx/Include",
        "-c", root / src, "-o", obj)
    objects.append(obj)
run("armlink", "--cpu=Cortex-M4.fp", "--ro-base=0x08000000", "--rw-base=0x20000000",
    "--first=main.o(VECTORS)", "--entry=Reset_Handler", "--map", "--symbols",
    "--info=sizes", "--list=bench.map", "--callgraph", "-o", "bench.axf", *objects)
run("fromelf", "--bin", "--output=bench.bin", "bench.axf")
print(out)
