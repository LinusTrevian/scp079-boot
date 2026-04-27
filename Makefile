CC ?= gcc
CFLAGS ?= -O0 -std=c17 -Wall -Wextra -Wpedantic -Werror
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
LIBEXECDIR ?= $(PREFIX)/libexec
SYSTEMD_UNIT_DIR ?= /etc/systemd/system

SRC := src/scp079-boot.c
BIN := scp079-boot

all: $(BIN)

$(BIN): $(SRC)
	$(CC) $(CFLAGS) -o $@ $<

install: $(BIN)
	install -Dm755 $(BIN) $(DESTDIR)$(BINDIR)/scp079-boot
	install -Dm755 scripts/scp079-boot-run $(DESTDIR)$(LIBEXECDIR)/scp079-boot-run
	install -Dm644 systemd/scp079-boot.service $(DESTDIR)$(SYSTEMD_UNIT_DIR)/scp079-boot.service

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/scp079-boot
	rm -f $(DESTDIR)$(LIBEXECDIR)/scp079-boot-run
	rm -f $(DESTDIR)$(SYSTEMD_UNIT_DIR)/scp079-boot.service

clean:
	rm -f $(BIN)

.PHONY: all install uninstall clean
