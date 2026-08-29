# libclaymore

ifeq ($(shell id -u),0)
	PREFIX?=/usr/local
	INSTALL=install -D
else
	PREFIX?=$(HOME)/.local
	INSTALL=mkdir -p $(LIBDIR) && cp
endif

LIBDIR=$(PREFIX)/lib

CC=gcc
CFLAGS=-O2 --std=gnu23 -Wall -Wextra -Wformat -Wformat-signedness -pedantic -Wno-unused-function
SOFLAGS=-shared -fPIC
LIBS=-ldl

lib: libclaymore.so

debug: libclaymore-debug.so

all: lib debug

libclaymore.so: claymore.c debugp.c bnprintf.c
	$(CC) $(CFLAGS) $(SOFLAGS) -s -DNDEBUG $^ $(LIBS) -o $@

libclaymore-debug.so: claymore.c debugp.c bnprintf.c
	$(CC) $(CFLAGS) $(SOFLAGS) -ggdb $^ $(LIBS) -o $@

install: libclaymore.so
	$(INSTALL) libclaymore.so $(DESTDIR)$(LIBDIR)/libclaymore.so

install-debug: libclaymore-debug.so
	$(INSTALL) libclaymore-debug.so $(DESTDIR)$(LIBDIR)/libclaymore.so

uninstall:
	$(RM) $(DESTDIR)$(LIBDIR)/libclaymore.so

.PHONY: lib debug all install install-debug uninstall clean _clean _nop

# hack to force clean to run first *to completion* even for parallel builds
# note that $(info ...) prints everything on one line
clean: _nop $(foreach _,$(filter clean,$(MAKECMDGOALS)),$(info $(shell $(MAKE) _clean)))
_clean:
	$(RM) libclaymore.so libclaymore-debug.so
_nop:
	@true
