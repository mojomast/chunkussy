CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = chunk
SRC = main.c chunk.c
TEST_SRC = test_chunk.c chunk.c

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SRC) chunk.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

test: $(TEST_SRC) chunk.h greatest.h
	$(CC) $(CFLAGS) -o test_runner $(TEST_SRC)
	./test_runner

clean:
	rm -f $(TARGET) test_runner
