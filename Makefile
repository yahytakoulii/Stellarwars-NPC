CC = gcc
CFLAGS = -g -Wall -Wextra -Wpedantic
LIBS = -lSDL2 -lSDL2_image

prog: main.o source.o
	$(CC) main.o source.o -o prog $(LIBS)

main.o: main.c header.h
	$(CC) -c main.c $(CFLAGS)

source.o: source.c header.h
	$(CC) -c source.c $(CFLAGS)

clean:
	rm -f prog main.o source.o
