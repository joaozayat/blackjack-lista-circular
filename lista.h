/**
 * @file lista.h
 * @brief Lista duplamente encadeada circular com alocacao dinamica.
 *
 * Cada no aponta para o proximo e para o anterior; o ultimo no aponta para o
 * primeiro e vice-versa. Isso permite percorrer a lista nos dois sentidos
 * (horario / anti-horario) sem nunca "cair" no fim, o que e ideal para
 * representar jogadores sentados em uma mesa.
 *
 * A lista guarda ponteiros genericos (void *), entao serve para qualquer tipo.
 * Quem insere e dono do dado: a lista so libera os nos, a nao ser que uma
 * funcao de liberacao seja passada em lista_destruir().
 */
#ifndef LISTA_H
#define LISTA_H

/** No da lista duplamente encadeada circular. */
typedef struct No {
    void *dado;          /**< Ponteiro para o dado armazenado. */
    struct No *prox;     /**< Proximo no (sentido horario). */
    struct No *ant;      /**< No anterior (sentido anti-horario). */
} No;

/** Descritor da lista. */
typedef struct Lista {
    No *inicio;          /**< Primeiro no (NULL se a lista esta vazia). */
    int tamanho;         /**< Quantidade de elementos. */
} Lista;

/**
 * @brief Cria uma lista vazia.
 * @return Ponteiro para a lista, ou NULL se faltar memoria.
 */
Lista *lista_criar(void);

/**
 * @brief Verifica se a lista esta vazia.
 * @return 1 se vazia (ou NULL), 0 caso contrario.
 */
int lista_vazia(const Lista *l);

/**
 * @brief Retorna a quantidade de elementos.
 */
int lista_tamanho(const Lista *l);

/**
 * @brief Insere um dado em uma posicao (0 = inicio, tamanho = fim).
 * @return 1 em caso de sucesso, 0 se a posicao for invalida ou faltar memoria.
 */
int lista_inserir_pos(Lista *l, int pos, void *dado);

/** @brief Insere no inicio da lista. @return 1 sucesso, 0 falha. */
int lista_inserir_inicio(Lista *l, void *dado);

/** @brief Insere no fim da lista. @return 1 sucesso, 0 falha. */
int lista_inserir_fim(Lista *l, void *dado);

/**
 * @brief Remove o no de uma posicao e devolve o dado que ele guardava.
 * @return O dado removido, ou NULL se a posicao for invalida.
 */
void *lista_remover_pos(Lista *l, int pos);

/** @brief Remove o primeiro elemento. @return Dado removido ou NULL. */
void *lista_remover_inicio(Lista *l);

/** @brief Remove o ultimo elemento. @return Dado removido ou NULL. */
void *lista_remover_fim(Lista *l);

/**
 * @brief Consulta o dado de uma posicao sem remove-lo.
 * @return O dado, ou NULL se a posicao for invalida.
 */
void *lista_obter(const Lista *l, int pos);

/**
 * @brief Retorna o primeiro no, para percorrer a lista via ->prox / ->ant.
 * @return Primeiro no, ou NULL se a lista estiver vazia.
 */
No *lista_inicio(const Lista *l);

/**
 * @brief Libera todos os nos e a propria lista.
 * @param liberar Funcao chamada para cada dado (pode ser NULL).
 */
void lista_destruir(Lista *l, void (*liberar)(void *));

#endif /* LISTA_H */
