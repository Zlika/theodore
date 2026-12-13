#!/usr/bin/env python3
"""Non-regression test runner for the theodore libretro core.

Builds the core and the C test harness, then runs each test in a separate
process (isolation: a crash in one test does not impact the others) and
aggregates the TAP results.

Usage:
    python3 tests/run_tests.py                 # build + run all tests
    python3 tests/run_tests.py -k disk         # run tests matching 'disk'
    python3 tests/run_tests.py --list          # list the tests
    python3 tests/run_tests.py --skip-build    # do not rebuild the core
    python3 tests/run_tests.py -v              # show the core log of each test

Only supported on Linux.
"""

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import time

TESTS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(TESTS_DIR)
BUILD_DIR = os.path.join(TESTS_DIR, "build")
CORE_PATH = os.path.join(ROOT_DIR, "theodore_libretro.so")
HARNESS_PATH = os.path.join(BUILD_DIR, "harness")
TEST_TIMEOUT_S = 60

TAP_RESULT_RE = re.compile(r"^(not )?ok \d+ - (.+)$")


def info(msg):
    print(f"\033[1m{msg}\033[0m")


def ok(msg):
    print(f"\033[32m{msg}\033[0m")


def fail(msg):
    print(f"\033[31m{msg}\033[0m")


def build_core():
    """Builds the libretro core with make. Returns True on success."""
    info("Building the core...")
    result = subprocess.run(["make", "-C", ROOT_DIR])
    if result.returncode != 0 or not os.path.exists(CORE_PATH):
        fail("Core build failed.")
        return False
    ok("Core built: " + os.path.relpath(CORE_PATH, ROOT_DIR))
    return True


def build_harness():
    """Compiles the C test harness. Returns True on success."""
    info("Building the test harness...")
    os.makedirs(BUILD_DIR, exist_ok=True)
    sources = sorted(glob.glob(os.path.join(TESTS_DIR, "test_*.c")))
    cmd = [
        "cc", "-std=gnu99", "-O1", "-g", "-Wall", "-Wextra",
        "-I", os.path.join(ROOT_DIR, "src"),
        "-I", os.path.join(ROOT_DIR, "src", "libretro-common", "include"),
        os.path.join(TESTS_DIR, "harness.c"),
        os.path.join(TESTS_DIR, "tests_main.c"),
    ] + sources + ["-o", HARNESS_PATH, "-ldl"]
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0 or not os.path.exists(HARNESS_PATH):
        print(result.stdout)
        print(result.stderr)
        fail("Test harness build failed.")
        return False
    ok("Harness built: " + os.path.relpath(HARNESS_PATH, ROOT_DIR))
    return True


def list_tests():
    """Returns the list of the test names (suite/test)."""
    result = subprocess.run(
        [HARNESS_PATH, "--core", CORE_PATH, "--list"],
        capture_output=True, text=True, timeout=TEST_TIMEOUT_S)
    if result.returncode != 0:
        fail("Cannot list the tests:\n" + result.stderr)
        sys.exit(1)
    return [line.strip() for line in result.stdout.splitlines() if line.strip()]


def run_test(name, verbose):
    """Runs one test in a dedicated process.

    Returns (passed, failure_diagnostics, all_diagnostic_lines)."""
    cmd = [HARNESS_PATH, "--core", CORE_PATH, "--run", name]
    if verbose:
        cmd.append("--verbose")
    try:
        result = subprocess.run(
            cmd, capture_output=True, text=True, timeout=TEST_TIMEOUT_S)
    except subprocess.TimeoutExpired:
        return False, [f"Test timed out after {TEST_TIMEOUT_S}s."], []
    all_lines = []
    passed = None
    for line in result.stdout.splitlines():
        match = TAP_RESULT_RE.match(line)
        if match:
            passed = (match.group(1) is None)
        elif line.startswith("  # "):
            all_lines.append(line[4:])
    if passed is None:
        # No TAP result: the harness crashed or did not run the test
        passed = False
        if result.returncode != 0:
            all_lines.append(f"Harness exited with code {result.returncode}.")
        stderr_tail = "\n".join(result.stderr.splitlines()[-5:])
        if stderr_tail:
            all_lines.append("stderr:\n" + stderr_tail)
    failure_diagnostics = [l for l in all_lines
                           if l.startswith("FAIL:")
                           or l.startswith("Harness exited")
                           or l.startswith("stderr")]
    return passed, failure_diagnostics, all_lines


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-k", metavar="PATTERN", default=None,
                        help="only run tests whose name contains PATTERN")
    parser.add_argument("--list", action="store_true",
                        help="list the tests and exit")
    parser.add_argument("--skip-build", action="store_true",
                        help="do not rebuild the core")
    parser.add_argument("-v", "--verbose", action="store_true",
                        help="show the core log of each test")
    args = parser.parse_args()

    if sys.platform != "linux":
        fail("The tests are only supported on Linux.")
        return 1

    if not args.skip_build and not build_core():
        return 1
    if not build_harness():
        return 1

    tests = list_tests()
    if args.k:
        tests = [t for t in tests if args.k in t]
    if args.list:
        print("\n".join(tests))
        return 0
    if not tests:
        fail("No test found" + (f" matching '{args.k}'." if args.k else "."))
        return 1

    info(f"\nRunning {len(tests)} test(s)...\n")
    nb_failed = 0
    for name in tests:
        start = time.monotonic()
        passed, failure_diag, all_diag = run_test(name, args.verbose)
        duration = time.monotonic() - start
        if passed:
            ok(f"PASS  {name} ({duration:.1f}s)")
            if args.verbose:
                for d in all_diag:
                    print("      " + d.replace("\n", "\n      "))
        else:
            nb_failed += 1
            fail(f"FAIL  {name} ({duration:.1f}s)")
            for d in failure_diag:
                print("      " + d.replace("\n", "\n      "))
    print()
    if nb_failed:
        fail(f"{len(tests) - nb_failed}/{len(tests)} tests passed.")
        return 1
    ok(f"All the {len(tests)} tests passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
