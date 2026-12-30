"""Check C/C++ interoperability and 64-bit tick boundaries without Unity."""
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

from run_tests import Case, ROOT, SOURCES, TEST, configuration

CC = os.environ.get("CC", "clang")
CXX = os.environ.get("CXX", "clang++")
STANDARDS = ("c++98", "c++11", "c++17", "c++20")
MODULES = ("chrono.c", "hr/chrono_hr.c", "long/chrono_long.c", "fn/chrono_fn.c")


def check_config(directory):
    """Test the base header alone, with and without runtime assertions."""
    invalid = {
        "CHRONO_TICK_TOP_VALUE": ("0U", "(-1)", "1.5", None),
        "CHRONO_TICK_TO_NANOSECOND_COEF": ("0U", "(-1)", "4294967296ULL", "0.5", None),
        "CHRONO_TICK_TYPE": ("0", "3", "UNKNOWN_SOURCE", None),
        "CHRONO_TICK_COUNTERMODE": ("2", "(-1)", None),
    }
    source = '#include "chrono.h"\n'
    count = 0
    for full in (True, False):
        name, config = configuration("chrono", Case("VARIABLE", "UP", "4294967295U", 16, 65535, full))
        for compiler, lang, standard in ((CC, "c", "c11"), (CXX, "c++", "c++98")):
            cmd = [compiler, "-x", lang, "-std=" + standard, "-I.", "-I", ROOT, "-fsyntax-only", "-"]
            # Prove the same compiler accepts a valid header before testing failures.
            (directory / name).write_text(config, encoding="utf-8")
            subprocess.run(cmd, input=source, cwd=directory, text=True, check=True, timeout=30)
            for key, values in invalid.items():
                for value in values:
                    bad = config + f"\n#undef {key}\n"
                    if value is not None:
                        bad += f"#define {key} {value}\n"
                    (directory / name).write_text(bad, encoding="utf-8")
                    result = subprocess.run(cmd, input=source, cwd=directory, text=True,
                                            capture_output=True, timeout=30)
                    if result.returncode == 0 or "error:" not in result.stderr:
                        raise AssertionError((lang, full, key, value, result.stderr))
                    count += 1
    print("PASS", count, "invalid configurations rejected")


def check(directory):
    def run(*args):
        subprocess.run(args, cwd=directory, check=True, timeout=30)

    def configure(module, case):
        name, text = configuration(module, case)
        (directory / name).write_text(text, encoding="utf-8")

    check_config(directory)
    shutil.copyfile(TEST / "host/faraabin_stub.h", directory / "faraabin.h")
    flags = ["-pedantic-errors", "-I.", "-I", ROOT]
    exe = directory / "check.exe"
    for source in SOURCES:
        configure("chrono", Case(source, "UP", "1000U", top=9999))
        configure("hr", Case(source, "UP", "1.0", result="float"))
        for language in ("c11", *STANDARDS):
            objects = []
            for module in MODULES:
                obj = Path(module).stem + ".o"
                compiler = [CC, "-x", "c"] if language == "c11" else [CXX, "-x", "c++"]
                run(*compiler, "-std=" + language, *flags, "-c", ROOT / module, "-o", obj)
                objects.append(obj)
            for standard in STANDARDS if language == "c11" else (language,):
                run(CXX, "-std=" + standard, *flags, TEST / "host/test_chrono_cpp.cpp",
                    *objects, "-o", exe)
                run(exe)
                print("PASS", source, language, standard)

    for mode, ns in [("UP", "1000U"), ("DOWN", "1000U")]:
        configure("chrono", Case("VARIABLE", mode, ns, 64, 2**64 - 1))
        run(CC, "-std=c11", "-Werror=division-by-zero", *flags, ROOT / "chrono.c", TEST / "host/test_chrono_tick64.c",
            "-o", exe)
        run(exe)
        print("PASS", mode, "uint64_t", ns)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        check(Path(work))
