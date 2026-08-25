CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-result
LDFLAGS ?= -lpthread -lm
INCLUDE ?= -Iinclude

SRC = src/main.c src/framebuffer.c src/shader_interp.c src/pipeline.c \
      src/command.c src/device.c src/threadpool.c src/json_parser.c src/rasterizer.c \
      src/font.c

TARGET  = softgpu

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(INCLUDE) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(TARGET) *.png

install: $(TARGET)
	cp $(TARGET) $$PREFIX/bin/ 2>/dev/null || cp $(TARGET) /usr/local/bin/

.PHONY: all clean install
