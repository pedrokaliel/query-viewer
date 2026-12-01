CC     = gcc
CFLAGS = -Wall -Wextra -Iinclude
SRC    = $(wildcard src/*.c)

# recompila se qualquer .c ou .h mudar
pets: $(SRC) $(wildcard include/*.h)
	$(CC) $(CFLAGS) -o pets $(SRC)

clean:
	rm -f pets pets.exe data/*.bin

.PHONY: clean
