#!/usr/bin/env python3
"""R-FR-05: QEMU mps2-an521에서 UART 동작을 자동 확인한다 (pass/fail)."""
import sys, time, pexpect

ELF = sys.argv[1] if len(sys.argv) > 1 else "build/app.elf"
QEMU = ["qemu-system-arm", "-machine", "mps2-an521", "-cpu", "cortex-m33",
        "-nographic", "-monitor", "none", "-serial", "stdio", "-kernel", ELF]

def run():
    t0 = time.time()
    p = pexpect.spawn(QEMU[0], QEMU[1:], encoding="utf-8", timeout=10)
    p.logfile_read = open("build/test_uart.log", "w")
    results = []

    def tc(name, send, expect):
        try:
            if send is not None:
                p.send(send + "\r")
            p.expect(expect)
            results.append((name, True, p.after.strip()))
        except (pexpect.TIMEOUT, pexpect.EOF):
            results.append((name, False, f"'{expect}' 없음"))

    tc("TC-R-01 부팅 배너 (UART TX)", None, r"FreeRTOS V11\.3\.0 on mps2-an521")
    tc("TC-R-02 하트비트 태스크 주기 출력", None, r"\[hb\] 2")
    tc("TC-R-03 RX 인터럽트→큐→명령 (ping)", "ping", r"pong")
    tc("TC-R-04 에코와 알 수 없는 명령 처리", "xyz", r"unknown: xyz")
    tc("TC-R-05 힙·스택 측정 명령", "stats", r"stack_hwm_words hb=\d+ cmd=\d+")
    tc("TC-R-06 성능 측정 명령", "bench", r"timer_ticks=\d+")
    tc("TC-R-07 오류 훅 미발생", "uptime", r"uptime_ms=\d+")
    p.terminate(force=True)

    ok = all(r[1] for r in results)
    if "!!" in (p.before or ""):
        ok = False
    for name, passed, detail in results:
        print(f"{'PASS' if passed else 'FAIL'}  {name}  ({detail})")
    print(f"결과: {'PASS' if ok else 'FAIL'}  {sum(r[1] for r in results)}/{len(results)}  {time.time()-t0:.1f}s")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(run())
