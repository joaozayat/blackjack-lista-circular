"""Interface web do Blackjack (Flask) sobre o motor em C via ctypes.

Rodar:  make lib && python3 app.py   ->  http://127.0.0.1:5000
"""
import threading

from flask import Flask, jsonify, render_template, request

from bjcore import Jogo

MAX_JOGADORES = 6
TAM_NOME = 20

app = Flask(__name__)
_trava = threading.Lock()   # a partida em C não é thread-safe
_jogo = None                # partida única (demonstração em sala)


def _estado():
    if _jogo is None:
        return {"fase": "setup"}
    return _jogo.estado()


def _erro(msg, codigo=409):
    resp = jsonify({"erro": msg})
    resp.status_code = codigo
    return resp


@app.get("/")
def index():
    return render_template("index.html", max_jogadores=MAX_JOGADORES)


@app.get("/api/estado")
def api_estado():
    with _trava:
        return jsonify(_estado())


@app.post("/api/novo")
def api_novo():
    """Cria uma nova partida. Corpo: {"nomes": ["Ana", "Beto"]}."""
    global _jogo
    dados = request.get_json(silent=True) or {}
    nomes = dados.get("nomes")
    if not isinstance(nomes, list) or not 1 <= len(nomes) <= MAX_JOGADORES:
        return _erro(f"Informe de 1 a {MAX_JOGADORES} jogadores.", 400)

    limpos = []
    for i, nome in enumerate(nomes, start=1):
        nome = str(nome).strip()[:TAM_NOME] or f"Jogador{i}"
        limpos.append(nome)

    with _trava:
        if _jogo is not None:
            _jogo.fechar()
        _jogo = Jogo(limpos)
        return jsonify(_estado())


def _acao(nome_acao):
    """Executa uma ação do motor e devolve o novo estado."""
    with _trava:
        if _jogo is None:
            return _erro("Nenhuma partida em andamento. Crie uma nova.")
        if not getattr(_jogo, nome_acao)():
            return _erro("Ação não permitida agora.")
        return jsonify(_estado())


@app.post("/api/rodada")
def api_rodada():
    return _acao("nova_rodada")


@app.post("/api/comprar")
def api_comprar():
    return _acao("comprar")


@app.post("/api/parar")
def api_parar():
    return _acao("parar")


if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=False)
