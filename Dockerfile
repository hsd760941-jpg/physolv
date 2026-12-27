FROM ghcr.io/therainbowphoenix/gint-docker:main AS builder

WORKDIR /work
COPY . /work

RUN if command -v gcc >/dev/null 2>&1; then \
        gcc -std=c11 -Wall -Wextra -Werror -Isrc tests/test_solver.c src/formulas.c src/numfmt.c -lm -o /tmp/test_solver && /tmp/test_solver; \
    fi \
    && rm -rf build-cg \
    && fxsdk build-cg \
    && test -f PHYSOLV.g3a \
    && (sh-elf-size build-cg/physolv || true) \
    && ls -lh PHYSOLV.g3a

FROM scratch AS export
COPY --from=builder /work/PHYSOLV.g3a /PHYSOLV.g3a
