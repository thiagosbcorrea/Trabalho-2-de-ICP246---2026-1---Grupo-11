#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "fila.h"

/* ==========================================================================
 * PREMISSAS DO SIMULADOR
 * ==========================================================================
 * - QUANTUM: fatia de tempo dada a cada processo na CPU.
 * - MAX_PROCESSOS: limite maximo de processos que o simulador aceita.
 * - Quem define ID, tempo de servico e se o processo tem E/S (e qual tipo)
 *   e o USUARIO, direto no vetor `processos[]` dentro de main().
 * - O UNICO valor sorteado aleatoriamente e a DURACAO da E/S, dentro de uma
 *   faixa pequena e coerente com o tipo de dispositivo (definida abaixo).
 * - Assumimos que o processo solicita E/S ao completar metade do seu tempo
 *   de servico (ponto_io = tempo_servico / 2). E uma simplificacao valida
 *   para este simulador.
 * ========================================================================== */

#define QUANTUM 2
#define MAX_PROCESSOS 20

/* Faixas de duracao de E/S (ticks), uma por tipo de dispositivo */
#define DISCO_MIN       2
#define DISCO_MAX       4
#define FITA_MIN        4
#define FITA_MAX        7
#define IMPRESSORA_MIN  3
#define IMPRESSORA_MAX  5

/* ===================== Prototipos ===================== */
static Processo criar_processo(int id, int tempo_servico, TipoIO tipo_io);
static const char *nome_io(TipoIO t);
static void avancar_dispositivo(Fila *fila_io, int delta);
static void verificar_conclusao_io(Fila *fila_io, Fila *destino, int tempo_atual, const char *nome_dispositivo);
static int  proximo_evento_io(Fila *d1, Fila *d2, Fila *d3);
static void imprimir_relatorio(Processo *processos, int n);

/* ===================== Criacao de processo =====================
 * id, tempo_servico e tipo_io sao informados pelo USUARIO na chamada.
 * Apenas duracao_io e sorteada (quando o processo tem E/S). */
static Processo criar_processo(int id, int tempo_servico, TipoIO tipo_io) {
    Processo p;
    p.id = id;
    p.tempo_servico   = tempo_servico;
    p.tempo_restante  = tempo_servico;
    p.tempo_executado = 0;

    p.tipo_io = tipo_io;
    p.pediu_io = 0;
    p.tempo_io_restante = 0;

    if (tipo_io == SEM_IO) {
        p.duracao_io = 0;
        p.ponto_io = 0;
    } else {
        switch (tipo_io) {
            case DISCO:
                p.duracao_io = DISCO_MIN + rand() % (DISCO_MAX - DISCO_MIN + 1);
                break;
            case FITA:
                p.duracao_io = FITA_MIN + rand() % (FITA_MAX - FITA_MIN + 1);
                break;
            case IMPRESSORA:
                p.duracao_io = IMPRESSORA_MIN + rand() % (IMPRESSORA_MAX - IMPRESSORA_MIN + 1);
                break;
            default:
                p.duracao_io = 0;
        }
        p.ponto_io = tempo_servico / 2;
        if (p.ponto_io == 0) p.ponto_io = 1;
    }

    p.tempo_chegada      = 0;
    p.tempo_entrada_fila = 0;
    p.tempo_espera       = 0;
    p.tempo_resposta     = -1;
    p.tempo_retorno      = 0;
    p.trocas_contexto    = 0;

    return p;
}

static const char *nome_io(TipoIO t) {
    switch (t) {
        case DISCO:      return "DISCO";
        case FITA:       return "FITA";
        case IMPRESSORA: return "IMPRESSORA";
        default:         return "SEM_IO";
    }
}

/* ===================== Simulacao dos dispositivos de E/S ===================== */

/* Cada dispositivo atende UM processo por vez (o que esta na frente da fila) */
static void avancar_dispositivo(Fila *fila_io, int delta) {
    Processo *frente = fila_frente(fila_io);
    if (frente != NULL) {
        frente->tempo_io_restante -= delta;
    }
}

static void verificar_conclusao_io(Fila *fila_io, Fila *destino, int tempo_atual, const char *nome_dispositivo) {
    Processo *frente = fila_frente(fila_io);
    if (frente != NULL && frente->tempo_io_restante <= 0) {
        Processo p = fila_desenfileirar(fila_io);
        p.tempo_entrada_fila = tempo_atual;
        printf("   >> P%d concluiu E/S de %s em t=%d -> fila %s\n",
               p.id, nome_dispositivo, tempo_atual, destino->nome);
        fila_enfileirar(destino, p);
    }
}

/* CPU ociosa: descobre quanto falta para o proximo termino de E/S, p/ pular o relogio */
static int proximo_evento_io(Fila *d1, Fila *d2, Fila *d3) {
    int menor = -1;
    Fila *filas[3] = { d1, d2, d3 };
    for (int i = 0; i < 3; i++) {
        Processo *frente = fila_frente(filas[i]);
        if (frente != NULL) {
            if (menor == -1 || frente->tempo_io_restante < menor) {
                menor = frente->tempo_io_restante;
            }
        }
    }
    return menor;
}

/* ===================== Relatorio final ===================== */

static void imprimir_relatorio(Processo *processos, int n) {
    printf("\n=== RELATORIO FINAL ===\n");
    printf("%-5s %-9s %-11s %-9s %-8s %-10s %-8s\n",
           "PID", "Servico", "E/S", "Retorno", "Espera", "Resposta", "Trocas");

    double soma_retorno = 0, soma_espera = 0, soma_resposta = 0;
    for (int i = 0; i < n; i++) {
        Processo p = processos[i];
        printf("P%-4d %-9d %-11s %-9d %-8d %-10d %-8d\n",
               p.id, p.tempo_servico, nome_io(p.tipo_io),
               p.tempo_retorno, p.tempo_espera, p.tempo_resposta, p.trocas_contexto);
        soma_retorno  += p.tempo_retorno;
        soma_espera   += p.tempo_espera;
        soma_resposta += p.tempo_resposta;
    }

    printf("\nMedia de tempo de retorno  (turnaround): %.2f\n", soma_retorno / n);
    printf("Media de tempo de espera   (fila prontos): %.2f\n", soma_espera / n);
    printf("Media de tempo de resposta (1a execucao) : %.2f\n", soma_resposta / n);
}

/* ===================== Programa principal ===================== */

int main(void) {
    srand((unsigned) time(NULL));

    /* ======================================================================
     * DEFINICAO DOS PROCESSOS PELO USUARIO
     * Edite este vetor para criar os processos da simulacao.
     * criar_processo(id, tempo_servico, tipo_io)
     *   id            -> identificador do processo
     *   tempo_servico -> tempo total de CPU que o processo precisa (ticks)
     *   tipo_io       -> SEM_IO, DISCO, FITA ou IMPRESSORA
     *
     * IMPORTANTE: use ids sequenciais comecando em 1, na mesma ordem do
     * vetor, pois o id e usado como indice para montar o relatorio final.
     * ====================================================================== */
    Processo processos[] = {
        criar_processo(1,  8, DISCO),
        criar_processo(2,  5, SEM_IO),
        criar_processo(3, 10, FITA),
        criar_processo(4,  6, IMPRESSORA),
        criar_processo(5,  4, SEM_IO)
    };
    int total = sizeof(processos) / sizeof(processos[0]);

    if (total > MAX_PROCESSOS) {
        printf("ERRO: numero de processos (%d) excede o limite MAX_PROCESSOS (%d).\n",
               total, MAX_PROCESSOS);
        return 1;
    }

    Fila fila_alta, fila_baixa, fila_disco, fila_fita, fila_impressora;
    fila_inicializar(&fila_alta,       "ALTA");
    fila_inicializar(&fila_baixa,      "BAIXA");
    fila_inicializar(&fila_disco,      "DISCO(IO)");
    fila_inicializar(&fila_fita,       "FITA(IO)");
    fila_inicializar(&fila_impressora, "IMPRESSORA(IO)");

    int tempo_atual = 0;
    int concluidos = 0;

    printf("=== PROCESSOS CADASTRADOS (%d) ===\n", total);
    for (int i = 0; i < total; i++) {
        Processo p = processos[i];
        if (p.tipo_io != SEM_IO) {
            printf("P%d: servico=%d | E/S de %s sorteada com duracao=%d (pedira apos %d ticks de CPU)\n",
                   p.id, p.tempo_servico, nome_io(p.tipo_io), p.duracao_io, p.ponto_io);
        } else {
            printf("P%d: servico=%d | sem E/S\n", p.id, p.tempo_servico);
        }
        fila_enfileirar(&fila_alta, p);
    }

    printf("\n=== INICIANDO ESCALONAMENTO ROUND ROBIN COM FEEDBACK (QUANTUM=%d) ===\n\n", QUANTUM);

    while (concluidos < total) {

        /* CPU ociosa: filas de prontos vazias, mas ha E/S em andamento */
        if (fila_vazia(&fila_alta) && fila_vazia(&fila_baixa)) {
            int salto = proximo_evento_io(&fila_disco, &fila_fita, &fila_impressora);
            if (salto < 0) {
                printf("ERRO: deadlock - nenhum processo pronto e nenhum em E/S.\n");
                break;
            }
            if (salto > 0) {
                printf("[t=%d] CPU OCIOSA. Avancando relogio em %d ate o proximo evento de E/S\n",
                       tempo_atual, salto);
                avancar_dispositivo(&fila_disco, salto);
                avancar_dispositivo(&fila_fita, salto);
                avancar_dispositivo(&fila_impressora, salto);
                tempo_atual += salto;
            }
            verificar_conclusao_io(&fila_disco,     &fila_baixa, tempo_atual, "DISCO");
            verificar_conclusao_io(&fila_fita,       &fila_alta,  tempo_atual, "FITA");
            verificar_conclusao_io(&fila_impressora, &fila_alta,  tempo_atual, "IMPRESSORA");
            continue;
        }

        fila_exibir(&fila_alta);
        fila_exibir(&fila_baixa);

        /* O escalonador sempre verifica a fila de ALTA prioridade primeiro */
        Processo p;
        Prioridade origem;
        if (!fila_vazia(&fila_alta)) {
            p = fila_desenfileirar(&fila_alta);
            origem = ALTA;
        } else {
            p = fila_desenfileirar(&fila_baixa);
            origem = BAIXA;
        }

        p.tempo_espera += tempo_atual - p.tempo_entrada_fila;
        if (p.tempo_resposta == -1) p.tempo_resposta = tempo_atual - p.tempo_chegada;
        p.trocas_contexto++;

        int falta_para_io = -1;
        if (p.tipo_io != SEM_IO && !p.pediu_io) {
            falta_para_io = p.ponto_io - p.tempo_executado;
        }

        int fatia = QUANTUM;
        if (fatia > p.tempo_restante) fatia = p.tempo_restante;
        if (falta_para_io >= 0 && falta_para_io < fatia) fatia = falta_para_io;

        printf("[t=%d] CPU -> P%d (fila %s, restante=%d) executa por %d unidade(s)\n",
               tempo_atual, p.id, origem == ALTA ? "ALTA" : "BAIXA", p.tempo_restante, fatia);

        p.tempo_restante  -= fatia;
        p.tempo_executado += fatia;
        tempo_atual += fatia;

        /* E/S avanca EM PARALELO com a execucao da CPU */
        avancar_dispositivo(&fila_disco, fatia);
        avancar_dispositivo(&fila_fita, fatia);
        avancar_dispositivo(&fila_impressora, fatia);
        verificar_conclusao_io(&fila_disco,     &fila_baixa, tempo_atual, "DISCO");
        verificar_conclusao_io(&fila_fita,       &fila_alta,  tempo_atual, "FITA");
        verificar_conclusao_io(&fila_impressora, &fila_alta,  tempo_atual, "IMPRESSORA");

        /* 1o caso: processo termina */
        if (p.tempo_restante == 0) {
            p.tempo_retorno = tempo_atual;
            processos[p.id - 1] = p;
            concluidos++;
            printf("   >> P%d FINALIZADO em t=%d (retorno=%d, espera=%d, resposta=%d, trocas=%d)\n\n",
                   p.id, tempo_atual, p.tempo_retorno, p.tempo_espera, p.tempo_resposta, p.trocas_contexto);
        }
        /* 2o caso: processo solicitou E/S (bloqueio voluntario) */
        else if (p.tipo_io != SEM_IO && !p.pediu_io && p.tempo_executado == p.ponto_io) {
            p.pediu_io = 1;
            p.tempo_io_restante = p.duracao_io;
            processos[p.id - 1] = p;
            Fila *destino_io = (p.tipo_io == DISCO) ? &fila_disco
                              : (p.tipo_io == FITA)  ? &fila_fita
                                                      : &fila_impressora;
            printf("   >> P%d solicitou E/S de %s (duracao=%d) em t=%d\n\n",
                   p.id, nome_io(p.tipo_io), p.duracao_io, tempo_atual);
            fila_enfileirar(destino_io, p);
        }
        /* 3o caso: quantum esgotado -> preempcao, volta para fila de BAIXA prioridade */
        else {
            p.tempo_entrada_fila = tempo_atual;
            processos[p.id - 1] = p;
            printf("   >> P%d sofreu PREEMPCAO (quantum esgotado) em t=%d -> fila BAIXA\n\n",
                   p.id, tempo_atual);
            fila_enfileirar(&fila_baixa, p);
        }
    }

    printf("=== TODOS OS PROCESSOS FORAM CONCLUIDOS em t=%d ===\n", tempo_atual);

    imprimir_relatorio(processos, total);

    return 0;
}
