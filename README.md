# freertos-sse200-devenv

FreeRTOS 커널 V11.3.0 + 자체 CMSDK UART 드라이버를 QEMU `mps2-an521`(SSE-200, Cortex-M33 cpu0, Secure 단독)에서 빌드·실행·테스트하는 개발환경 (트랙 R).

## 빠른 시작 (WSL Ubuntu 24.04)

```bash
git clone --recurse-submodules https://github.com/<계정>/freertos-sse200-devenv.git ~/repos/freertos-sse200-devenv
cd ~/repos/freertos-sse200-devenv
./setup/install.sh      # 툴체인, QEMU(apt), FreeRTOS V11.3.0 소스
make                    # build/app.elf
make run                # QEMU 실행, 명령: ping uptime stats bench help (종료 Ctrl+C)
make test               # UART 자동 테스트 7개
make perf               # build/perf-report.md
```

## 구조

| 경로 | 내용 |
|---|---|
| `third_party/FreeRTOS-Kernel/` | 공식 커널 V11.3.0 (git submodule, 수정 금지) |
| `bsp/an521/` | 스타트업, 링커 스크립트, CMSDK UART 드라이버 |
| `app/` | main, 태스크, `FreeRTOSConfig.h` |
| `tests/`, `perf/` | QEMU UART 테스트, 측정 리포트 |
| `.vscode/`, `.github/workflows/ci.yml` | 편집기 설정, CI |

## 하드웨어 사실 (QEMU 8.2.2 실측)

- UART0: `0x50200000` (Secure 별칭), 25 MHz, RX IRQ 33, TX IRQ 32, 통합 IRQ 42
- 코드 `0x10000000` (SSRAM1), 데이터 `0x38000000` (SSRAM2/3)
- 측정용 타이머0: `0x50000000`

공개 저장소이므로 사내 드라이버 코드, 고객 정보, 아이디·비밀번호 등 계정 정보, 토큰·인증키는 넣지 않습니다.
FreeRTOS 커널은 MIT 라이선스, 이 저장소의 코드도 MIT입니다.
