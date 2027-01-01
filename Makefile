CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Werror -O2 -Iinclude
TARGET  := banking_system
TESTBIN := test_banking

CORE_SRCS := src/banking.c src/storage.c src/utils.c
APP_SRCS  := src/main.c $(CORE_SRCS)
TEST_SRCS := tests/test_banking.c $(CORE_SRCS)

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(APP_SRCS) include/banking.h include/storage.h include/utils.h
	$(CC) $(CFLAGS) $(APP_SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TESTBIN)
	./$(TESTBIN)

$(TESTBIN): $(TEST_SRCS) include/banking.h include/storage.h include/utils.h
	$(CC) $(CFLAGS) $(TEST_SRCS) -o $(TESTBIN) -lm

clean:
	rm -f $(TARGET) $(TESTBIN) test_customersDetails.dat
