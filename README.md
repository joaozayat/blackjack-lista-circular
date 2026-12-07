# Blackjack Multiplayer com Lista Duplamente Encadeada Circular

**Aluno(a):** Joao Paulo Zayat
**Disciplina:** Estrutura de Dados — Prova Prática 02
**Estrutura de Dados implementada:** Lista duplamente encadeada circular (em C, com `malloc`/`free`)
**Aplicação prática:** Simulador de jogo de cartas multiplayer (Blackjack)
**Modalidades de demonstração:**
- **Modalidade 1:** terminal (CLI) em C puro
- **Modalidade 2 (desafio extra):** interface web em Python (Flask) integrada ao C via CPython/`ctypes`

## Sobre o projeto

Jogo de Blackjack para 1 a 6 jogadores, cada um jogando contra o dealer. A lista é o componente central e aparece em quatro lugares:

| Uso | Como a lista é usada |
|---|---|
| **Mesa de jogadores** | Lista circular. O sentido da rodada (horário / anti-horário) inverte a cada rodada, percorrendo `->prox` ou `->ant`. |
| **Mão de cada jogador e do dealer** | Inserção no fim da lista a cada carta comprada. |
| **Baralho** | Lista de 52 cartas embaralhadas; a carta do topo é removida do início. |
| **Saída da mesa** | Jogador sem fichas é removido de uma posição qualquer da lista. |

### Regras
- Cada jogador começa com 100 fichas; a aposta é fixa em 10 por rodada.
- Em cada turno: comprar uma carta ou parar.
- Ás vale 11 ou 1; J, Q e K valem 10. Passou de 21, estourou.
- O dealer compra até chegar a 17 ou mais.
- Blackjack natural (21 com 2 cartas) paga 3:2.
- Quem fica com menos de 10 fichas sai da mesa.

## Estrutura dos arquivos

```
.
├── lista.h / lista.c     # a estrutura de dados (lista circular dupla), usada pelas duas modalidades
├── main.c                # Modalidade 1: jogo no terminal
├── jogo.h / jogo.c       # Modalidade 2: motor do jogo em C, compilado como biblioteca dinâmica
├── bjcore.py             # ponte Python <-> C (ctypes)
├── app.py                # servidor web (Flask) e rotas da API
├── templates/index.html  # interface web
├── test_jogo.c           # teste automático do motor em C
├── requirements.txt      # dependência Python (Flask)
├── Makefile
└── README.md
```

### Operações da lista (`lista.h`)

| Função | Descrição |
|---|---|
| `lista_criar` | Cria lista vazia |
| `lista_vazia` / `lista_tamanho` | Verificação e tamanho |
| `lista_inserir_inicio` / `_fim` / `_pos` | Inserção |
| `lista_remover_inicio` / `_fim` / `_pos` | Remoção (devolve o dado) |
| `lista_obter` | Consulta por posição, sem remover |
| `lista_inicio` | Primeiro nó, para percorrer com `->prox` / `->ant` |
| `lista_destruir` | Libera todos os nós e a lista |

---

## Modalidade 1 — Terminal (C)

Requisitos: `gcc` e `make`.

```bash
make        # compila e gera o executável ./blackjack
make run    # compila e executa
```

Sem `make`:

```bash
gcc -Wall -Wextra -std=c99 -o blackjack main.c lista.c
./blackjack
```

No jogo: `c` compra uma carta, `p` para (sempre seguido de Enter).

---

## Modalidade 2 — Web com CPython (desafio extra)

### Como as duas linguagens se conectam

```
 Navegador  ──HTTP/JSON──▶  Flask (app.py)  ──▶  bjcore.py (ctypes)  ──▶  libblackjack.so
 (HTML/JS)                    Python                  CPython                (jogo.c + lista.c)
```

- Toda a regra do jogo e a lista encadeada ficam em **C** (`jogo.c` + `lista.c`), compilados como biblioteca dinâmica (`libblackjack.so`).
- O **Python** não reimplementa nada: `bjcore.py` carrega a biblioteca com `ctypes.CDLL` e chama as funções `jogo_criar`, `jogo_nova_rodada`, `jogo_comprar`, `jogo_parar`, `jogo_estado_json` e `jogo_destruir`.
- O C devolve o estado da mesa como texto JSON; o Flask repassa para o navegador, que desenha as cartas.

### Como executar

Requisitos: `gcc`, `make`, Python 3.9+ e Flask.

```bash
# 1. (opcional) ambiente virtual
python3 -m venv .venv
source .venv/bin/activate          # Windows: .venv\Scripts\activate

# 2. dependência
pip install -r requirements.txt

# 3. compilar o C como biblioteca dinâmica
make lib

# 4. subir o servidor
python3 app.py                      # ou: make web
```

Abra **http://127.0.0.1:5000** no navegador.

Compilação manual da biblioteca, por sistema:

| Sistema | Comando |
|---|---|
| Linux | `gcc -shared -fPIC -o libblackjack.so jogo.c lista.c` |
| macOS | `gcc -shared -fPIC -o libblackjack.dylib jogo.c lista.c` |
| Windows (MinGW/MSYS2) | `gcc -shared -o blackjack.dll jogo.c lista.c` |

### API HTTP

| Rota | Descrição |
|---|---|
| `GET /` | Página do jogo |
| `GET /api/estado` | Estado atual da partida (JSON) |
| `POST /api/novo` | Nova partida. Corpo: `{"nomes": ["Ana", "Beto"]}` |
| `POST /api/rodada` | Inicia uma rodada (inverte o sentido da mesa) |
| `POST /api/comprar` | Jogador da vez compra uma carta |
| `POST /api/parar` | Jogador da vez para |

Ações fora de hora respondem `409` com `{"erro": "..."}`.

---

## Testes

```bash
make test                                    # joga 120 partidas aleatórias no motor em C
valgrind --leak-check=full ./test_jogo       # confere vazamento de memória
valgrind --leak-check=full ./blackjack       # idem para o jogo do terminal
```

Resultado esperado do valgrind: `All heap blocks were freed -- no leaks are possible`.

```bash
make clean   # remove executáveis, objetos e a biblioteca
```
