CC ?= gcc
PKG_CONFIG ?= pkg-config
PREFIX ?= /usr/local
DESTDIR ?=

UNAME_S := $(shell uname -s 2>/dev/null || echo Windows)
ifeq ($(OS),Windows_NT)
	EXEEXT := .exe
	PLATFORM_LDFLAGS := -mwindows
else ifneq (,$(findstring MINGW,$(UNAME_S)))
	EXEEXT := .exe
	PLATFORM_LDFLAGS := -mwindows
else
	EXEEXT :=
	PLATFORM_LDFLAGS :=
endif

CFLAGS ?= -O2 -Wall -Wextra -Wpedantic
GTK_CFLAGS = $(shell $(PKG_CONFIG) --cflags gtk+-3.0)
GTK_LIBS = $(shell $(PKG_CONFIG) --libs gtk+-3.0)

ALL_CFLAGS = -std=c11 $(CFLAGS) $(GTK_CFLAGS)
ALL_LDFLAGS = $(LDFLAGS) $(PLATFORM_LDFLAGS)

SOURCES = main.c date_math.c
OBJECTS = $(SOURCES:.c=.o)
TARGET = date-calc$(EXEEXT)
TEST_TARGET = test_date_math$(EXEEXT)

all: $(TARGET)

%.o: %.c date_math.h
	$(CC) $(ALL_CFLAGS) -c $< -o $@

$(TARGET): $(OBJECTS)
	$(CC) $^ $(ALL_LDFLAGS) $(GTK_LIBS) -o $@

test: date_math.c date_math.h tests/test_date_math.c
	$(CC) -std=c11 -O2 -Wall -Wextra -Wpedantic -I. date_math.c tests/test_date_math.c -o $(TEST_TARGET)
	./$(TEST_TARGET)

install: $(TARGET)
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/$(TARGET)
ifeq ($(UNAME_S),Linux)
	mkdir -p $(DESTDIR)$(PREFIX)/share/applications
	install -m 644 date-calc.desktop $(DESTDIR)$(PREFIX)/share/applications/date-calc.desktop
endif

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/$(TARGET)
ifeq ($(UNAME_S),Linux)
	rm -f $(DESTDIR)$(PREFIX)/share/applications/date-calc.desktop
endif

clean:
	rm -f $(OBJECTS) $(TARGET) $(TEST_TARGET)

.PHONY: all test install uninstall clean
