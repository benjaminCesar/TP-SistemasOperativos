#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MODE="${1:-debug}"
MODULES=(utils cpu memory_stick io swap kernel_memory kernel_scheduler)

case "$MODE" in
  clean)
    for module in "${MODULES[@]}"; do
      make -C "$ROOT/$module" clean
      rm -rf "$ROOT/$module/bin" "$ROOT/$module/obj" "$ROOT/$module/lib"
    done
    exit 0
    ;;
  debug|release)
    ;;
  asan)
    SAN_FLAGS='-g -O1 -Wall -Wextra -DDEBUG -fno-omit-frame-pointer -fsanitize=address,undefined'
    ;;
  *)
    echo "Uso: $0 [debug|release|asan|clean]" >&2
    exit 2
    ;;
esac

# utils se compila primero porque el resto la enlaza de forma estática.
for module in "${MODULES[@]}"; do
  echo "==> Limpiando $module"
  make -C "$ROOT/$module" clean >/dev/null

done

for module in "${MODULES[@]}"; do
  echo "==> Compilando $module ($MODE)"
  if [[ "$MODE" == "asan" ]]; then
    make -C "$ROOT/$module" debug CDEBUG="$SAN_FLAGS" -j"$(nproc)"
  else
    make -C "$ROOT/$module" "$MODE" -j"$(nproc)"
  fi
done

echo "Compilación completa."
