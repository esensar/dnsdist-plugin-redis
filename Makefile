DESTDIR=
PREFIX=/usr/local
MANDIR=$(PREFIX)/share/man
LIBDIR=$(PREFIX)/lib
DNSDIST_LIBDIR=$(LIBDIR)/dnsdist

PDNS_REPO_URL=https://github.com/rgacogne/pdns

all: build/plugins/redis.so

pdns:
	git clone --depth 1 -b ddist-plugins --single-branch "$(PDNS_REPO_URL)" pdns
	ln -s $(PWD)/src pdns/pdns/dnsdistdist/plugins/redis
	for patch in patches/*.patch; do patch -d pdns -p1 < "$$patch"; done

build: pdns
	cd pdns/pdns/dnsdistdist && meson setup ../../../build

build/plugins/redis.so: build
	cd build && meson compile plugins/redis

install:
	mkdir -p "$(DESTDIR)$(DNSDIST_LIBDIR)"
	install -m644 build/plugins/redis.so $(DESTDIR)$(DNSDIST_LIBDIR)/redis.so

uninstall:
	rm -f $(DESTDIR)$(DNSDIST_LIBDIR)/redis.so

clean:
	rm -rf pdns
	rm -rf build

.PHONY: all clean install uninstall
