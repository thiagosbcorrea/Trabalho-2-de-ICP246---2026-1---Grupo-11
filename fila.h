#ifndef FILA_H
#define FILA_H

#include "processo.h"

#define TAM_MAX_FILA 50  /* Capacidade de cada fila individual */

typedef struct {
    Processo itens[TAM_MAX_FILA];
    int inicio;
    int fim;
    int total;
    char nome[20];
} Fila;

void      fila_inicializar(Fila *f, const char *nome);
int       fila_vazia(Fila *f);
int       fila_cheia(Fila *f);
void      fila_enfileirar(Fila *f, Processo p);
Processo  fila_desenfileirar(Fila *f);
Processo *fila_frente(Fila *f);   /* ponteiro para o processo na frente, sem remover (peek) */
void      fila_exibir(Fila *f);

#endif /* FILA_H */
