#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PRUEBA="${1:-}"
DESTINO="${2:-$ROOT/configuraciones/$PRUEBA}"

IP_KM="${IP_KM:-127.0.0.1}"
IP_KS="${IP_KS:-127.0.0.1}"
IP_MS="${IP_MS:-127.0.0.1}"
PUERTO_KM="${PUERTO_KM:-9001}"
PUERTO_KS="${PUERTO_KS:-9002}"
PUERTO_MS_BASE="${PUERTO_MS_BASE:-9003}"
SCRIPTS_BASEPATH="${SCRIPTS_BASEPATH:-$ROOT/pruebas_oficiales}"

uso() {
  cat <<USO
Uso: $0 <base-plani|base-memoria|pcp|memoria-best|memoria-worst|pmp|php> [directorio]

Variables opcionales para un entorno distribuido:
  IP_KM, IP_KS, IP_MS, PUERTO_KM, PUERTO_KS, PUERTO_MS_BASE, SCRIPTS_BASEPATH

IP_MS debe ser la IP que las CPUs puedan alcanzar; no use 0.0.0.0.
USO
}

[[ -n "$PRUEBA" ]] || { uso; exit 2; }

# Limpiar logs de corridas anteriores
rm -f "$ROOT/kernel_memory/kernel_memory.log"
rm -f "$ROOT/kernel_scheduler/kernel_scheduler.log"
rm -f "$ROOT/swap/swap.log"
rm -f "$ROOT/cpu/cpu_1.log"
rm -f "$ROOT/io/io_SLEEP.log"
rm -f "$ROOT/io/io_STDIN.log"
rm -f "$ROOT/io/io_STDOUT.log"
for i in 1 2 3 4; do
    rm -f "$ROOT/memory_stick/memory_stick_${i}.log"
done

PLANIFICATION_ALGORITHM=""
QUEUES_ALGORITHMS=""
RR_QUANTUM="1500"
QUEUE_PREEMPTION="TRUE"
SUSPENSION_TIMEOUT="35000"
SEGMENT_MAX_SIZE="128"
ALLOCATION_STRATEGY="BEST"
INSTRUCTION_DELAY="500"
COMPACTION_DELAY="30000"
MEMORY_DELAY="1500"
SCRIPT=""
STICKS=()

case "$PRUEBA" in
  base-plani)
    PLANIFICATION_ALGORITHM="CMN"
    QUEUES_ALGORITHMS="[FIFO,RR,FIFO,RR]"
    RR_QUANTUM="600"
    SUSPENSION_TIMEOUT="60000"
    SEGMENT_MAX_SIZE="128"
    INSTRUCTION_DELAY="250"
    SCRIPT="PLANI_PRE_0.prc"
    STICKS=(256)
    ;;
  base-memoria)
    PLANIFICATION_ALGORITHM="CMN"
    QUEUES_ALGORITHMS="[FIFO,RR,FIFO,RR]"
    RR_QUANTUM="600"
    SUSPENSION_TIMEOUT="60000"
    SEGMENT_MAX_SIZE="128"
    INSTRUCTION_DELAY="250"
    SCRIPT="MEMORIA_PRE_0.prc"
    STICKS=(256)
    ;;
  pcp)
    PLANIFICATION_ALGORITHM="CMN"
    QUEUES_ALGORITHMS="[FIFO,RR,RR,RR]"
    SCRIPT="PCP.prc"
    STICKS=(256)
    ;;
  memoria-best|memoria-worst)
    PLANIFICATION_ALGORITHM="RR"
    QUEUES_ALGORITHMS="[]"
    SEGMENT_MAX_SIZE="128"
    ALLOCATION_STRATEGY="BEST"
    [[ "$PRUEBA" == "memoria-worst" ]] && ALLOCATION_STRATEGY="WORST"
    SCRIPT="PLANI_MEM.prc"
    STICKS=(16 32 64 128)
    ;;
  pmp)
    PLANIFICATION_ALGORITHM="CMN"
    QUEUES_ALGORITHMS="[FIFO,FIFO,FIFO,FIFO]"
    SUSPENSION_TIMEOUT="10000"
    SCRIPT="PMP.prc"
    STICKS=(16 16 32 64)
    ;;
  php)
    PLANIFICATION_ALGORITHM="CMN"
    QUEUES_ALGORITHMS="[FIFO,FIFO,FIFO,FIFO,FIFO,FIFO]"
    SUSPENSION_TIMEOUT="1000000"
    SCRIPT="PHP.prc"
    STICKS=(16 16)
    ;;
  ES3_4)
    PLANIFICATION_ALGORITHM="CMN"
    QUEUES_ALGORITHMS="[FIFO,FIFO,FIFO,FIFO,FIFO,FIFO]"
    SEGMENT_MAX_SIZE="128"
    SUSPENSION_TIMEOUT="1000000"
    SCRIPT="ES3_4.prc"
    STICKS=(2048 2048 1024 1024)
    INSTRUCTION_DELAY="25"
    COMPACTATION_DELAY="3000"
    RR_QUANTUM="150"
  *)
    uso
    exit 2
    ;;
esac

rm -rf "$DESTINO"
mkdir -p "$DESTINO/memory_sticks"

cat > "$DESTINO/kernel_memory.config" <<CFG
LOG_LEVEL=INFO
SEGMENT_MAX_SIZE=$SEGMENT_MAX_SIZE
ALLOCATION_STRATEGY=$ALLOCATION_STRATEGY
INSTRUCTION_DELAY=$INSTRUCTION_DELAY
COMPACTION_DELAY=$COMPACTION_DELAY
SCRIPTS_BASEPATH=$SCRIPTS_BASEPATH
PUERTO_ESCUCHA=$PUERTO_KM
CFG

cat > "$DESTINO/kernel_scheduler.config" <<CFG
LOG_LEVEL=INFO
PLANIFICATION_ALGORITHM=$PLANIFICATION_ALGORITHM
QUEUES_ALGORITHMS=$QUEUES_ALGORITHMS
RR_QUANTUM=$RR_QUANTUM
QUEUE_PREEMPTION=$QUEUE_PREEMPTION
SUSPENSION_TIMEOUT=$SUSPENSION_TIMEOUT
PUERTO_ESCUCHA=$PUERTO_KS
IP_KM=$IP_KM
PUERTO_KM=$PUERTO_KM
CFG

cat > "$DESTINO/cpu.config" <<CFG
LOG_LEVEL=INFO
IP_KM=$IP_KM
PUERTO_KM=$PUERTO_KM
IP_KS=$IP_KS
PUERTO_KS=$PUERTO_KS
CFG

cat > "$DESTINO/io.config" <<CFG
LOG_LEVEL=INFO
IP_KS=$IP_KS
PUERTO_KS=$PUERTO_KS
CFG

cat > "$DESTINO/swap.config" <<CFG
LOG_LEVEL=INFO
SWAP_FILE_PATH=/tmp/tp_so_swapfile.bin
SWAP_FILE_SIZE=2048
BLOCK_SIZE=64
IP_KM=$IP_KM
PUERTO_KM=$PUERTO_KM
CFG

for indice in "${!STICKS[@]}"; do
  numero=$((indice + 1))
  puerto=$((PUERTO_MS_BASE + indice))
  cat > "$DESTINO/memory_sticks/ms_${numero}.config" <<CFG
LOG_LEVEL=INFO
MEMORY_DELAY=$MEMORY_DELAY
IP_ESCUCHA=$IP_MS
PUERTO_ESCUCHA=$puerto
IP_KM=$IP_KM
PUERTO_KM=$PUERTO_KM
CFG
done

cat > "$DESTINO/prueba.env" <<CFG
PRUEBA=$PRUEBA
SCRIPT=$SCRIPT
STICK_SIZES="${STICKS[*]}"
ROOT=$ROOT
CFG

cat <<SALIDA
Configuración creada en: $DESTINO
Script inicial: $SCRIPTS_BASEPATH/$SCRIPT
Memory Sticks: ${STICKS[*]}

Orden recomendado de inicio:
  1. cd $ROOT/kernel_memory && ./bin/kernel_memory $DESTINO/kernel_memory.config
  2. cd $ROOT/swap && ./bin/swap $DESTINO/swap.config
SALIDA

for indice in "${!STICKS[@]}"; do
  numero=$((indice + 1))
  echo "  $((numero + 2)). cd $ROOT/memory_stick && ./bin/memory_stick $DESTINO/memory_sticks/ms_${numero}.config ${STICKS[$indice]}"
done

base=$((3 + ${#STICKS[@]}))
cat <<SALIDA
  $base. cd $ROOT/kernel_scheduler && ./bin/kernel_scheduler $DESTINO/kernel_scheduler.config $SCRIPT
  $((base + 1)). cd $ROOT/io && ./bin/io $DESTINO/io.config SLEEP
  $((base + 2)). cd $ROOT/io && ./bin/io $DESTINO/io.config STDIN
  $((base + 3)). cd $ROOT/io && ./bin/io $DESTINO/io.config STDOUT
  $((base + 4)). cd $ROOT/cpu && ./bin/cpu $DESTINO/cpu.config 1
SALIDA
