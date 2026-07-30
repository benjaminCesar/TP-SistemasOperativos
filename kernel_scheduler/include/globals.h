#ifndef KS_GLOBALS_H_
#define KS_GLOBALS_H_

#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>
#include <sys/socket.h>
#include <pthread.h>
#include <semaphore.h>

#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>

#include <conexiones/cliente.h>
#include <conexiones/servidor.h>
#include <tads/paquete.h>
#include <tads/handshake.h>
#include <tads/pid.h>
#include <tads/interrupcion.h>
#include <tads/instruccion.h>
#include <tads/operaciones_km_ks.h>
#include <tads/io_payload.h>

typedef struct {
    char* log_level;
    char* planification_algorithm;
    char** queues_algorithms;
    int rr_quantum;
    char* queue_preemption;
    int suspension_timeout;

    char* puerto_escucha;
    char* ip_km;
    char* puerto_km;
} t_ks_config;

typedef enum {
    NEW,
    READY,
    READY_SUSP,
    EXEC,
    BLOCK,
    BLOCK_SUSP,
    PROC_EXIT
} t_estado_proceso;

typedef enum {
    p_IO,
    p_CPU
} t_tipo_proc;

typedef enum {
    BLOQUEO_NINGUNO,
    BLOQUEO_IO,
    BLOQUEO_MUTEX
} t_motivo_bloqueo;

typedef enum {
    DESBLOQUEO_ERROR,
    DESBLOQUEO_A_READY,
    DESBLOQUEO_A_READY_SUSP,
    DESBLOQUEO_DIFERIDO
} t_resultado_desbloqueo;

struct t_mutex_ks;
typedef struct t_mutex_ks t_mutex_ks;

typedef struct {
    uint32_t pid;
    int32_t ppid;

    /* En este TP, cuanto menor es el número, mayor es la prioridad. */
    uint32_t prioridad_original;
    uint32_t prioridad_actual;

    t_tipo_proc tipo;
    t_estado_proceso estado;
    char* path;

    /* Se conserva por compatibilidad con la idea original, pero no se usa
     * para remover elementos porque los índices cambian al desencolar. */
    int index;
    int cpu_id;

    /* Datos de la syscall de IO. Se conservan mientras el proceso está
     * bloqueado para poder completar STDIN/STDOUT y tolerar que la interfaz
     * todavía no se haya conectado. */
    bool io_pendiente;
    bool io_enviada;
    t_tipo_interfaz_io io_tipo;
    uint32_t io_direccion_logica;
    uint32_t io_tamanio;

    /* Estado del planificador de mediano plazo. */
    t_motivo_bloqueo motivo_bloqueo;
    uint64_t bloqueado_desde_ms;
    uint64_t suspendido_desde_ms;
    uint64_t suspension_reintentar_desde_ms;
    uint64_t bloqueo_id;
    bool suspension_en_curso;
    bool dessuspension_en_curso;
    bool desbloqueo_pendiente;
    bool desbloqueo_pendiente_fue_io;
    bool memoria_suspendida;
    bool finalizando;

    /* Coordinación de STDIN/STDOUT con suspensión. */
    bool io_operacion_memoria_en_curso;
    bool stdin_escritura_pendiente;
    void* stdin_datos_pendientes;
    uint32_t stdin_cantidad_pendiente;

    /* STDOUT se lee de memoria antes de quedar a merced de la interfaz. De
     * esta forma el proceso puede suspenderse o la IO puede reconectarse sin
     * intentar leer segmentos que ya están en SWAP. */
    void* stdout_datos_pendientes;
    uint32_t stdout_cantidad_pendiente;

    /* Mutex sobre el cual está bloqueado, si corresponde. El mutex es
     * administrado globalmente por el Scheduler. */
    t_mutex_ks* mutex_esperado;
} t_process;

struct t_mutex_ks {
    char* nombre;
    t_process* duenio;
    t_list* cola_espera; /* t_process* en orden FIFO */
};

typedef struct {
    int id;
    int fd;
    bool conectado;
    bool ocupado;
    bool desalojo_pendiente;
    uint32_t pid_ejecutando;
    uint64_t dispatch_id;
    pthread_mutex_t mutex_envio;
} t_cpu_ks;

typedef struct {
    t_tipo_interfaz_io tipo;
    int fd;
    bool conectado;
    pthread_mutex_t mutex_envio;
} t_io_ks;

extern t_ks_config config_ks;
extern t_log* logger;
extern t_config* config;
extern int km_cliente;
extern int fd_escucha;
extern char* path_proceso_inicial;

extern t_dictionary* dic_planif_procesos;
extern t_list* lista_cpus_ks;
extern t_list* lista_ios_ks;
extern t_list* lista_mutexes_ks;
extern uint32_t next_pid;
extern atomic_bool scheduler_activo;
extern atomic_bool compactacion_en_curso;

extern pthread_mutex_t mutex_planificacion;
extern pthread_mutex_t mutex_km;
extern pthread_mutex_t mutex_km_envio;
extern pthread_cond_t cond_cpus_desalojadas;
extern pthread_cond_t cond_estado_mediano;

void init_planificacion(void);
void destruir_planificacion(void);

char* estado_a_string(t_estado_proceso estado);
int cantidad_colas_multinivel(void);
uint64_t tiempo_monotonico_ms(void);

void encolar(t_estado_proceso estado, t_process* proceso);
bool desencolar(t_estado_proceso estado, t_process* proceso);
bool mover_proceso(t_process* proceso, t_estado_proceso destino);

/* Variantes para código que ya posee mutex_planificacion. */
t_list* obtener_cola_sin_lock(t_estado_proceso estado);
int posicion_de_proceso_sin_lock(t_list* procesos, t_process* proceso);
bool mover_proceso_sin_lock(t_process* proceso, t_estado_proceso destino,
                            t_estado_proceso* origen_out);

t_process* obtener_por_pid(t_estado_proceso estado, uint32_t pid_buscado);
t_process* buscar_proceso_global(uint32_t pid_buscado);
t_process* obtener_mayor_prioridad(t_estado_proceso estado);
int obtener_mayor_pid(t_estado_proceso estado);
int obtener_mayor_pid_todos_procesos(void);

t_cpu_ks* buscar_cpu_por_fd(int fd);
t_cpu_ks* buscar_cpu_por_id(int id);
t_cpu_ks* buscar_cpu_por_pid(uint32_t pid);
t_io_ks* buscar_io_por_tipo(t_tipo_interfaz_io tipo);

void destruir_proceso(void* proceso_ptr);
void destruir_cpu(void* cpu_ptr);
void destruir_io(void* io_ptr);
void destruir_mutex(void* mutex_ptr);
void finalizar_por_corrupcion(void);

#endif
