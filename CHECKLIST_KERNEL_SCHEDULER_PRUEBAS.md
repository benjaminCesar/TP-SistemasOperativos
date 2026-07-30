# Checklist de pruebas del Kernel Scheduler

## Antes de ejecutar

1. Instalar `so-commons-library` y compilar `utils`.
2. Ejecutar `make clean && make` dentro de `kernel_scheduler`.
3. Confirmar que `LOG_LEVEL=INFO`.
4. Ajustar `IP_KM`, `PUERTO_KM` y `PUERTO_ESCUCHA` en el config elegido.
5. Configurar `SCRIPTS_BASEPATH` de Kernel Memory apuntando a la carpeta
   `pruebas_oficiales` mediante una ruta absoluta.
6. Iniciar Kernel Memory antes que Kernel Scheduler.
7. Iniciar las interfaces `SLEEP`, `STDIN` y `STDOUT` y al menos una CPU.

## Correspondencia con pruebas oficiales

| Prueba | Config Scheduler | Script inicial |
|---|---|---|
| Base planificación | `configs_pruebas/base.config` | `PLANI_PRE_0.prc` |
| Base memoria | `configs_pruebas/base.config` | `MEMORIA_PRE_0.prc` |
| Corto plazo | `configs_pruebas/corto_plazo.config` | `PCP.prc` |
| Memoria | `configs_pruebas/memoria.config` | `PLANI_MEM.prc` |
| Mediano plazo | `configs_pruebas/mediano_plazo.config` | `PMP.prc` |
| Herencia | `configs_pruebas/herencia_prioridades.config` | `PHP.prc` |

Ejemplo:

```bash
./bin/kernel_scheduler configs_pruebas/corto_plazo.config PCP.prc
```

El segundo argumento es el nombre relativo que Kernel Memory resolverá contra
`SCRIPTS_BASEPATH`; no debe repetirse la ruta completa de la carpeta de pruebas.

## Logs que deben aparecer

- conexión con Kernel Memory y CPUs;
- creación y transición de cada proceso;
- syscall recibida;
- desalojos por quantum o prioridad;
- toma, liberación y cambios de prioridad por mutex;
- inicio y fin de compactación;
- fin de IO hacia READY o SUSP. READY;
- motivo de finalización de cada PID.

## Estabilidad

Al terminar cada prueba:

```bash
valgrind --leak-check=full --show-leak-kinds=all \
  ./bin/kernel_scheduler <config> <script>
```

No deberían observarse esperas activas. El planificador de mediano plazo usa
condiciones temporizadas y los hilos de quantum quedan cancelados y esperados
durante el cierre.
