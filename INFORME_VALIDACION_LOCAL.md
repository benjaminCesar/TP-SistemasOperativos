# Informe de validación local

Fecha de la integración: 28/07/2026.

Este documento registra las verificaciones realizadas sobre la versión integrada. No reemplaza la prueba distribuida en las máquinas del laboratorio.

## Compilación

- Compilación `debug`: correcta, sin warnings de GCC con `-Wall`.
- Compilación `release`: correcta, sin warnings de GCC con `-Wall`.
- Compilación con AddressSanitizer y UndefinedBehaviorSanitizer: correcta.

## Casos ejecutados en una máquina

| Caso | Resultado observado |
|---|---|
| Prueba base de planificación, con retardos reducidos | Los seis Procesos finalizaron con `SUCCESS`. |
| Prueba base de memoria, con retardos reducidos | Tres Procesos finalizaron con `SUCCESS` y el caso diseñado para fallar terminó con `SEG_FAULT`. STDIN/STDOUT conservó los bytes. |
| `PLANI_MEM.prc` con `BEST` | Finalizó con `SUCCESS`, sin compactación. |
| `PLANI_MEM.prc` con `WORST` | Finalizó con `SUCCESS`, con inicio y fin de compactación. Los valores escritos se conservaron. |
| `PCP.prc`, observación acotada | Se observaron desalojos por quantum y por llegada de colas más prioritarias. El script contiene ciclos que no finalizan por sí solos. |
| `PMP.prc`, con retardos reducidos | Cinco Procesos finalizaron con `SUCCESS`; se observaron transiciones `BLOCK -> SUSP. BLOCK -> SUSP. READY -> READY` y uso de SWAP. |
| Herencia de prioridades, caso focalizado | Se observó elevación temporal y restauración de la prioridad original. |
| Dos CPUs con conexión tardía | Ambas CPUs ejecutaron instrucciones y nueve Procesos finalizaron con `SUCCESS`. |
| Alta de Memory Stick durante la ejecución | La memoria se amplió, la CPU se conectó al nuevo Stick y el Proceso finalizó con `SUCCESS`. |
| Baja de Memory Stick durante la ejecución | Kernel Memory notificó corrupción, Scheduler finalizó por BSOD y dejó de planificar. |
| Lectura, escritura y `COPY_MEM` atravesando Sticks | Se verificó un valor de cuatro bytes cruzando límites entre Sticks; lectura y copia conservaron el valor exacto. |
| Espera sin carga | Kernel Memory, Scheduler, SWAP, IO y Memory Stick registraron 0,0 % de CPU en dos muestras sin Procesos ejecutando. |

## Sanitizers

Se repitieron bajo AddressSanitizer y UndefinedBehaviorSanitizer:

- El caso exacto de lectura/escritura y `COPY_MEM` entre varios Memory Sticks.
- La prueba de planificación de mediano plazo, incluyendo SWAP y STDIN/STDOUT.

Ambos finalizaron sin reportes de acceso inválido ni comportamiento indefinido. La detección de leaks quedó deshabilitada porque los módulos servidor no cuentan todavía con un protocolo general de apagado ordenado; la prueba oficial de estabilidad deberá revisarse también con Valgrind en la VM del laboratorio.

## Pendiente obligatorio

- Ejecutar todos los casos con los retardos oficiales.
- Repetirlos distribuyendo módulos entre al menos dos computadoras.
- Verificar firewall, IPs anunciadas por Memory Stick y despliegue dentro de los diez minutos.
- Ejecutar la prueba de estabilidad con la herramienta disponible en la VM, idealmente Valgrind.
