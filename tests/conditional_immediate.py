"""Run after building dtlcompiler in src. All compiler output stays in a temporary directory."""

from pathlib import Path
import re
import subprocess
import tempfile


compiler = Path(__file__).resolve().parents[1] / "src" / "dtlcompiler"


def compile_case(condition, nested=False, reject=False):
    body = f"if ({condition}) {{ out = i; }} else {{ out = 0x40; }}" if condition else "out = i;"
    body = f"for (int i = 0; i < 16; i++) {{ {body} }}"
    if nested:
        body = f"for (int j = 0; j < 4; j++) {{ {body} }}"
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp) / "test.dtl"
        source.write_text(f"DTL<4096> kernel = {{ {body} }}\nactive kernel;\n")
        result = subprocess.run([compiler], cwd=tmp, text=True, capture_output=True)
        writes = Path(tmp) / "regwrites_bw.out"
        if reject:
            assert "syntax error" in result.stderr and not writes.exists(), condition
            return
        assert result.returncode == 0 and writes.exists(), result.stdout + result.stderr
        registers = {}
        for line in writes.read_text().splitlines():
            match = re.fullmatch(r"WRITE_UINT(\d+)\(\s*(0x\w+),(0x\w+)\);", line)
            assert match, line
            bits, address, value = match.groups()
            registers[int(address, 16) - 0x4000000] = (int(bits), int(value, 16))
        return registers


def main():
    for op, code in [("<", 3), (">", 4), ("<=", 5), (">=", 6)]:
        for literal in ["2", "0", "0x80000000", "0xffffffff", "4294967295"]:
            regs = compile_case(f"i {op} {literal}")
            assert regs[0xf01] == (8, 2) and regs[0xf03] == (8, 1)
            assert regs[0xf04] == (8, code)
            assert regs[0xf05] == (8, 0) and 0xf06 not in regs
            assert regs[0xf20] == (32, int(literal, 0)) and regs[0xf24] == (8, 1)
            assert regs[0x1b8] == (32, 0x40)  # Output constant stays independent.
        regs = compile_case(f"i {op} j", nested=True)
        assert regs[0xf04] == (8, code)
        assert regs[0xf05] == (8, 0) and regs[0xf06] == (8, 1)
        assert regs[0xf20] == (32, 0) and regs[0xf24] == (8, 0)
    assert compile_case(None)[0xf24] == (8, 0)
    for invalid in ["-1", "4294967296", "0x100000000"]:
        compile_case(f"i < {invalid}", reject=True)
    print("PASS: 20 immediate comparisons, 4 loop comparisons, unconditional output, 3 invalid literals")


if __name__ == "__main__":
    main()
