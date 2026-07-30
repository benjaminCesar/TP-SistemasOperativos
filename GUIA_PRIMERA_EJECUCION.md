# Primera ejecución e integración

## 1. Compilar

```bash
./scripts/build_all.sh debug
```

La biblioteca `so-commons-library` debe estar instalada previamente en el sistema.

## 2. Preparar una prueba

```bash
./scripts/preparar_prueba.sh base-plani
```

El script genera todos los `.config` y muestra los comandos en el orden correcto. Para la primera ejecución se recomienda una sola máquina y direcciones `127.0.0.1`.

## 3. Orden de inicio

1. Kernel Memory.
2. SWAP.
3. Todos los Memory Sticks.
4. Kernel Scheduler, indicando el nombre o path relativo del pseudocódigo inicial respecto de `SCRIPTS_BASEPATH`.
5. Las interfaces IO: `SLEEP`, `STDIN` y `STDOUT`.
6. Una CPU.

Los módulos cliente reintentan la conexión con una pausa breve, por lo que no consumen CPU en espera activa. Aun así, mantener este orden facilita leer los logs y detectar fallas.

## 4. Pruebas disponibles

```bash
./scripts/preparar_prueba.sh base-plani
./scripts/preparar_prueba.sh base-memoria
./scripts/preparar_prueba.sh pcp
./scripts/preparar_prueba.sh memoria-best
./scripts/preparar_prueba.sh memoria-worst
./scripts/preparar_prueba.sh pmp
./scripts/preparar_prueba.sh php
```

En `PCP.prc` existen procesos con ciclos infinitos: se valida visualmente el desalojo por quantum y por llegada de una cola más prioritaria; no se espera que todos finalicen por sí solos.

## 5. Ejecución distribuida

En las máquinas del laboratorio, generar las configuraciones definiendo las IP alcanzables:

```bash
IP_KM=192.168.0.10 \
IP_KS=192.168.0.11 \
IP_MS=192.168.0.12 \
./scripts/preparar_prueba.sh base-plani configuraciones/laboratorio
```

- `IP_KM`: equipo donde corre Kernel Memory.
- `IP_KS`: equipo donde corre Kernel Scheduler.
- `IP_MS`: equipo donde corre el/los Memory Stick; debe ser una IP que las CPUs puedan alcanzar.
- Los servidores escuchan en todas las interfaces; las IP se utilizan para que los clientes sepan adónde conectarse.
- Verificar los puertos con `ss -lntp` y la conectividad con `nc -vz IP PUERTO`.

## 6. Diagnóstico mínimo

Ante un fallo, guardar las salidas de cada terminal y los archivos `.log`. Revisar primero:

- Que no haya dos procesos usando el mismo puerto.
- Que `SCRIPTS_BASEPATH` exista en la máquina de Kernel Memory.
- Que todas las máquinas tengan la misma versión del código y Commons.
- Que la CPU pueda alcanzar directamente cada IP/puerto anunciado por los Memory Sticks.
- Que SWAP tenga permisos para crear su archivo en `/tmp`.

## 7. Antes de entregar

No subir ejecutables, objetos, bibliotecas, logs ni el archivo de SWAP. Para limpiar:

```bash
./scripts/build_all.sh clean
rm -f ./*.log */*.log /tmp/tp_so_swapfile.bin
./scripts/verificar_entrega.sh
```
