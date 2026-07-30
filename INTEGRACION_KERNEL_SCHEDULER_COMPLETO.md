# Kernel Scheduler completo e integración de contratos

Esta versión conserva la estructura original del TP —módulos separados, `utils`,
handshakes, paquetes y colas— y completa el comportamiento del Kernel Scheduler
necesario para las pruebas finales.

## Alcance funcional

El Scheduler administra los siete estados del enunciado:

```text
NEW, READY, EXEC, BLOCK, SUSP. BLOCK, SUSP. READY, EXIT
```

Incluye:

- creación del PID 0 con prioridad máxima (`0`);
- planificación de largo plazo sin grado de multiprogramación;
- FIFO, RR y Colas Multinivel no retroalimentadas;
- algoritmo FIFO o RR independiente por nivel de prioridad;
- interrupción por quantum y desalojo entre colas;
- múltiples CPUs, hot-plug, desconexión y reconexión por identificador;
- syscalls `INIT_PROC`, `MEM_ALLOC`, `MEM_FREE`, `EXIT`, `SLEEP`, `STDIN`,
  `STDOUT`, `MUTEX_CREATE`, `MUTEX_LOCK` y `MUTEX_UNLOCK`;
- mutex con cola FIFO, transferencia de propiedad y herencia de prioridades
  transitiva;
- suspensión por timeout y des-suspensión ordenada por prioridad y antigüedad;
- integración con SWAP por medio de Kernel Memory;
- protocolo completo de compactación;
- finalización BSOD ante corrupción o desconexión de Kernel Memory;
- cierre ordenado de sockets, workers, temporizadores y planificadores.

## Contratos de conexión

### CPU

Luego de `HANDSHAKE { CPU }`:

```text
CPU -> Scheduler: REGISTRAR_CPU { uint32_t cpu_id }
Scheduler -> CPU: PID { uint32_t pid }
Scheduler -> CPU: INTERRUPCION { pid, codigo, motivo }
CPU -> Scheduler: SYSCALL { t_instruccion }
CPU -> Scheduler: INTERRUPCION { pid, codigo, motivo }
```

Cada CPU mantiene un número de despacho. Esto invalida timers de quantum y
mensajes pertenecientes a ejecuciones anteriores o a una conexión reemplazada.

### IO

Luego de `HANDSHAKE { IO }`:

```text
IO -> Scheduler: REGISTRAR_IO { STDIN | STDOUT | SLEEP }
```

El Scheduler conserva una interfaz vigente por tipo. Una reconexión reemplaza
el socket anterior y vuelve a despachar las operaciones que no recibieron
respuesta.

### Kernel Memory

El Scheduler mantiene un único receptor del socket de Kernel Memory. Las
operaciones síncronas están serializadas y las notificaciones asíncronas pueden
llegar mientras existe un pedido pendiente.

Operaciones síncronas principales:

```text
INICIAR_PROCESO
FINALIZAR_PROCESO
CREAR_SEGMENTO
ELIMINAR_SEGMENTO
LEER_MEMORIA
ESCRIBIR_MEMORIA
SUSPENDER_PROCESO
DESSUSPENDER_PROCESO
```

Notificaciones asíncronas:

```text
MEMORIA_AMPLIADA
MEMORIA_CORRUPTA
COMPACTAR
COMPACTACION_HECHA
```

## Planificación de corto plazo

- **FIFO:** toma el primer proceso de READY. Las prioridades no intervienen.
- **RR:** comportamiento FIFO más interrupción al finalizar `RR_QUANTUM`.
- **CMN:** selecciona el número de prioridad más bajo. Dentro del nivel se usa
  el algoritmo indicado por `QUEUES_ALGORITHMS`.
- Una prioridad fuera del rango configurado permanece en READY y no se
  planifica.
- Con `QUEUE_PREEMPTION=TRUE`, un proceso recién disponible puede desalojar a
  uno de una cola menos prioritaria.

## Planificación de mediano plazo

Un único hilo bloqueado por condición —sin espera activa— administra:

1. `BLOCK -> SUSP. BLOCK` al superar `SUSPENSION_TIMEOUT`.
2. `SUSP. BLOCK -> SUSP. READY` cuando finaliza el bloqueo.
3. `SUSP. READY -> READY` si Kernel Memory puede restaurar todos los segmentos
   sin compactar.

Los candidatos se evalúan por prioridad efectiva y, ante empate, por mayor
tiempo suspendido. Cuando se libera memoria, se conecta un Memory Stick o
finaliza una compactación, se vuelve a intentar la des-suspensión.

Para STDIN que termina con el proceso suspendido, los bytes se conservan en el
Scheduler y se escriben inmediatamente después de restaurar los segmentos.
Para STDOUT, los bytes se leen antes de que la interfaz quede a cargo, por lo
que una suspensión o reconexión posterior no invalida la operación.

## Mutex y herencia

- La creación es global por nombre.
- El propietario es único.
- Los procesos esperan en orden FIFO.
- Si un proceso más prioritario queda esperando, el propietario hereda la
  prioridad efectiva más alta necesaria.
- La herencia se recalcula hasta un punto fijo, por lo que cubre cadenas
  transitivas.
- Al liberar o finalizar, el mutex se transfiere al siguiente proceso válido y
  las prioridades vuelven a calcularse.

## Compactación

```text
Kernel Memory -> Scheduler: COMPACTAR
Scheduler: detiene despachos e interrumpe todas las CPUs ocupadas
CPUs: guardan contexto y devuelven sus PIDs
Scheduler: coloca los desalojados al comienzo de READY
Scheduler -> Kernel Memory: INICIAR_COMPACTACION
Kernel Memory: mueve segmentos y actualiza bases
Kernel Memory -> Scheduler: COMPACTACION_HECHA
Scheduler: reanuda planificación
```

Una interrupción de quantum o prioridad que ya estuviera en vuelo al comenzar
la compactación también devuelve su proceso al comienzo de READY.

## Archivos de configuración para pruebas

Se agregaron ejemplos en `kernel_scheduler/configs_pruebas/`:

- `base.config`
- `corto_plazo.config`
- `memoria.config`
- `mediano_plazo.config`
- `herencia_prioridades.config`

Los algoritmos y tiempos reproducen el documento oficial. Las IP y puertos son
valores locales de referencia y deben cambiarse para el despliegue distribuido.

## Validación realizada

Se ejecutaron pruebas de contrato y concurrencia para:

- FIFO, RR, CMN, quantum, desalojo entre colas y múltiples CPUs;
- prioridad inválida de CMN;
- reconexión de CPU e IO;
- compactación con interrupciones en vuelo;
- mutex, transferencia y herencia transitiva;
- timeout de suspensión, estados suspendidos y orden de des-suspensión;
- STDIN pendiente durante suspensión y STDOUT cacheado;
- notificaciones asíncronas de memoria y BSOD;
- inicio real del proceso Scheduler mediante TCP, creación de PID 0, despacho,
  syscall EXIT y cierre por señal;
- cierre durante un pedido detenido de Kernel Memory;
- AddressSanitizer, UndefinedBehaviorSanitizer y pruebas seleccionadas con
  ThreadSanitizer.

Todos los módulos pasan análisis sintáctico. La máquina de esta revisión no
posee instalada la `so-commons-library`, por lo que la compilación con `make` y
la batería distribuida completa deben repetirse en las VMs de la cátedra.
