CC = gcc

PREFIX ?= /usr
TRIPLET ?= $(shell $(CC) -dumpmachine)
LIBDIR ?= $(PREFIX)/lib/$(TRIPLET)
INCLUDEDIR ?= $(PREFIX)/include

CFLAGS = $(shell pkg-config --cflags glib-2.0 libgbinder) -Iinclude
LDFLAGS = $(shell pkg-config --libs glib-2.0 libgbinder)

SOURCES = src/nvram.c src/nvram_hidl.c
OBJECTS = $(SOURCES:.c=.o)

TARGET = libnvram.so

.PHONY: all clean install uninstall

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -shared -Wl,-soname,$(TARGET) -o $@ $^ $(LDFLAGS)

%.o: %.c include/nvram.h include/nvram_hidl.h
	$(CC) $(CFLAGS) $(CFLAGS) -fPIC -c -o $@ $<

install: all
	install -Dm755 $(TARGET) $(DESTDIR)$(LIBDIR)/$(TARGET)
	install -Dm644 include/nvram.h $(DESTDIR)$(INCLUDEDIR)/nvram.h

uninstall:
	rm -f $(DESTDIR)$(LIBDIR)/$(TARGET)
	rm -f $(DESTDIR)$(INCLUDEDIR)/nvram.h

clean:
	rm -f $(OBJECTS) $(TARGET)
