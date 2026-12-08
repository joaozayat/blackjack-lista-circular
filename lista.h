#ifndef LISTA_H
#define LISTA_H

typedef struct No {
    void *dado;
    struct No *prox;
    struct No *ant;
} No;

typedef struct Lista {
    No *inicio;
    int tamanho;
} Lista;

Lista *lista_criar(void);

int lista_vazia(const Lista *l);

int lista_tamanho(const Lista *l);

int lista_inserir_pos(Lista *l, int pos, void *dado);

int lista_inserir_inicio(Lista *l, void *dado);

int lista_inserir_fim(Lista *l, void *dado);

void *lista_remover_pos(Lista *l, int pos);

void *lista_remover_inicio(Lista *l);

void *lista_remover_fim(Lista *l);

void *lista_obter(const Lista *l, int pos);

No *lista_inicio(const Lista *l);

void lista_destruir(Lista *l, void (*liberar)(void *));

#endif
