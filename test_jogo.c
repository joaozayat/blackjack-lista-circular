/**
 * @file test_jogo.c
 * @brief Teste automatico do motor (jogo.c): joga varias partidas com
 *        decisoes aleatorias e confere que nada trava nem vaza memoria.
 *
 * Uso: make test   (ou: valgrind --leak-check=full ./test_jogo)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "jogo.h"

#define FALHA(msg) do { printf("FALHOU: %s\n", msg); return 1; } while (0)

/** Joga uma partida inteira com N jogadores. @return 0 se tudo certo. */
static int partida(int n_jogadores)
{
    char json[16384];
    Jogo *g = jogo_criar();
    int i, rodadas = 0;

    if (g == NULL)
        FALHA("jogo_criar");
    for (i = 0; i < n_jogadores; i++)
        if (!jogo_adicionar_jogador(g, i % 2 ? "Ana \"Q\"" : ""))
            FALHA("adicionar jogador");
    if (jogo_adicionar_jogador(g, "extra") != (n_jogadores < JOGO_MAX_JOGADORES))
        FALHA("limite de jogadores");

    while (rodadas < 500 && jogo_nova_rodada(g)) {
        int acoes = 0;
        rodadas++;
        if (jogo_fase(g) == JOGO_JOGANDO && jogo_nova_rodada(g))
            FALHA("nova rodada durante rodada em andamento");
        while (jogo_fase(g) == JOGO_JOGANDO) {
            if (++acoes > 500)
                FALHA("rodada nao terminou");
            if (jogo_estado_json(g, json, sizeof json) <= 0 || json[0] != '{')
                FALHA("json invalido durante a rodada");
            if (strstr(json, "\"oculta\":true") == NULL)
                FALHA("carta do dealer deveria estar oculta");
            if (rand() % 2 ? !jogo_comprar(g) : !jogo_parar(g))
                FALHA("acao recusada na vez de um jogador");
        }
        if (jogo_fase(g) != JOGO_FIM)
            FALHA("fase final incorreta");
        if (jogo_estado_json(g, json, sizeof json) <= 0
            || strstr(json, "\"oculta\"") != NULL)
            FALHA("json do fim da rodada");
        if (jogo_comprar(g) || jogo_parar(g))
            FALHA("acao aceita fora da rodada");
    }
    if (jogo_estado_json(g, json, 10) != -1)
        FALHA("buffer pequeno deveria dar -1");
    jogo_destruir(g);
    return 0;
}

int main(void)
{
    int n;

    for (n = 1; n <= JOGO_MAX_JOGADORES; n++) {
        int r;
        for (r = 0; r < 20; r++)
            if (partida(n))
                return 1;
        printf("ok: 20 partidas com %d jogador(es)\n", n);
    }
    printf("TODOS OS TESTES PASSARAM\n");
    return 0;
}
