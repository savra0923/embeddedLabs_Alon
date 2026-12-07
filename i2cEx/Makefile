CROSS_COMPILE ?= aarch64-linux-
CC = $(CROSS_COMPILE)gcc

CFLAGS ?= -Wall -Wextra -Werror -g -pthread -Iinc
LDFLAGS ?=
SOURCES := i2c_BME280.c
OBJECTS := $(SOURCES:.c=.o)

.PHONY: all clean

all: i2c_BME280

i2c_BME280: $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f i2c_BME280 $(OBJECTS)
