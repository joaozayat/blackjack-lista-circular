"""Ponte Python <-> C (CPython + ctypes) para o motor do Blackjack.

Carrega a biblioteca dinamica compilada a partir de jogo.c + lista.c
(libblackjack.so no Linux, libblackjack.dylib no macOS, blackjack.dll no
Windows) e expõe a classe `Jogo`, que apenas chama as funções em C.
Toda a regra do jogo e a lista encadeada continuam no C.
"""
import ctypes
import json
import os
import sys

_AQUI = os.path.dirname(os.path.abspath(__file__))
_NOMES = {
    "win32": "blackjack.dll",
    "darwin": "libblackjack.dylib",
}
_ARQUIVO = _NOMES.get(sys.platform, "libblackjack.so")
_CAMINHO = os.path.join(_AQUI, _ARQUIVO)

TAM_BUFFER = 16384  # sobra de espaço para 6 jogadores com várias cartas


def _carregar():
    if not os.path.exists(_CAMINHO):
        raise RuntimeError(
            f"Biblioteca '{_ARQUIVO}' não encontrada. Compile antes com: make lib"
        )
    lib = ctypes.CDLL(_CAMINHO)

    lib.jogo_criar.restype = ctypes.c_void_p
    lib.jogo_criar.argtypes = []

    lib.jogo_destruir.restype = None
    lib.jogo_destruir.argtypes = [ctypes.c_void_p]

    lib.jogo_adicionar_jogador.restype = ctypes.c_int
    lib.jogo_adicionar_jogador.argtypes = [ctypes.c_void_p, ctypes.c_char_p]

    for nome in ("jogo_nova_rodada", "jogo_comprar", "jogo_parar", "jogo_fase"):
        fn = getattr(lib, nome)
        fn.restype = ctypes.c_int
        fn.argtypes = [ctypes.c_void_p]

    lib.jogo_estado_json.restype = ctypes.c_int
    lib.jogo_estado_json.argtypes = [
        ctypes.c_void_p,
        ctypes.c_char_p,
        ctypes.c_int,
    ]
    return lib


_lib = _carregar()


class Jogo:
    """Uma partida de Blackjack vivendo na memória do C."""

    def __init__(self, nomes):
        self._h = _lib.jogo_criar()
        if not self._h:
            raise MemoryError("jogo_criar falhou")
        for nome in nomes:
            if not _lib.jogo_adicionar_jogador(self._h, nome.encode("utf-8")):
                self.fechar()
                raise ValueError("não foi possível adicionar jogador")

    def nova_rodada(self):
        return bool(_lib.jogo_nova_rodada(self._h))

    def comprar(self):
        return bool(_lib.jogo_comprar(self._h))

    def parar(self):
        return bool(_lib.jogo_parar(self._h))

    def estado(self):
        buf = ctypes.create_string_buffer(TAM_BUFFER)
        n = _lib.jogo_estado_json(self._h, buf, TAM_BUFFER)
        if n < 0:
            raise RuntimeError("buffer pequeno demais para o estado do jogo")
        return json.loads(buf.raw[:n].decode("utf-8", errors="replace"))

    def fechar(self):
        """Libera a memória do C (idempotente)."""
        if getattr(self, "_h", None):
            _lib.jogo_destruir(self._h)
            self._h = None

    def __del__(self):
        self.fechar()
