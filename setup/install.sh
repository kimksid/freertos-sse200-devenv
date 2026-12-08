#!/usr/bin/env bash
# 트랙 R 개발환경 설치 (R-FR-01): WSL Ubuntu 24.04와 GitHub 러너 공용
set -euo pipefail
cd "$(dirname "$0")/.."
source setup/versions.env

. /etc/os-release
[ "${VERSION_ID}" = "${UBUNTU_RELEASE}" ] || echo "경고: Ubuntu ${UBUNTU_RELEASE} 기준 스크립트입니다 (현재 ${VERSION_ID})"

SUDO=""; [ "$(id -u)" -ne 0 ] && SUDO="sudo"
$SUDO apt-get update
$SUDO env DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends ${APT_PACKAGES}

# FreeRTOS 커널 소스: 공식 저장소에서 내려받아 V11.3.0에 고정 (수정 금지)
git submodule update --init --depth 1 third_party/FreeRTOS-Kernel 2>/dev/null || git submodule update --init third_party/FreeRTOS-Kernel
actual=$(git -C third_party/FreeRTOS-Kernel describe --tags --exact-match 2>/dev/null || echo unknown)
[ "$actual" = "$FREERTOS_KERNEL_TAG" ] || { echo "오류: FreeRTOS-Kernel이 $actual (기대 $FREERTOS_KERNEL_TAG)"; exit 1; }

echo "== 설치 확인 =="
arm-none-eabi-gcc --version | head -1
qemu-system-arm --version | head -1
qemu-system-arm -machine help | grep -q mps2-an521 && echo "mps2-an521: 있음"
gdb-multiarch --version | head -1
echo "FreeRTOS-Kernel: $actual"
echo "다음: make && make run"
