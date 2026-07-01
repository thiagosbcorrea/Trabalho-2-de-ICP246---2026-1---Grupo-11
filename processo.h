#ifndef PROCESSO_H
#define PROCESSO_H

/* Tipos de dispositivo de E/S suportados pelo simulador.
 * Premissa do escopo: cada tipo de E/S devolve o processo para uma fila
 * de prontos diferente.
 *   DISCO       -> fila de BAIXA prioridade
 *   FITA        -> fila de ALTA prioridade
 *   IMPRESSORA  -> fila de ALTA prioridade
 */
typedef enum {
    SEM_IO = 0,
    DISCO,
    FITA,
    IMPRESSORA
} TipoIO;

/* Origem do processo ao ser despachado para a CPU (apenas para fins de log) */
typedef enum {
    ALTA = 0,
    BAIXA
} Prioridade;

typedef struct {
    int id;

    /* ---- Tempos de CPU ---- */
    int tempo_servico;      /* Burst de CPU total que o processo precisa (ticks) */
    int tempo_restante;     /* Quanto ainda falta executar na CPU */
    int tempo_executado;    /* Quanto ja executou de CPU, acumulado */

    /* ---- Tempos de E/S ---- */
    TipoIO tipo_io;          /* SEM_IO se o processo nunca solicita E/S */
    int ponto_io;            /* Solicita E/S apos executar este tanto de CPU (ticks acumulados) */
    int pediu_io;            /* Flag: ja solicitou a (unica) E/S deste processo? */
    int duracao_io;          /* Duracao total da operacao de E/S */
    int tempo_io_restante;   /* Contador regressivo enquanto esta sendo atendido pelo dispositivo */

    /* ---- Metricas para o relatorio ---- */
    int tempo_chegada;       /* Instante em que o processo entrou no sistema */
    int tempo_entrada_fila;  /* Marca de tempo em que entrou na fila de prontos atual */
    int tempo_espera;        /* Tempo total acumulado esperando em filas de PRONTOS (nao conta E/S) */
    int tempo_resposta;      /* Tempo ate a 1a execucao na CPU (-1 = ainda nao rodou) */
    int tempo_retorno;       /* Tempo total no sistema, do ingresso ate o termino (turnaround) */
    int trocas_contexto;     /* Quantas vezes foi despachado para a CPU */
} Processo;

#endif /* PROCESSO_H */
