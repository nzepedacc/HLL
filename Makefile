CC      = clang
CFLAGS  = -Wall -Wextra -Wpedantic -O2 -std=c17 -arch arm64
TARGET  = hll_demo
SRCS    = murmur3.c hll.c hll_viz.c main.c
OBJS    = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ -lm

murmur3.o: murmur3.c murmur3.h
hll.o: hll.c hll.h murmur3.h
hll_viz.o: hll_viz.c hll_viz.h hll.h
main.o: main.c hll.h hll_viz.h

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
