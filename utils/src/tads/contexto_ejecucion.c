#include "tads/contexto_ejecucion.h"

t_contexto_ejecucion* contexto_ejecucion_create(uint32_t pid) {
    t_contexto_ejecucion* ctx = malloc(sizeof(t_contexto_ejecucion));
    ctx->pid             = pid;
    ctx->PC = 0;
    ctx->EAX = ctx->EBX = ctx->ECX = ctx->EDX = 0;
    ctx->SI  = ctx->DI  = 0;
    ctx->AX  = ctx->BX  = ctx->CX  = ctx->DX  = 0;
    ctx->tabla_segmentos = list_create();
    return ctx;
}

void contexto_ejecucion_destroy(t_contexto_ejecucion* ctx) {
    for (int i = 0; i < list_size(ctx->tabla_segmentos); i++) {
        t_segmento* segmento = list_get(ctx->tabla_segmentos, i);
        free(segmento->bloques_swap);
        free(segmento);
    }
    list_destroy(ctx->tabla_segmentos);
    free(ctx);
}

void contexto_ejecucion_actualizar(t_contexto_ejecucion* destino, t_contexto_ejecucion* origen) {
    destino->PC  = origen->PC;
    destino->EAX = origen->EAX;
    destino->EBX = origen->EBX;
    destino->ECX = origen->ECX;
    destino->EDX = origen->EDX;
    destino->SI  = origen->SI;
    destino->DI  = origen->DI;
    destino->AX  = origen->AX;
    destino->BX  = origen->BX;
    destino->CX  = origen->CX;
    destino->DX  = origen->DX;

    for (int i = 0; i < list_size(destino->tabla_segmentos); i++) {
        t_segmento* segmento = list_get(destino->tabla_segmentos, i);
        free(segmento->bloques_swap);
        free(segmento);
    }
    list_destroy(destino->tabla_segmentos);
    destino->tabla_segmentos = list_create();
    for (int i = 0; i < list_size(origen->tabla_segmentos); i++) {
        t_segmento* orig = list_get(origen->tabla_segmentos, i);
        t_segmento* copia = malloc(sizeof(t_segmento));
        *copia = *orig;
        copia->bloques_swap = NULL;
        if (orig->num_bloques_swap > 0 && orig->bloques_swap != NULL) {
            copia->bloques_swap = malloc(orig->num_bloques_swap * sizeof(uint32_t));
            memcpy(copia->bloques_swap, orig->bloques_swap,
                   orig->num_bloques_swap * sizeof(uint32_t));
        }
        list_add(destino->tabla_segmentos, copia);
    }
}

t_buffer* contexto_ejecucion_serializar(t_contexto_ejecucion* ctx) {
    uint32_t n_segs = list_size(ctx->tabla_segmentos);
    uint32_t tam = sizeof(uint32_t) * 10          // pid, pc, 6 regs uint32
                 + sizeof(uint8_t)  * 4           // 4 regs uint8
                 + sizeof(uint32_t)               // cantidad de segmentos
                 + n_segs * sizeof(uint32_t) * 3; // id, base, limite por segmento

    t_buffer* buf = buffer_create(tam);
    buffer_add_uint32(buf, ctx->pid);
    buffer_add_uint32(buf, ctx->PC);
    buffer_add_uint32(buf, ctx->EAX);
    buffer_add_uint32(buf, ctx->EBX);
    buffer_add_uint32(buf, ctx->ECX);
    buffer_add_uint32(buf, ctx->EDX);
    buffer_add_uint32(buf, ctx->SI);
    buffer_add_uint32(buf, ctx->DI);
    buffer_add_uint8(buf, ctx->AX);
    buffer_add_uint8(buf, ctx->BX);
    buffer_add_uint8(buf, ctx->CX);
    buffer_add_uint8(buf, ctx->DX);

    buffer_add_uint32(buf, n_segs);
    for (uint32_t i = 0; i < n_segs; i++) {
        t_segmento* seg = list_get(ctx->tabla_segmentos, i);
        buffer_add_uint32(buf, seg->id);
        buffer_add_uint32(buf, seg->base);
        buffer_add_uint32(buf, seg->limite);
    }

    return buf;
}

t_contexto_ejecucion* contexto_ejecucion_deserializar(t_buffer* buf) {
    uint32_t pid = buffer_read_uint32(buf);
    t_contexto_ejecucion* ctx = contexto_ejecucion_create(pid);

    ctx->PC = buffer_read_uint32(buf);
    ctx->EAX = buffer_read_uint32(buf);
    ctx->EBX = buffer_read_uint32(buf);
    ctx->ECX = buffer_read_uint32(buf);
    ctx->EDX = buffer_read_uint32(buf);
    ctx->SI  = buffer_read_uint32(buf);
    ctx->DI  = buffer_read_uint32(buf);
    ctx->AX  = buffer_read_uint8(buf);
    ctx->BX  = buffer_read_uint8(buf);
    ctx->CX  = buffer_read_uint8(buf);
    ctx->DX  = buffer_read_uint8(buf);

    uint32_t n_segs = buffer_read_uint32(buf);
    for (uint32_t i = 0; i < n_segs; i++) {
        t_segmento* seg = malloc(sizeof(t_segmento));
        seg->id     = buffer_read_uint32(buf);
        seg->base   = buffer_read_uint32(buf);
        seg->limite = buffer_read_uint32(buf);
        seg->suspendido = false;
        seg->bloques_swap = NULL;
        seg->num_bloques_swap = 0;
        list_add(ctx->tabla_segmentos, seg);
    }

    return ctx;
}


bool contexto_es_registro_8(char* str_registro) {
    return strcmp(str_registro, "AX") == 0 || strcmp(str_registro, "BX") == 0 ||
           strcmp(str_registro, "CX") == 0 || strcmp(str_registro, "DX") == 0;
}

uint32_t contexto_leer_registro(t_contexto_ejecucion* ctx, char* str_registro) {
    uint32_t valor = 0;
    if (strcmp(str_registro, "AX")  == 0) valor = ctx->AX;
    if (strcmp(str_registro, "BX")  == 0) valor = ctx->BX;
    if (strcmp(str_registro, "CX")  == 0) valor = ctx->CX;
    if (strcmp(str_registro, "DX")  == 0) valor = ctx->DX;
    if (strcmp(str_registro, "EAX") == 0) valor = ctx->EAX;
    if (strcmp(str_registro, "EBX") == 0) valor = ctx->EBX;
    if (strcmp(str_registro, "ECX") == 0) valor = ctx->ECX;
    if (strcmp(str_registro, "EDX") == 0) valor = ctx->EDX;
    if (strcmp(str_registro, "SI")  == 0) valor = ctx->SI;
    if (strcmp(str_registro, "DI")  == 0) valor = ctx->DI;
    if (strcmp(str_registro, "PC")  == 0) valor = ctx->PC;
    return valor;
}

void contexto_escribir_registro(t_contexto_ejecucion* ctx, char* str_registro, uint32_t valor) {
    if (strcmp(str_registro, "AX")  == 0) { ctx->AX  = (uint8_t)valor;  return; }
    if (strcmp(str_registro, "BX")  == 0) { ctx->BX  = (uint8_t)valor;  return; }
    if (strcmp(str_registro, "CX")  == 0) { ctx->CX  = (uint8_t)valor;  return; }
    if (strcmp(str_registro, "DX")  == 0) { ctx->DX  = (uint8_t)valor;  return; }
    if (strcmp(str_registro, "EAX") == 0) { ctx->EAX = valor; return; }
    if (strcmp(str_registro, "EBX") == 0) { ctx->EBX = valor; return; }
    if (strcmp(str_registro, "ECX") == 0) { ctx->ECX = valor; return; }
    if (strcmp(str_registro, "EDX") == 0) { ctx->EDX = valor; return; }
    if (strcmp(str_registro, "SI")  == 0) { ctx->SI  = valor; return; }
    if (strcmp(str_registro, "DI")  == 0) { ctx->DI  = valor; return; }
    if (strcmp(str_registro, "PC")  == 0) { ctx->PC  = valor; return; }
}

uint32_t contexto_tamanio_registro(t_contexto_ejecucion* ctx, char* str_registro) {
    uint32_t valor = 0;
    if (strcmp(str_registro, "AX")  == 0) valor = sizeof(ctx->AX);
    if (strcmp(str_registro, "BX")  == 0) valor = sizeof(ctx->BX);
    if (strcmp(str_registro, "CX")  == 0) valor = sizeof(ctx->CX);
    if (strcmp(str_registro, "DX")  == 0) valor = sizeof(ctx->DX);
    if (strcmp(str_registro, "EAX") == 0) valor = sizeof(ctx->EAX);
    if (strcmp(str_registro, "EBX") == 0) valor = sizeof(ctx->EBX);
    if (strcmp(str_registro, "ECX") == 0) valor = sizeof(ctx->ECX);
    if (strcmp(str_registro, "EDX") == 0) valor = sizeof(ctx->EDX);
    if (strcmp(str_registro, "SI")  == 0) valor = sizeof(ctx->SI);
    if (strcmp(str_registro, "DI")  == 0) valor = sizeof(ctx->DI);
    if (strcmp(str_registro, "PC")  == 0) valor = sizeof(ctx->PC);
    return valor;
}