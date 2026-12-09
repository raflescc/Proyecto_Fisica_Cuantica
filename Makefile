CC = gcc

CFLAGS = -std=gnu11 -O2 -Wall -Wextra \
         $(shell pkg-config --cflags sdl2 SDL2_ttf)

LIBS = $(shell pkg-config --libs sdl2 SDL2_ttf) \
       -lfftw3 -lm

TARGET = schrodinger

SRC = src/main.c \
      src/simulation.c \
      src/visualization.c \
      src/menu.c

OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LIBS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean
