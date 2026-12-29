# Native build of attention.c against OpenBLAS.
# Uses .deps/ when setup_env.sh created it, otherwise the system libopenblas-dev.
# For another CBLAS:  make BLAS_CFLAGS="-I..." BLAS_LIBS="-L... -l..."
CC       = gcc
CFLAGS   = -std=c11 -O2 -Wall -Wextra -Wpedantic

PREFIX  := $(if $(wildcard .deps/usr),$(CURDIR)/.deps/usr,/usr)
LIBDIR  := $(PREFIX)/lib/x86_64-linux-gnu
BLAS_CFLAGS = -I$(PREFIX)/include/x86_64-linux-gnu/openblas-pthread
# Old-style RPATH also covers libgfortran, which OpenBLAS itself depends on.
BLAS_LIBS   = -L$(LIBDIR)/openblas-pthread -lopenblas \
              -Wl,--disable-new-dtags,-rpath,$(LIBDIR)/openblas-pthread:$(LIBDIR)

attention: attention.c Makefile
	$(CC) $(CFLAGS) $(BLAS_CFLAGS) -o $@ $< $(BLAS_LIBS) -lm

clean:
	rm -f attention

.PHONY: clean
