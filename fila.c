#include <stdio.h>
#include <string.h>
#include "fila.h"

void fila_inicializar(Fila *f, const char *nome) {
    f->inicio = 0;
    f->fim = 0;
    f->total = 0;
    strncpy(f->nome, nome, sizeof(f->nome) - 1);
    f->nome[sizeof(f->nome) - 1] = '\0';
}

int fila_vazia(Fila *f) {
    return f->total == 0;
}

int fila_cheia(Fila *f) {
    return f->total == TAM_MAX_FILA;
}

void fila_enfileirar(Fila *f, Processo p) {
    if (fila_cheia(f)) {
        printf("ERRO: fila %s esta cheia! Processo P%d descartado.\n", f->nome, p.id);
        return;
    }
    f->itens[f->fim] = p;
    f->fim = (f->fim + 1) % TAM_MAX_FILA;
    f->total++;
}

Processo fila_desenfileirar(Fila *f) {
    Processo vazio = {0};
    if (fila_vazia(f)) {
        printf("ERRO: tentativa de desenfileirar fila %s vazia!\n", f->nome);
        vazio.id = -1;
        return vazio;
    }
    Processo p = f->itens[f->inicio];
    f->inicio = (f->inicio + 1) % TAM_MAX_FILA;
    f->total--;
    return p;
}

/* Retorna ponteiro para o processo na frente da fila SEM remove-lo.
 * Usado para simular o dispositivo de E/S atendendo o processo que esta
 * na frente da fila (somente um processo "em servico" por dispositivo,
 * os demais aguardam atras dele). */
Processo *fila_frente(Fila *f) {
    if (fila_vazia(f)) return NULL;
    return &f->itens[f->inicio];
}

void fila_exibir(Fila *f) {
    printf("  %-14s [%d]: ", f->nome, f->total);
    if (fila_vazia(f)) {
        printf("(vazia)");
    } else {
        int idx = f->inicio;
        for (int i = 0; i < f->total; i++) {
            printf("P%d ", f->itens[idx].id);
            idx = (idx + 1) % TAM_MAX_FILA;
        }
    }
    printf("\n");
}
