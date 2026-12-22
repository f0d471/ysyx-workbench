"""D5 acceptance for images built by tools/cpu-images.sh --all."""
from pathlib import Path
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CPU = ROOT / "am-kernels/tests/cpu-tests"
NEMU = ROOT / "nemu"
CASES = """add add-longlong bit bubble-sort crc32 div dummy fact fib goldbach
hello-str if-else leap-year load-store matrix-mul max memtest mersenne min3
mov-c movsx mul-longlong narcissistic pascal prime quick-sort recursion
select-sort shift string sub-longlong sum switch to-lower-case unalign
wanshu wrong""".split()


def matches(name, rc, output):
    traps = re.findall(r"HIT (GOOD|BAD) TRAP at pc = (0x[0-9a-f]+)", output)
    if len(traps) != 1 or "ABORT" in output or "invalid opcode" in output:
        return False
    if name == "wrong":
        return rc == 1 and traps[0] == ("BAD", "0x80000030")
    return rc == 0 and traps[0][0] == "GOOD"


def check_image(name, raw):
    with tempfile.TemporaryDirectory() as tmp:
        rebuilt = Path(tmp) / "check.bin"
        subprocess.run(["riscv64-unknown-elf-objcopy", "-S", "--set-section-flags",
                        ".bss=alloc,contents", "-O", "binary", raw.with_suffix(".elf"),
                        rebuilt], check=True)
        if rebuilt.read_bytes() != raw.read_bytes():
            raise SystemExit(f"{name}: ELF and raw image differ (rebuild before insert-arg)")
    result = subprocess.run(["build/riscv32-nemu-interpreter", "-b", "-l", "/dev/null", raw],
                            cwd=NEMU, capture_output=True, text=True, timeout=30)
    output = re.sub(r"\x1b\[[0-9;]*m", "", result.stdout + result.stderr)
    if not matches(name, result.returncode, output):
        raise SystemExit(f"{name}: exit {result.returncode}\n{output[-1200:]}")
    print(name, result.returncode, re.search(r"HIT .*? TRAP at pc = \w+", output)[0])


if __name__ == "__main__":
    if os.getenv("STUDYLAB_PROJECT") != "ysyx":
        raise SystemExit("Use the ysyx sandbox")
    actual = {p.stem for p in (CPU / "tests").glob("*.c")}
    if actual != set(CASES):
        raise SystemExit(f"Review cpu-tests manifest: {actual ^ set(CASES)}")
    for case in CASES:
        check_image(case, CPU / f"build/{case}-riscv32-nemu.bin")
    print("D5: 36 GOOD + wrong BAD")
