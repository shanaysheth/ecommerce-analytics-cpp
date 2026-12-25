"""Builds the program and runs the unit, leak and end-to-end tests."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
SAMPLE = ROOT / "tests" / "sample"
CXX = os.environ.get("CXX", "g++")
FLAGS = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
         "-D_GLIBCXX_ASSERTIONS", "-I", str(ROOT / "src")]
if os.name == "nt":
    # Needed by the leak check: allocations made inside the C++ runtime DLL
    # would bypass the replaced operator new.
    FLAGS.append("-static")

failures = []


def build(name, extra):
    sources = sorted(str(p) for p in (ROOT / "src").glob("*.cpp") if p.name != "main.cpp")
    exe = BUILD / (name + (".exe" if os.name == "nt" else ""))
    subprocess.run([CXX, *FLAGS, *extra, *sources, "-o", str(exe)], check=True)
    return str(exe)


def run(exe, *args, stdin=""):
    return subprocess.run([exe, *args], input=stdin.encode(), capture_output=True, timeout=30)


def check(name, condition):
    if not condition:
        failures.append(name)
        print("FAIL", name)


def main():
    if not shutil.which(CXX):
        sys.exit(f"{CXX} not found; add your compiler to PATH or set CXX")
    BUILD.mkdir(exist_ok=True)
    app = build("fecom", [str(ROOT / "src" / "main.cpp")])
    unit = build("unit_tests", [str(ROOT / "tests" / "unit_tests.cpp")])
    memory = build("memory_check", [str(ROOT / "tests" / "memory_check.cpp")])

    for exe, args in ((unit, ()), (memory, (str(SAMPLE),))):
        result = run(exe, *args)
        print(result.stdout.decode().strip())
        check(Path(exe).stem, result.returncode == 0)

    def session(keys):
        result = run(app, str(SAMPLE), stdin=keys)
        check(f"exit code for {keys[:20]!r}", result.returncode == 0)
        return result.stdout.decode("utf-8").replace("\r\n", "\n")

    def expect(name, output, *lines):
        for line in lines:
            check(f"{name}: {line!r}", line in output)

    expect("load summary", session("6\n"),
           "Fecom Inc Customer List.csv: 4 rows loaded, 1 without an ID skipped, 0 bad",
           "Fecom Inc Orders.csv: 5 rows loaded, 1 bad",
           "line 7: wrong number of fields",
           "Fecom Inc Order Payments.csv: 6 rows loaded, 1 bad",
           "line 8: unreadable amount")
    expect("customer", session("1\ncust-1\n6\n"),
           "status delivered, purchased 2024-01-05 10:00, delivered 2024-01-09 15:00",
           "status shipped, purchased 2024-02-01 12:00, delivered -",
           "payment 1: credit_card, 3 installment(s), 100.10\n  payment 2: voucher",
           "Orders: 2")
    expect("quoted city", session("1\ncust-3\n6\n"), "City          : Port Sample; East, Side")
    expect("status", session("2\n1\n5\n6\n"),
           "1. canceled - 1\n2. delivered - 2\n3. shipped - 1\n4. unavailable - 1\n")
    expect("month", session("2\n2\n5\n6\n"), "1. 2024-01 - 1\n2. 2024-02 - 2\n3. 2024-03 - 2\n")
    expect("country", session("2\n3\n5\n6\n"), "1. Testland - 4\n2. Examplia - 1\n")
    expect("city", session("2\n4\n5\n6\n"),
           "1. Northport - 3\n2. Port Sample; East, Side - 1\n3. Southbay - 1\n")
    expect("totals", session("3\n1\n3\n6\n"),
           "Total of all payments              : 210.85",
           "Without cancelled and unavailable  : 160.35")
    expect("types", session("3\n2\n3\n6\n"),
           "credit_card: 3 (50.00%), 140.15 (66.47%)",
           "debit_card: 1 (16.67%), 50.00 (23.71%)",
           "voucher: 2 (33.33%), 20.70 (9.82%)")
    expect("sellers", session("4\n6\n"),
           "1. seller-a - 85.05 from 3 item(s)\n2. seller-b - 60.00 from 1 item(s)\n"
           "3. seller-c - 10.00 from 1 item(s)\n")
    expect("categories", session("5\n6\n"),
           "1. Books - 2\n2. Garden - 2\n3. Toys - 2\n4. Unknown - 1\n")

    # Bad input must neither loop nor crash.
    expect("letters", session("x\n\n99\n2\nx\n5\n3\n-1\n3\n6\n"), "Invalid choice", "Goodbye.")
    for keys in ("", "1\n", "2\n", "3\n", "1", "abc"):
        expect(f"end of input after {keys!r}", session(keys), "Goodbye.")
    expect("long ID", session("1\n" + "A" * 100000 + "\n6\n"),
           "Customer not found: " + "A" * 60 + "...", "Goodbye.")

    missing = run(app, str(ROOT / "no-such-folder"))
    check("missing folder exit code", missing.returncode == 1)
    check("missing files are all named", missing.stderr.decode().count("Cannot open") == 5)
    check("usage exit code", run(app, "a", "b").returncode == 2)

    print("All tests passed" if not failures else f"{len(failures)} check(s) failed")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
