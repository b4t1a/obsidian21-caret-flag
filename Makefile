CC      = gcc
CFLAGS  = -O2 -march=native -Wall -Wextra $(shell pkg-config --cflags gtk+-3.0 x11 xfixes)
LDFLAGS = $(shell pkg-config --libs gtk+-3.0 x11 xfixes) -lm
TARGET  = caret-flag

all: $(TARGET)

$(TARGET): src/main.c
	$(CC) $(CFLAGS) -o $(TARGET) src/main.c $(LDFLAGS)
	strip $(TARGET)

install: $(TARGET)
	install -Dm755 $(TARGET) $(HOME)/.local/bin/$(TARGET)
	install -Dm644 icons/us.png $(HOME)/.local/share/caret-flag/icons/us.png
	install -Dm644 icons/ru.png $(HOME)/.local/share/caret-flag/icons/ru.png

clean:
	rm -f $(TARGET)
