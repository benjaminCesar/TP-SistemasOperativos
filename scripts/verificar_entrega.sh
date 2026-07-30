#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

fallo=0
while IFS= read -r -d '' archivo; do
  echo "BINARIO/ARTEFACTO: ${archivo#$ROOT/}" >&2
  fallo=1
done < <(find "$ROOT" \
  -path "$ROOT/.git" -prune -o \
  \( -type f \( -name '*.o' -o -name '*.a' -o -name '*.so' -o -name '*.out' -o -name '*.log' -o -name '*.bin' \) \
     -o -type d \( -name bin -o -name obj -o -name lib \) \) -print0)

if [[ "$fallo" -ne 0 ]]; then
  echo "Hay artefactos que deben excluirse antes de subir la entrega." >&2
  exit 1
fi

echo "No se encontraron binarios, objetos, bibliotecas, logs ni archivos SWAP."
