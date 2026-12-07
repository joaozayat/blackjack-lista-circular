CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -g
TARGET  = blackjack
LIB     = libblackjack.so

# --- Modalidade 1: terminal --------------------------------------------
all: $(TARGET)

$(TARGET): main.o lista.o
	$(CC) $(CFLAGS) -o $@ main.o lista.o

main.o: main.c lista.h
	$(CC) $(CFLAGS) -c main.c

lista.o: lista.c lista.h
	$(CC) $(CFLAGS) -c lista.c

run: $(TARGET)
	./$(TARGET)

# --- Modalidade 2: biblioteca dinamica + interface web (Python) ---------
lib: $(LIB)

$(LIB): jogo.c jogo.h lista.c lista.h
	$(CC) $(CFLAGS) -shared -fPIC -o $@ jogo.c lista.c

web: $(LIB)
	python3 app.py

# --- Testes do motor ----------------------------------------------------
test: test_jogo
	./test_jogo

test_jogo: test_jogo.c jogo.c jogo.h lista.c lista.h
	$(CC) $(CFLAGS) -o $@ test_jogo.c jogo.c lista.c

clean:
	rm -f *.o $(TARGET) $(LIB) test_jogo
