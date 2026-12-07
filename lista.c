/**
 * @file lista.c
 * @brief Implementacao da lista duplamente encadeada circular (ver lista.h).
 */
#include <stdlib.h>
#include "lista.h"

/**
 * @brief Localiza o no de uma posicao, andando pelo lado mais curto da lista.
 * @return O no, ou NULL se a posicao for invalida.
 */
static No *no_em(const Lista *l, int pos)
{
    No *n;
    int i;

    if (l == NULL || pos < 0 || pos >= l->tamanho)
        return NULL;

    if (pos <= l->tamanho / 2) {
        n = l->inicio;
        for (i = 0; i < pos; i++)
            n = n->prox;
    } else {
        n = l->inicio->ant;               /* ultimo no */
        for (i = l->tamanho - 1; i > pos; i--)
            n = n->ant;
    }
    return n;
}

Lista *lista_criar(void)
{
    Lista *l = malloc(sizeof(Lista));
    if (l == NULL)
        return NULL;
    l->inicio = NULL;
    l->tamanho = 0;
    return l;
}

int lista_vazia(const Lista *l)
{
    return l == NULL || l->tamanho == 0;
}

int lista_tamanho(const Lista *l)
{
    return l == NULL ? 0 : l->tamanho;
}

int lista_inserir_pos(Lista *l, int pos, void *dado)
{
    No *novo, *suc, *pre;

    if (l == NULL || pos < 0 || pos > l->tamanho)
        return 0;

    novo = malloc(sizeof(No));
    if (novo == NULL)
        return 0;
    novo->dado = dado;

    if (l->tamanho == 0) {
        novo->prox = novo;                /* unico no aponta para si mesmo */
        novo->ant = novo;
        l->inicio = novo;
    } else {
        /* inserir "antes" de suc; pos == tamanho equivale a inserir no fim */
        suc = (pos == l->tamanho) ? l->inicio : no_em(l, pos);
        pre = suc->ant;
        novo->prox = suc;
        novo->ant = pre;
        pre->prox = novo;
        suc->ant = novo;
        if (pos == 0)
            l->inicio = novo;
    }
    l->tamanho++;
    return 1;
}

int lista_inserir_inicio(Lista *l, void *dado)
{
    return lista_inserir_pos(l, 0, dado);
}

int lista_inserir_fim(Lista *l, void *dado)
{
    return l == NULL ? 0 : lista_inserir_pos(l, l->tamanho, dado);
}

void *lista_remover_pos(Lista *l, int pos)
{
    No *n = no_em(l, pos);
    void *dado;

    if (n == NULL)
        return NULL;

    dado = n->dado;
    if (l->tamanho == 1) {
        l->inicio = NULL;
    } else {
        n->ant->prox = n->prox;
        n->prox->ant = n->ant;
        if (n == l->inicio)
            l->inicio = n->prox;
    }
    free(n);
    l->tamanho--;
    return dado;
}

void *lista_remover_inicio(Lista *l)
{
    return lista_remover_pos(l, 0);
}

void *lista_remover_fim(Lista *l)
{
    return l == NULL ? NULL : lista_remover_pos(l, l->tamanho - 1);
}

void *lista_obter(const Lista *l, int pos)
{
    No *n = no_em(l, pos);
    return n == NULL ? NULL : n->dado;
}

No *lista_inicio(const Lista *l)
{
    return l == NULL ? NULL : l->inicio;
}

void lista_destruir(Lista *l, void (*liberar)(void *))
{
    void *dado;

    if (l == NULL)
        return;
    while (!lista_vazia(l)) {
        dado = lista_remover_inicio(l);
        if (liberar != NULL)
            liberar(dado);
    }
    free(l);
}
