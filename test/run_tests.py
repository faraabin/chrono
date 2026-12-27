"""Run Chrono, ChronoHr, ChronoLong and ChronoFn Unity suites on a host."""
import argparse
import itertools
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass

ROOT = Path(__file__).resolve().parents[1]
TEST = ROOT / "test"
MODULES = ("chrono", "hr", "long", "fn")
SOURCES = ("VARIABLE", "FUNCTION")
MODES = ("UP", "DOWN")
MAX32 = 2**32 - 1


@dataclass(frozen=True)
class Case:
    source: str
    mode: str
    ns: str
    width: int = 32
    top: int = MAX32
    full: bool = True
    result: str = "uint32_t"


def matrix(module):
    if module == "hr":
        clocks = [(w, top, "(100.0 / 48.0)", True) for w, top in
                  [(32, MAX32), (8, 15), (16, 9999), (16, 65535)]]
        clocks += [(32, MAX32, "10.0", False), (64, 2**40 - 1, "1.0", True)]
        for clock, source, mode, result in itertools.product(
                clocks, SOURCES, MODES, ("float", "double")):
            width, top, ns, full = clock
            yield Case(source, mode, ns, width, top, full, result)
        for source in SOURCES:
            yield Case(source, "UP", "10.0", top=0, result="float")
            yield Case(source, "UP", "0.0", result="float")
    elif module == "chrono":
        for ns, source, mode in itertools.product(
                (1000, 100, 10000, 1000000, 10000000, 1000000000, 2000000000), SOURCES, MODES):
            yield Case(source, mode, f"{ns}U")
    elif module == "long":
        for ns, source, mode in itertools.product((1000, 100, 1000000), SOURCES, MODES):
            yield Case(source, mode, f"{ns}U")
        for source, mode in itertools.product(SOURCES, MODES):
            yield Case(source, mode, "1000000U", 16, 9999)
    elif module == "fn":
        for ns, mode in itertools.product((1000, 100), MODES):
            yield Case("FUNCTION", mode, f"{ns}U")


def configuration(module, case):
    hr = module == "hr"
    name = "chrono_hr_config" if hr else "chrono_config"
    template = (ROOT / "template" / (name + "_template.h")).read_text(encoding="utf-8-sig")
    prefix = "CHRONO_HR_" if hr else "CHRONO_"
    suffix = "ULL" if case.width == 64 else "U"
    values = {
        prefix + "TICK_TYPE": "TICK_TYPE_" + case.source,
        prefix + "TICK_COUNTERMODE": "TICK_COUNTERMODE_" + case.mode,
        prefix + "TICK_TOP_VALUE": f"({case.top}{suffix})",
        prefix + "TICK_TO_NANOSECOND_COEF": f"({case.ns})",
        prefix + "USE_FULL_ASSERT": "" if case.full else None,
        "tick_hr_type" if hr else "tick_type": f"uint{case.width}_t",
    }
    if hr:
        values["timeNs_type"] = case.result
    for key, value in values.items():
        line = "" if value is None else f"#define {key} {value}".rstrip()
        template, count = re.subn(rf"^[ \t]*#define[ \t]+{key}\b.*$", line, template, flags=re.M)
        if count != 1:
            raise ValueError(f"Expected exactly one definition of {key} in {name}_template.h")
    return name + ".h", template


def prepare(module, directory):
    """Isolate local project headers and host-only adapters from each build."""
    directory.mkdir()
    sources = []
    stem = "chrono_hr" if module == "hr" else "chrono"
    library = ROOT / "hr" if module == "hr" else ROOT
    for ext in (".c", ".h"):
        shutil.copyfile(library / (stem + ext), directory / (stem + ext))
    sources.append(directory / (stem + ".c"))
    if module == "hr":
        return [*sources, TEST / "test_chrono_hr.c"]
    if module == "fn":
        shutil.copyfile(TEST / "host/faraabin_stub.h", directory / "faraabin.h")
        for ext in (".c", ".h"):
            shutil.copyfile(ROOT / "fn" / ("chrono_fn" + ext), directory / ("chrono_fn" + ext))
        return [*sources, directory / "chrono_fn.c", TEST / "host/test_chrono_fn.c"]
    if module == "long":
        sources.extend([ROOT / "long/chrono_long.c", TEST / "test_chrono_long.c"])
        entry = "fTestChronoLong_Run"
        header = "test_chrono_long.h"
    else:
        # Keep the original suite intact. Unity's RUN_TEST_GROUP declares the
        # runner before its static definition. Provide matching linkage first.
        suite = (TEST / "test_chrono.c").read_text(encoding="utf-8-sig")
        groups = re.findall(r"^TEST_GROUP\((\w+)\);", suite, re.M)
        preamble = "".join(f"static void TEST_{g}_GROUP_RUNNER(void);\n" for g in groups)
        suite = suite.replace(r'"..\chrono.h"', '"chrono.h"')
        adapter = directory / "test_chrono.c"
        adapter.write_text(preamble + '#line 1 "test/test_chrono.c"\n' + suite, encoding="utf-8")
        sources.append(adapter)
        entry = "fTestChrono_Run"
        header = "test_chrono.h"
    main = directory / "main.c"
    main.write_text(f'#include "{header}"\nint main(int argc, char **argv) {{\n'
                    f'  return {entry}(argc, (const char **)argv);\n}}\n', encoding="ascii")
    return [*sources, main]


def run(cmd, limit):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          text=True, errors="replace", timeout=limit)


def run_suite(module, args, work, logs, flags, objects):
    directory = work / module
    sources = prepare(module, directory)
    exe = directory / ("check.exe" if os.name == "nt" else "check")
    cmd = [*flags, "-Wall", "-Wextra", f"-I{directory}", f"-I{ROOT}", f"-I{TEST}"]
    if module == "hr":
        cmd.append("-DTEST_CHRONO_HR_MAIN")
    if module == "long":
        cmd.append(f"-I{ROOT / 'long'}")
    cmd.extend([*sources, *objects, "-o", exe])
    if os.name != "nt":
        cmd.append("-lm")
    cases = list(matrix(module))
    if args.smoke:
        cases = cases[:1]
    total = failures = ignored = bad = 0
    for number, case in enumerate(cases, 1):
        tag = f"{module}-{number:02d}-{case.source}-{case.mode}"
        config_name, header = configuration(module, case)
        (directory / config_name).write_text(header, encoding="utf-8")
        (logs / (tag + ".h")).write_text(header, encoding="utf-8")
        text = ""
        status = "BUILD FAIL"
        try:
            compiled = run(cmd, 60)
            text = compiled.stdout
            if compiled.returncode == 0:
                status = "TEST FAIL"
                tested = run([exe, "-v"], args.timeout)
                text += tested.stdout
                counts = re.search(r"(\d+) Tests (\d+) Failures (\d+) Ignored", tested.stdout)
                if counts:
                    n, f, i = map(int, counts.groups())
                    total += n
                    failures += f
                    ignored += i
                    if n and not (f or i or tested.returncode):
                        status = f"PASS {n}"
        except subprocess.TimeoutExpired as error:
            status = "TIMEOUT"
            text += (error.stdout or b"").decode(errors="replace") + str(error)
        (logs / (tag + ".log")).write_text(text, encoding="utf-8")
        bad += int(not status.startswith("PASS"))
        record = f"{tag} {case} {status}"
        print(record, flush=True)
        with (logs / "summary.txt").open("a", encoding="utf-8") as file:
            print(record, file=file)
    return len(cases), total, failures, ignored, bad


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--module", choices=(*MODULES, "all"), default="all")
    parser.add_argument("--unity", type=Path, default=os.environ.get("UNITY_ROOT"),
                        help="Unity root containing src and extras (or set UNITY_ROOT)")
    parser.add_argument("--cc", default=os.environ.get("CC", "clang"))
    parser.add_argument("--output", type=Path, help="Parent directory for logs and generated headers")
    parser.add_argument("--timeout", type=int, default=10, help="Seconds per test binary")
    parser.add_argument("--smoke", action="store_true", help="Run one configuration per selected module")
    args = parser.parse_args()
    if not args.unity or args.timeout < 1:
        parser.error("Provide --unity or UNITY_ROOT, and a positive timeout")
    compiler = shutil.which(args.cc)
    if not compiler:
        parser.error(f"Compiler not found: {args.cc}")
    unity = args.unity.resolve()
    parts = [unity / name for name in ("src", "extras/fixture/src", "extras/memory/src")]
    units = [d / name for d, name in zip(parts, ("unity.c", "unity_fixture.c", "unity_memory.c"))]
    for unit in units:
        if not unit.is_file():
            parser.error(f"Missing Unity source: {unit}")
    if args.output:
        args.output.mkdir(parents=True, exist_ok=True)
    logs = Path(tempfile.mkdtemp(prefix="chrono-tests-", dir=args.output))
    print("Logs:", logs, flush=True)
    version = run([compiler, "--version"], 10).stdout.splitlines()[0]
    summary = logs / "summary.txt"
    summary.write_text(f"{version}\nUnity: {unity}\n", encoding="utf-8")
    modules = MODULES if args.module == "all" else (args.module,)
    results = {}
    with tempfile.TemporaryDirectory(prefix="chrono-build-") as work:
        flags = [compiler, "-std=c11", "-O2", "-DUNITY_SUPPORT_64", *[f"-I{d}" for d in parts]]
        objects = []
        for unit in units:
            obj = Path(work) / (unit.stem + ".o")
            subprocess.run([*flags, "-c", unit, "-o", obj], check=True, timeout=60)
            objects.append(obj)
        for module in modules:
            results[module] = run_suite(module, args, Path(work), logs, flags, objects)
    results["TOTAL"] = tuple(map(sum, zip(*results.values())))
    with summary.open("a", encoding="utf-8") as file:
        for name, (cases, tests, failed, ignored, bad) in results.items():
            line = (f"{name}: {cases} configurations, {tests} tests, {failed} failures, "
                    f"{ignored} ignored, {bad} failed configurations")
            print(line)
            print(line, file=file)
    return int(results["TOTAL"][-1] != 0)


if __name__ == "__main__":
    sys.exit(main())
