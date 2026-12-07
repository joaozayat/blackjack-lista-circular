/**
 * @file jogo.c
 * @brief Implementacao do motor do Blackjack (ver jogo.h).
 *
 * Uso da lista duplamente encadeada circular (lista.h):
 *  - mesa: jogadores sentados em circulo; o sentido da rodada alterna entre
 *    ->prox (horario) e ->ant (anti-horario);
 *  - mao de cada jogador e do dealer: insercao no fim ao comprar carta;
 *  - baralho: remocao sempre da carta do inicio;
 *  - saida da mesa: remocao de uma posicao qualquer.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "lista.h"
#include "jogo.h"

#define CARTAS_BARALHO 52
#define MINIMO_BARALHO 20   /* abaixo disso o baralho e refeito na rodada */

enum { ATIVO, PAROU, ESTOUROU, BLACKJACK };

/** Carta: valor 1 (A) a 13 (K); naipe 0 Copas, 1 Ouros, 2 Paus, 3 Espadas. */
typedef struct {
    int valor;
    int naipe;
} Carta;

/** Jogador sentado na mesa. */
typedef struct {
    char nome[JOGO_TAM_NOME];
    Lista *mao;                 /**< Lista de Carta*. */
    int saldo;
    int estado;                 /**< ATIVO, PAROU, ESTOUROU ou BLACKJACK. */
    int delta;                  /**< Fichas ganhas/perdidas na ultima rodada. */
    const char *resultado;      /**< Texto do resultado (NULL antes do fim). */
} Jogador;

/** Partida completa. */
struct Jogo {
    Lista *mesa;                /**< Lista circular de Jogador*. */
    Lista *baralho;             /**< Lista de Carta*. */
    Lista *mao_dealer;          /**< Lista de Carta*. */
    int fase;
    int horario;                /**< Sentido da PROXIMA rodada (1 = horario). */
    int horario_rodada;         /**< Sentido da rodada atual. */
    int rodada_num;
    int n_rodada;               /**< Jogadores na rodada atual. */
    int visitados;              /**< Assentos ja percorridos na rodada. */
    No *vez;                    /**< No do jogador da vez. */
};

static const char *VALORES[] = {"", "A", "2", "3", "4", "5", "6", "7",
                                "8", "9", "10", "J", "Q", "K"};
static const char *NOMES_ESTADO[] = {"ativo", "parou", "estourou", "blackjack"};

/* ------------------------------------------------------------------ */
/* Cartas, maos e baralho                                              */
/* ------------------------------------------------------------------ */

/** Libera todas as cartas de uma lista e a deixa vazia. */
static void esvaziar(Lista *l)
{
    while (!lista_vazia(l))
        free(lista_remover_inicio(l));
}

/** Pontos de uma mao (As vale 11 ou 1, o que for melhor). */
static int pontuacao(const Lista *mao)
{
    int total = 0, ases = 0, i;
    No *n = lista_inicio(mao);

    for (i = 0; i < lista_tamanho(mao); i++, n = n->prox) {
        const Carta *c = n->dado;
        if (c->valor == 1) {
            ases++;
            total += 11;
        } else if (c->valor >= 10) {
            total += 10;
        } else {
            total += c->valor;
        }
    }
    while (total > 21 && ases > 0) {
        total -= 10;
        ases--;
    }
    return total;
}

/** Enche o baralho com 52 cartas embaralhadas (Fisher-Yates). @return 1 ok. */
static int encher_baralho(Lista *baralho)
{
    Carta tmp[CARTAS_BARALHO];
    int i, j;

    for (i = 0; i < CARTAS_BARALHO; i++) {
        tmp[i].valor = i % 13 + 1;
        tmp[i].naipe = i / 13;
    }
    for (i = CARTAS_BARALHO - 1; i > 0; i--) {
        Carta t;
        j = rand() % (i + 1);
        t = tmp[i];
        tmp[i] = tmp[j];
        tmp[j] = t;
    }
    for (i = 0; i < CARTAS_BARALHO; i++) {
        Carta *c = malloc(sizeof(Carta));
        if (c == NULL)
            return 0;
        *c = tmp[i];
        if (!lista_inserir_fim(baralho, c)) {
            free(c);
            return 0;
        }
    }
    return 1;
}

/** Passa a carta do topo do baralho para a mao. @return 1 ok. */
static int comprar_carta(Jogo *g, Lista *mao)
{
    Carta *c;

    if (lista_vazia(g->baralho) && !encher_baralho(g->baralho))
        return 0;
    c = lista_remover_inicio(g->baralho);
    if (c == NULL)
        return 0;
    if (!lista_inserir_fim(mao, c)) {
        free(c);
        return 0;
    }
    return 1;
}

/** Libera um Jogador (usado por lista_destruir). */
static void liberar_jogador(void *p)
{
    Jogador *j = p;
    if (j == NULL)
        return;
    esvaziar(j->mao);
    lista_destruir(j->mao, NULL);
    free(j);
}

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                       */
/* ------------------------------------------------------------------ */

Jogo *jogo_criar(void)
{
    static int semeado = 0;
    Jogo *g = malloc(sizeof(Jogo));

    if (g == NULL)
        return NULL;
    if (!semeado) {
        srand((unsigned)time(NULL));
        semeado = 1;
    }
    g->mesa = lista_criar();
    g->baralho = lista_criar();
    g->mao_dealer = lista_criar();
    g->fase = JOGO_ESPERA;
    g->horario = 1;
    g->horario_rodada = 1;
    g->rodada_num = 0;
    g->n_rodada = 0;
    g->visitados = 0;
    g->vez = NULL;
    if (g->mesa == NULL || g->baralho == NULL || g->mao_dealer == NULL
        || !encher_baralho(g->baralho)) {
        jogo_destruir(g);
        return NULL;
    }
    return g;
}

void jogo_destruir(Jogo *g)
{
    if (g == NULL)
        return;
    lista_destruir(g->mesa, liberar_jogador);
    if (g->baralho != NULL)
        esvaziar(g->baralho);
    lista_destruir(g->baralho, NULL);
    if (g->mao_dealer != NULL)
        esvaziar(g->mao_dealer);
    lista_destruir(g->mao_dealer, NULL);
    free(g);
}

int jogo_adicionar_jogador(Jogo *g, const char *nome)
{
    Jogador *j;
    size_t i, k = 0;

    if (g == NULL || g->fase == JOGO_JOGANDO
        || lista_tamanho(g->mesa) >= JOGO_MAX_JOGADORES)
        return 0;

    j = malloc(sizeof(Jogador));
    if (j == NULL)
        return 0;
    j->mao = lista_criar();
    if (j->mao == NULL) {
        free(j);
        return 0;
    }

    /* higieniza o nome: sem aspas, barra invertida ou caracteres de controle */
    if (nome != NULL) {
        for (i = 0; nome[i] != '\0' && k < JOGO_TAM_NOME - 1; i++) {
            unsigned char ch = (unsigned char)nome[i];
            j->nome[k++] = (ch < 32 || ch == '"' || ch == '\\') ? ' ' : (char)ch;
        }
    }
    j->nome[k] = '\0';
    if (k == 0)
        snprintf(j->nome, sizeof j->nome, "Jogador%d", lista_tamanho(g->mesa) + 1);

    j->saldo = JOGO_SALDO_INICIAL;
    j->estado = ATIVO;
    j->delta = 0;
    j->resultado = NULL;

    if (!lista_inserir_fim(g->mesa, j)) {
        liberar_jogador(j);
        return 0;
    }
    return 1;
}

int jogo_fase(const Jogo *g)
{
    return g == NULL ? JOGO_ESPERA : g->fase;
}

/* ------------------------------------------------------------------ */
/* Andamento da rodada                                                 */
/* ------------------------------------------------------------------ */

/** Dealer compra ate 17 e todos os resultados sao calculados. */
static void encerrar_rodada(Jogo *g)
{
    int i, pts_dealer;
    No *n;

    while (pontuacao(g->mao_dealer) < 17)
        if (!comprar_carta(g, g->mao_dealer))
            break;
    pts_dealer = pontuacao(g->mao_dealer);

    n = lista_inicio(g->mesa);
    for (i = 0; i < lista_tamanho(g->mesa); i++, n = n->prox) {
        Jogador *j = n->dado;
        int pts = pontuacao(j->mao);

        if (j->estado == ESTOUROU) {
            j->delta = -JOGO_APOSTA;
            j->resultado = "estourou";
        } else if (j->estado == BLACKJACK) {
            if (pts_dealer == 21 && lista_tamanho(g->mao_dealer) == 2) {
                j->delta = 0;
                j->resultado = "blackjack-empate";
            } else {
                j->delta = JOGO_APOSTA * 3 / 2;
                j->resultado = "blackjack";
            }
        } else if (pts_dealer > 21 || pts > pts_dealer) {
            j->delta = JOGO_APOSTA;
            j->resultado = "ganhou";
        } else if (pts == pts_dealer) {
            j->delta = 0;
            j->resultado = "empate";
        } else {
            j->delta = -JOGO_APOSTA;
            j->resultado = "perdeu";
        }
        j->saldo += j->delta;
    }
    g->vez = NULL;
    g->fase = JOGO_FIM;
}

/**
 * Garante que g->vez aponta para um jogador ainda ATIVO, andando pela mesa no
 * sentido da rodada (->prox ou ->ant). Se todos ja jogaram, o dealer joga.
 */
static void avancar(Jogo *g)
{
    while (g->visitados < g->n_rodada) {
        const Jogador *j = g->vez->dado;
        if (j->estado == ATIVO)
            return;
        g->vez = g->horario_rodada ? g->vez->prox : g->vez->ant;
        g->visitados++;
    }
    encerrar_rodada(g);
}

int jogo_nova_rodada(Jogo *g)
{
    int i;
    No *n;

    if (g == NULL || g->fase == JOGO_JOGANDO)
        return 0;

    /* quem nao tem saldo para a aposta sai da mesa (remocao em posicao qualquer) */
    for (i = 0; i < lista_tamanho(g->mesa); ) {
        const Jogador *j = lista_obter(g->mesa, i);
        if (j->saldo < JOGO_APOSTA)
            liberar_jogador(lista_remover_pos(g->mesa, i));
        else
            i++;
    }
    if (lista_vazia(g->mesa))
        return 0;

    if (lista_tamanho(g->baralho) < MINIMO_BARALHO) {
        esvaziar(g->baralho);
        if (!encher_baralho(g->baralho))
            return 0;
    }

    esvaziar(g->mao_dealer);
    g->n_rodada = lista_tamanho(g->mesa);
    n = lista_inicio(g->mesa);
    for (i = 0; i < g->n_rodada; i++, n = n->prox) {
        Jogador *j = n->dado;
        esvaziar(j->mao);
        j->estado = ATIVO;
        j->delta = 0;
        j->resultado = NULL;
        if (!comprar_carta(g, j->mao) || !comprar_carta(g, j->mao))
            return 0;
        if (pontuacao(j->mao) == 21)
            j->estado = BLACKJACK;
    }
    if (!comprar_carta(g, g->mao_dealer) || !comprar_carta(g, g->mao_dealer))
        return 0;

    g->horario_rodada = g->horario;
    g->horario = !g->horario;               /* proxima rodada inverte o sentido */
    g->rodada_num++;
    g->visitados = 0;
    g->vez = g->horario_rodada ? lista_inicio(g->mesa) : lista_inicio(g->mesa)->ant;
    g->fase = JOGO_JOGANDO;
    avancar(g);
    return 1;
}

int jogo_comprar(Jogo *g)
{
    Jogador *j;
    int pts;

    if (g == NULL || g->fase != JOGO_JOGANDO)
        return 0;
    j = g->vez->dado;
    if (!comprar_carta(g, j->mao))
        return 0;
    pts = pontuacao(j->mao);
    if (pts > 21)
        j->estado = ESTOUROU;
    else if (pts == 21)
        j->estado = PAROU;
    avancar(g);
    return 1;
}

int jogo_parar(Jogo *g)
{
    Jogador *j;

    if (g == NULL || g->fase != JOGO_JOGANDO)
        return 0;
    j = g->vez->dado;
    j->estado = PAROU;
    avancar(g);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Saida em JSON                                                       */
/* ------------------------------------------------------------------ */

/** Buffer de saida com controle de estouro. */
typedef struct {
    char *buf;
    int tam;
    int pos;
    int ok;
} Saida;

/** printf para dentro do buffer; marca falha se nao couber. */
static void emit(Saida *s, const char *fmt, ...)
{
    va_list ap;
    int n;

    if (!s->ok)
        return;
    va_start(ap, fmt);
    n = vsnprintf(s->buf + s->pos, (size_t)(s->tam - s->pos), fmt, ap);
    va_end(ap);
    if (n < 0 || n >= s->tam - s->pos) {
        s->ok = 0;
        return;
    }
    s->pos += n;
}

/** Emite uma mao como array JSON; opcionalmente oculta a 2a carta. */
static void emit_mao(Saida *s, const Lista *mao, int esconder_segunda)
{
    int i;
    No *n = lista_inicio(mao);

    emit(s, "[");
    for (i = 0; i < lista_tamanho(mao); i++, n = n->prox) {
        const Carta *c = n->dado;
        if (i > 0)
            emit(s, ",");
        if (i == 1 && esconder_segunda)
            emit(s, "{\"oculta\":true}");
        else
            emit(s, "{\"v\":\"%s\",\"n\":%d}", VALORES[c->valor], c->naipe);
    }
    emit(s, "]");
}

int jogo_estado_json(const Jogo *g, char *buf, int tam)
{
    static const char *FASES[] = {"espera", "jogando", "fim"};
    Saida s;
    int i, vez = -1, pode = 0, jogando;
    No *n;

    if (g == NULL || buf == NULL || tam <= 0)
        return -1;
    s.buf = buf;
    s.tam = tam;
    s.pos = 0;
    s.ok = 1;
    jogando = (g->fase == JOGO_JOGANDO);

    n = lista_inicio(g->mesa);
    for (i = 0; i < lista_tamanho(g->mesa); i++, n = n->prox) {
        const Jogador *j = n->dado;
        if (n == g->vez && jogando)
            vez = i;
        if (j->saldo >= JOGO_APOSTA)
            pode = 1;
    }

    emit(&s, "{\"fase\":\"%s\",\"rodada\":%d,\"aposta\":%d,", FASES[g->fase],
         g->rodada_num, JOGO_APOSTA);
    emit(&s, "\"sentido\":\"%s\",\"proximo_sentido\":\"%s\",",
         g->rodada_num > 0 ? (g->horario_rodada ? "horario" : "anti-horario") : "",
         g->horario ? "horario" : "anti-horario");
    emit(&s, "\"vez\":%d,\"pode_continuar\":%s,\"jogadores\":[", vez,
         pode ? "true" : "false");

    n = lista_inicio(g->mesa);
    for (i = 0; i < lista_tamanho(g->mesa); i++, n = n->prox) {
        const Jogador *j = n->dado;
        if (i > 0)
            emit(&s, ",");
        emit(&s, "{\"nome\":\"%s\",\"saldo\":%d,\"estado\":\"%s\",\"pontos\":%d,",
             j->nome, j->saldo, NOMES_ESTADO[j->estado], pontuacao(j->mao));
        emit(&s, "\"delta\":%d,\"resultado\":", j->delta);
        if (j->resultado != NULL)
            emit(&s, "\"%s\"", j->resultado);
        else
            emit(&s, "null");
        emit(&s, ",\"eliminado\":%s,\"mao\":",
             (g->fase == JOGO_FIM && j->saldo < JOGO_APOSTA) ? "true" : "false");
        emit_mao(&s, j->mao, 0);
        emit(&s, "}");
    }

    emit(&s, "],\"dealer\":{\"pontos\":%d,\"mao\":",
         jogando ? -1 : pontuacao(g->mao_dealer));
    emit_mao(&s, g->mao_dealer, jogando);
    emit(&s, "}}");

    return s.ok ? s.pos : -1;
}
