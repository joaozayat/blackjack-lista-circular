/**
 * @file main.c
 * @brief Blackjack multiplayer (hot-seat) usando lista duplamente encadeada circular.
 *
 * Onde a lista e usada:
 *  - mesa de jogadores: lista circular; o sentido da rodada (horario /
 *    anti-horario) inverte a cada rodada, percorrendo ->prox ou ->ant;
 *  - mao de cada jogador e do dealer: lista com insercao no fim (comprar carta);
 *  - baralho: lista de onde se remove sempre a carta do inicio;
 *  - jogadores sem saldo saem da mesa por remocao em posicao qualquer.
 *
 * Regras: cada jogador joga contra o dealer, aposta fixa por rodada, dealer
 * compra ate 17, blackjack natural paga 3:2.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "lista.h"

#define APOSTA          10
#define SALDO_INICIAL   100
#define MAX_JOGADORES   6
#define CARTAS_BARALHO  52

enum { ATIVO, PAROU, ESTOUROU, BLACKJACK };

/** Carta: valor 1 (A) a 13 (K); naipe 0 a 3. */
typedef struct {
    int valor;
    int naipe;
} Carta;

/** Jogador (ou dealer). */
typedef struct {
    char nome[32];
    Lista *mao;     /**< Lista de Carta*. */
    int saldo;
    int estado;
} Jogador;

static const char *NAIPES[] = {"Copas", "Ouros", "Paus", "Espadas"};
static const char *VALORES[] = {"", "A", "2", "3", "4", "5", "6", "7",
                                "8", "9", "10", "J", "Q", "K"};

/** Le uma linha do stdin sem o '\n'. @return 0 em EOF. */
static int ler_linha(char *buf, int n)
{
    if (fgets(buf, n, stdin) == NULL)
        return 0;
    buf[strcspn(buf, "\n")] = '\0';
    return 1;
}

/** Escreve em buf o nome da carta, ex.: "K de Espadas". */
static void carta_str(const Carta *c, char *buf, size_t n)
{
    snprintf(buf, n, "%s de %s", VALORES[c->valor], NAIPES[c->naipe]);
}

/** Libera todas as cartas de uma mao e esvazia a lista. */
static void esvaziar_mao(Lista *mao)
{
    while (!lista_vazia(mao))
        free(lista_remover_inicio(mao));
}

/** Calcula os pontos de uma mao (As vale 11 ou 1, o que for melhor). */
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

/** Mostra a mao; se esconder_segunda, a 2a carta aparece oculta (dealer). */
static void mostrar_mao(const char *dono, const Lista *mao, int esconder_segunda)
{
    int i;
    char buf[40];
    No *n = lista_inicio(mao);

    printf("  %s: ", dono);
    for (i = 0; i < lista_tamanho(mao); i++, n = n->prox) {
        if (i == 1 && esconder_segunda) {
            printf("[oculta]");
        } else {
            carta_str(n->dado, buf, sizeof buf);
            printf("[%s]", buf);
        }
        printf(" ");
    }
    if (!esconder_segunda)
        printf("=> %d pontos", pontuacao(mao));
    printf("\n");
}

/** Enche o baralho com 52 cartas embaralhadas (Fisher-Yates). */
static void encher_baralho(Lista *baralho)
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
        if (c == NULL) {
            fprintf(stderr, "Sem memoria.\n");
            exit(1);
        }
        *c = tmp[i];
        lista_inserir_fim(baralho, c);
    }
}

/** Tira a carta do topo do baralho e a coloca na mao (reabastece se acabar). */
static void comprar(Lista *baralho, Lista *mao)
{
    if (lista_vazia(baralho))
        encher_baralho(baralho);
    lista_inserir_fim(mao, lista_remover_inicio(baralho));
}

/** Turno interativo de um jogador. */
static void turno(Jogador *j, Lista *baralho, const Jogador *dealer)
{
    char op[16], buf[40];

    printf("\n--- Vez de %s (saldo %d) ---\n", j->nome, j->saldo);
    carta_str(lista_obter(dealer->mao, 0), buf, sizeof buf);
    printf("  Dealer mostra: [%s]\n", buf);

    while (j->estado == ATIVO) {
        int pts;
        mostrar_mao(j->nome, j->mao, 0);
        printf("  [C]omprar ou [P]arar? ");
        if (!ler_linha(op, sizeof op) || (op[0] != 'c' && op[0] != 'C')) {
            j->estado = PAROU;
            break;
        }
        comprar(baralho, j->mao);
        pts = pontuacao(j->mao);
        if (pts > 21) {
            mostrar_mao(j->nome, j->mao, 0);
            printf("  ESTOUROU!\n");
            j->estado = ESTOUROU;
        } else if (pts == 21) {
            mostrar_mao(j->nome, j->mao, 0);
            printf("  21! Parando automaticamente.\n");
            j->estado = PAROU;
        }
    }
}

/** Joga uma rodada completa. @param horario 1 = sentido horario, 0 = anti. */
static void rodada(Lista *mesa, Lista *baralho, Jogador *dealer, int horario)
{
    int n = lista_tamanho(mesa), i, pts_dealer;
    No *atual;

    if (lista_tamanho(baralho) < 20) {
        esvaziar_mao(baralho);
        encher_baralho(baralho);
    }

    /* distribuicao: 2 cartas para cada um */
    esvaziar_mao(dealer->mao);
    dealer->estado = ATIVO;
    atual = lista_inicio(mesa);
    for (i = 0; i < n; i++, atual = atual->prox) {
        Jogador *j = atual->dado;
        esvaziar_mao(j->mao);
        j->estado = ATIVO;
        comprar(baralho, j->mao);
        comprar(baralho, j->mao);
        if (pontuacao(j->mao) == 21)
            j->estado = BLACKJACK;
    }
    comprar(baralho, dealer->mao);
    comprar(baralho, dealer->mao);

    printf("\n=========== NOVA RODADA (sentido %s) ===========\n",
           horario ? "horario" : "anti-horario");

    /* turnos: horario parte do 1o no e anda por ->prox; anti-horario parte do
       ultimo (inicio->ant) e anda por ->ant */
    atual = horario ? lista_inicio(mesa) : lista_inicio(mesa)->ant;
    for (i = 0; i < n; i++) {
        Jogador *j = atual->dado;
        if (j->estado == BLACKJACK) {
            printf("\n--- %s ---\n", j->nome);
            mostrar_mao(j->nome, j->mao, 0);
            printf("  BLACKJACK natural!\n");
        } else {
            turno(j, baralho, dealer);
        }
        atual = horario ? atual->prox : atual->ant;
    }

    /* dealer compra ate 17 */
    printf("\n--- Dealer ---\n");
    mostrar_mao("Dealer", dealer->mao, 0);
    while (pontuacao(dealer->mao) < 17) {
        comprar(baralho, dealer->mao);
        printf("  Dealer compra...\n");
        mostrar_mao("Dealer", dealer->mao, 0);
    }
    pts_dealer = pontuacao(dealer->mao);

    /* resultados */
    printf("\n--- Resultados ---\n");
    atual = lista_inicio(mesa);
    for (i = 0; i < n; i++, atual = atual->prox) {
        Jogador *j = atual->dado;
        int pts = pontuacao(j->mao), delta;
        const char *msg;

        if (j->estado == ESTOUROU) {
            delta = -APOSTA;
            msg = "estourou";
        } else if (j->estado == BLACKJACK) {
            if (pts_dealer == 21 && lista_tamanho(dealer->mao) == 2) {
                delta = 0;
                msg = "blackjack empatou com o dealer";
            } else {
                delta = APOSTA * 3 / 2;
                msg = "blackjack! paga 3:2";
            }
        } else if (pts_dealer > 21 || pts > pts_dealer) {
            delta = APOSTA;
            msg = "ganhou";
        } else if (pts == pts_dealer) {
            delta = 0;
            msg = "empate";
        } else {
            delta = -APOSTA;
            msg = "perdeu";
        }
        j->saldo += delta;
        printf("  %-12s %2d pts: %-30s (%+d) saldo: %d\n",
               j->nome, pts, msg, delta, j->saldo);
    }

    /* quem nao tem saldo para a proxima aposta sai da mesa */
    for (i = 0; i < lista_tamanho(mesa); ) {
        Jogador *j = lista_obter(mesa, i);
        if (j->saldo < APOSTA) {
            printf("  %s ficou sem fichas e deixou a mesa.\n", j->nome);
            lista_remover_pos(mesa, i);
            esvaziar_mao(j->mao);
            lista_destruir(j->mao, NULL);
            free(j);
        } else {
            i++;
        }
    }
}

/** Libera um Jogador alocado (usado por lista_destruir). */
static void liberar_jogador(void *p)
{
    Jogador *j = p;
    esvaziar_mao(j->mao);
    lista_destruir(j->mao, NULL);
    free(j);
}

int main(void)
{
    Lista *mesa = lista_criar(), *baralho = lista_criar();
    Jogador dealer;
    char buf[64];
    int qtd = 0, i, horario = 1;

    srand((unsigned)time(NULL));
    printf("=== BLACKJACK MULTIPLAYER (Lista Circular Duplamente Encadeada) ===\n");

    while (qtd < 1 || qtd > MAX_JOGADORES) {
        printf("Quantos jogadores (1-%d)? ", MAX_JOGADORES);
        if (!ler_linha(buf, sizeof buf)) {
            lista_destruir(mesa, NULL);
            lista_destruir(baralho, NULL);
            return 0;
        }
        qtd = atoi(buf);
    }

    for (i = 0; i < qtd; i++) {
        Jogador *j = malloc(sizeof(Jogador));
        if (j == NULL)
            return 1;
        printf("Nome do jogador %d: ", i + 1);
        if (!ler_linha(j->nome, sizeof j->nome) || j->nome[0] == '\0')
            snprintf(j->nome, sizeof j->nome, "Jogador%d", i + 1);
        j->mao = lista_criar();
        j->saldo = SALDO_INICIAL;
        j->estado = ATIVO;
        lista_inserir_fim(mesa, j);
    }

    strcpy(dealer.nome, "Dealer");
    dealer.mao = lista_criar();
    dealer.saldo = 0;
    dealer.estado = ATIVO;
    encher_baralho(baralho);

    while (!lista_vazia(mesa)) {
        rodada(mesa, baralho, &dealer, horario);
        horario = !horario;                 /* inverte o sentido da mesa */
        if (lista_vazia(mesa))
            break;
        printf("\nJogar outra rodada? [S/n] ");
        if (!ler_linha(buf, sizeof buf) || buf[0] == 'n' || buf[0] == 'N')
            break;
    }

    printf("\nFim de jogo. Saldos finais:\n");
    if (lista_vazia(mesa))
        printf("  Todos perderam as fichas. A casa venceu!\n");
    for (i = 0; i < lista_tamanho(mesa); i++) {
        const Jogador *j = lista_obter(mesa, i);
        printf("  %s: %d fichas\n", j->nome, j->saldo);
    }

    /* libera toda a memoria */
    lista_destruir(mesa, liberar_jogador);
    esvaziar_mao(dealer.mao);
    lista_destruir(dealer.mao, NULL);
    esvaziar_mao(baralho);
    lista_destruir(baralho, NULL);
    return 0;
}
