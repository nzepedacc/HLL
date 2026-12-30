CC      ?= cc
CFLAGS  ?= -Wall -Wextra -O2 -std=gnu17
TARGET   = hll_demo
SRCS     = murmur3.c hll.c hll_viz.c main.c
OBJS     = $(SRCS:.c=.o)
B       ?= 10

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ -lm

murmur3.o: murmur3.c murmur3.h
hll.o: hll.c hll.h murmur3.h
hll_viz.o: hll_viz.c hll_viz.h hll.h
main.o: main.c hll.h hll_viz.h

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Mide el error real. Ej.: make pruebas B=14
pruebas: pruebas.c hll.c murmur3.c hll.h murmur3.h
	$(CC) $(CFLAGS) -DHLL_B=$(B) -o hll_pruebas pruebas.c hll.c murmur3.c -lm
	./hll_pruebas

clean:
	rm -f $(OBJS) $(TARGET) hll_pruebas

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run pruebas
