#!/usr/bin/env python3
"""C-FR-04: 크기, 힙·스택, 결정적 실행 시간(-icount)을 측정해 build/perf-report.md로 남긴다."""
import re, subprocess, sys, time, pexpect

ELF = sys.argv[1] if len(sys.argv) > 1 else "build/app.elf"
QEMU = ["qemu-system-arm", "-machine", "mps2-an521", "-cpu", "cortex-m33", "-nographic",
        "-monitor", "none", "-serial", "stdio", "-kernel", ELF, "-icount", "shift=0,sleep=off"]

def sh(cmd):
    return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout

def measure():
    p = pexpect.spawn(QEMU[0], QEMU[1:], encoding="utf-8", timeout=10)
    p.expect(r"timer_ticks=(\d+)")      # 부팅 시 자동 측정 (입력과 무관해 결정적)
    out = {"bench": p.match.groups()}
    p.expect(r"> ")
    for cmd, pat in [("stats", r"heap_free=(\d+) heap_min_free=(\d+)\s+stack_hwm_words hb=(\d+) cmd=(\d+)")]:
        p.send(cmd + "\r")
        p.expect(pat)
        out[cmd] = p.match.groups()
    p.terminate(force=True)
    return out

def main():
    size = sh(["arm-none-eabi-size", ELF]).splitlines()[1].split()
    text, data, bss = map(int, size[:3])
    syms = sh(["arm-none-eabi-nm", "--size-sort", "-S", "-r", "--radix=d", ELF]).splitlines()[:8]
    t0 = time.time(); runs = [measure() for _ in range(3)]; dt = time.time() - t0
    ticks = [int(r["bench"][0]) for r in runs]
    st = runs[0]["stats"]
    lines = [
        "# 트랙 R 성능 측정 리포트", "",
        f"- 대상: `{ELF}` (FreeRTOS V11.3.0, mps2-an521 cpu0)", "",
        "## 메모리 크기 (arm-none-eabi-size)", "",
        "| text | data | bss | 플래시 사용(text+data) | RAM 사용(data+bss) |", "|---|---|---|---|---|",
        f"| {text} | {data} | {bss} | {text+data} | {data+bss} |", "",
        "## 큰 심볼 상위 8개", "", "| 크기(B) | 종류 | 심볼 |", "|---|---|---|",
        *[f"| {int(s.split()[1])} | {s.split()[2]} | `{s.split()[3]}` |" for s in syms], "",
        "## 실행 중 힙·스택 (FreeRTOS API)", "",
        f"- 힙 여유: {st[0]} B, 최소 여유: {st[1]} B (configTOTAL_HEAP_SIZE 65536 B)",
        f"- 스택 high-water(남은 워드): hb={st[2]}, cmd={st[3]}", "",
        "## 결정적 실행 시간 (QEMU -icount shift=0,sleep=off, 3회)", "",
        f"- 부팅 시 큐 send/receive 2000회: 타이머0 틱(25 MHz) = {ticks}",
        f"- 편차: {max(ticks)-min(ticks)} (요구: 0) → {'PASS' if max(ticks)==min(ticks) else 'FAIL'}",
        f"- 측정 소요: {dt:.1f}s", "",
        "QEMU 시간은 사이클 정확 모델이 아니므로 절대값이 아닌 변경 전후 비교용으로 쓴다.",
    ]
    open("build/perf-report.md", "w").write("\n".join(lines) + "\n")
    print("\n".join(lines))
    return 0 if max(ticks) == min(ticks) else 1

if __name__ == "__main__":
    sys.exit(main())
