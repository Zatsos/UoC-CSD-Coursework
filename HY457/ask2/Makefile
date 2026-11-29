CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -Iinclude
LDFLAGS =
LDLIBS = -lpcap -lssl -lcrypto -ldl

TARGET = security-suite
LOGGER = logger.so

SRC = \
	src/main.c \
	src/log.c \
	src/monitor.c \
	src/net_inspect.c \
	src/report.c \
	src/syscall_table.c \
	src/syscall_stats.c

OBJ = $(SRC:.c=.o)

LOGGER_SRC = \
	src/file_monitor.c \
	src/hash.c

LOGGER_OBJ = $(LOGGER_SRC:.c=.logger.o)

.PHONY: all clean run testdirs logger

all: testdirs $(TARGET) $(LOGGER)

testdirs:
	mkdir -p output

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDFLAGS) $(LDLIBS)

$(LOGGER): $(LOGGER_OBJ)
	$(CC) -shared -o $@ $(LOGGER_OBJ) -lssl -lcrypto -ldl

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.logger.o: %.c
	$(CC) $(CFLAGS) -Wno-deprecated-declarations -fPIC -c $< -o $@

run: all
	./$(TARGET) --monitor ./tests/pha_simple

logger: $(LOGGER)

clean:
	rm -f $(TARGET) $(LOGGER)
	rm -f src/*.o src/*.logger.o tests/*.o
	rm -f output/*.txt logger.report.txt