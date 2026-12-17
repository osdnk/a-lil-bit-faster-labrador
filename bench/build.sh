#!/bin/sh
set -e
REPO=${1:?repo dir}
OUT=$(realpath -m "${2:?output binary}")
CC=${CC:-gcc}
KIT=$(cd "$(dirname "$0")" && pwd)
cd "$REPO"
SRCS="pack.c labrador_core.c labradoodle.c labrador.c labrador_tail.c timing.c test_proofsystem_setup.c test_constraints_setup.c proofsystem.c constraints.c comkey.c data.c polx.c poly.c polz.c aesctr.c fips202.c ntt.c jlproj.c gaussian.c rejection.c lnp.c $EXTRA_SRCS"
$CC -std=gnu2x -w -flto=auto -fwrapv -ffast-math -march=native -mtune=native -O3 -DNDEBUG $EXTRA_CFLAGS -I. "$KIT/fp.c" $SRCS -o "$OUT" -lm $EXTRA_LDFLAGS
