#!/usr/bin/env python3
"""Transcript tests: tests/NAME.in is fed to the binary; what it prints must equal tests/NAME.out.
./test.py [NAME...]         run all tests or the named ones, show a diff for each failure
./test.py accept [NAME...]  record the current output as tests/NAME.out"""
import difflib, subprocess, sys
from pathlib import Path

BINARY = "./j4th"
TESTS = Path("tests")
LIMIT = 10  # seconds, then the run counts as hung

def run(source):
    """Return stdout and stderr of one run as bytes; a bad end adds a last line saying how."""
    try:
        done = subprocess.run([BINARY], input=source.read_bytes(), timeout=LIMIT,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        output, status = done.stdout, done.returncode
        end = f"exit status {status}" if status > 0 else f"killed by signal {-status}"
    except subprocess.TimeoutExpired as hung:
        output, status, end = hung.stdout or b"", None, f"timeout after {LIMIT} s"
    if status == 0:
        return output
    if output and not output.endswith(b"\n"):
        output += b"\n"
    return output + f"[{end}]\n".encode()

sys.stdout.reconfigure(errors="backslashreplace")
accept = sys.argv[1:2] == ["accept"]
names = sys.argv[2 if accept else 1:] or sorted(p.stem for p in TESTS.glob("*.in") if p.is_file())
failed = 0
for name in names:
    source, accepted = TESTS / f"{name}.in", TESTS / f"{name}.out"
    old = accepted.read_bytes() if accepted.is_file() else None
    new = run(source) if source.is_file() else None
    kind = "new" if old is None else "changed"
    if new is None:
        failed += 1
        print(f"{name}: no {source}")
    elif accept and new != old:
        accepted.write_bytes(new)
        print(f"{name}: {kind}, accepted")
    elif new != old:
        failed += 1
        print(f"{name}: {kind}")
        for line in difflib.diff_bytes(difflib.unified_diff, (old or b"").split(b"\n"),
                                       new.split(b"\n"), b"accepted", b"current", lineterm=b""):
            print("    " + line.decode(errors="backslashreplace"))
print(f"{len(names) - failed} passed, {failed} failed")
sys.exit(1 if failed else 0)
