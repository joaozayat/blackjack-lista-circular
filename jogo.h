/**
 * @file jogo.h
 * @brief Motor do Blackjack em C, pensado para ser usado como biblioteca
 *        dinamica (.so / .dll) e chamado pelo Python via ctypes.
 *
 * Diferente do main.c (que le o teclado), aqui nao ha scanf/printf: o
 * chamador (Python) decide quando comprar/parar e le o estado do jogo como
 * texto JSON. A estrutura de dados e a mesma: lista duplamente encadeada
 * circular (lista.h) para a mesa, as maos e o baralho.
 *
 * O tipo Jogo e opaco: o Python so enxerga um ponteiro.
 */
#ifndef JOGO_H
#define JOGO_H

#ifdef _WIN32
#define JOGO_API __declspec(dllexport)
#else
#define JOGO_API
#endif

#define JOGO_APOSTA        10   /**< Aposta fixa por rodada. */
#define JOGO_SALDO_INICIAL 100  /**< Fichas de cada jogador no inicio. */
#define JOGO_MAX_JOGADORES 6    /**< Maximo de jogadores na mesa. */
#define JOGO_TAM_NOME      32   /**< Tamanho do buffer do nome (com '\0'). */

/** Fases do jogo, devolvidas por jogo_fase(). */
enum {
    JOGO_ESPERA  = 0,   /**< Aguardando uma nova rodada. */
    JOGO_JOGANDO = 1,   /**< Rodada em andamento (vez de algum jogador). */
    JOGO_FIM     = 2    /**< Rodada encerrada, resultados disponiveis. */
};

/** Tipo opaco que representa uma partida. */
typedef struct Jogo Jogo;

/**
 * @brief Cria uma partida vazia (sem jogadores) com o baralho embaralhado.
 * @return Ponteiro para a partida, ou NULL se faltar memoria.
 */
JOGO_API Jogo *jogo_criar(void);

/**
 * @brief Libera toda a memoria da partida (mesa, maos e baralho).
 */
JOGO_API void jogo_destruir(Jogo *g);

/**
 * @brief Adiciona um jogador no fim da mesa (lista circular).
 * @param nome Nome do jogador (copiado e higienizado; vazio vira "JogadorN").
 * @return 1 em caso de sucesso; 0 se a mesa esta cheia, a rodada esta em
 *         andamento ou faltou memoria.
 */
JOGO_API int jogo_adicionar_jogador(Jogo *g, const char *nome);

/**
 * @brief Remove quem nao tem saldo, distribui 2 cartas a todos e inicia a
 *        rodada. O sentido da mesa inverte a cada rodada.
 * @return 1 se a rodada comecou; 0 se ja ha rodada em andamento ou se nao
 *         restou nenhum jogador com fichas (fim de jogo).
 */
JOGO_API int jogo_nova_rodada(Jogo *g);

/**
 * @brief O jogador da vez compra uma carta. Se estourar ou fizer 21, a vez
 *        passa adiante; apos o ultimo jogador o dealer joga.
 * @return 1 se a acao foi aplicada; 0 se nao ha rodada em andamento.
 */
JOGO_API int jogo_comprar(Jogo *g);

/**
 * @brief O jogador da vez para. A vez passa adiante (ou o dealer joga).
 * @return 1 se a acao foi aplicada; 0 se nao ha rodada em andamento.
 */
JOGO_API int jogo_parar(Jogo *g);

/**
 * @brief Retorna a fase atual (JOGO_ESPERA, JOGO_JOGANDO ou JOGO_FIM).
 */
JOGO_API int jogo_fase(const Jogo *g);

/**
 * @brief Escreve o estado completo da partida em JSON no buffer do chamador.
 *
 * A segunda carta do dealer aparece oculta enquanto a rodada esta em
 * andamento.
 *
 * @param buf Buffer de saida.
 * @param tam Tamanho do buffer em bytes.
 * @return Numero de bytes escritos (sem o '\0'), ou -1 se o buffer for
 *         pequeno demais.
 */
JOGO_API int jogo_estado_json(const Jogo *g, char *buf, int tam);

#endif /* JOGO_H */
