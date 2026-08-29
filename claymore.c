// SPDX-License-Identifier: FAFOPL-1.0α
// Copyright © 2026 Ryan Castellucci
// https://rya.nc/
// https://github.com/ryancdotorg

#define _GNU_SOURCE
#include <ctype.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <libgen.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "bnprintf.h"
#include "debugp.h"
#include "dlwrap.h"

typedef int (*main_t)(int, char **, char **);
static main_t real_main = NULL;

#define startswith(a, b) (strncmp((a), (b), strlen((b))) == 0)

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
DLWRAP(
    __libc_start_main,
    int,
    (main_t a, int b, char **c, void *d, void *e, void *f, void *g),
    (a, b, c, d, e, f, g)
);
#pragma GCC diagnostic pop

int wrap_main(int argc, char **argv, char **envp) {
    char *args_block = NULL;
    if (argc > 0 && argv[0] != NULL) {
        bool block = false, remap = true;
        char *argv0_copy = strdup(argv[0]);
        char *base = basename(argv0_copy);

        char *libclaymore_warning = getenv("LIBCLAYMORE_WARNING");
        if (libclaymore_warning == NULL) {
#ifndef NO_FUN
            libclaymore_warning = "FRONT TOWARDS ENEMY!";
#else
            libclaymore_warning = "Legacy target flag 'of=' is prohibited by system policy.";
#endif
        }

        char *libclaymore_arm = getenv("LIBCLAYMORE_ARM");
        if (libclaymore_arm != NULL) {
            setenv("LIBCLAYMORE_ARM", "0", 1);
            if (strcmp(libclaymore_arm, "1") == 0) {
                block = true;
            }
        } else {
            remap = false;
        }

        if (strcmp(base, "dd") == 0 && remap) {
            size_t argsn = 0;
            for (int i = 0; i < argc; i++) {
                // We only ever shorten arguments, so we just need to add one
                // for the null terminator.
                argsn += strlen(argv[i]) + 1;
            }

            if ((args_block = malloc(argsn)) == NULL) {
                // Malloc failures are not recoverable.
                fprintf(stderr, "[libclaymore] malloc failed: %s\n", strerror(errno));
                abort();
            }

            // We do not bother checking the bn* function returns because we
            // are absolutely sure that we allocated enough memory.
            char *argsb = args_block;
            for (int i = 0; i < argc; i++) {
                debugp("original argv[%d]: \"%s\"\n", i, argv[i]);
                if (i == 0) {
                    bnstrcat(&argsb, &argsn, argv[i]);
                    bnnul(&argsb, &argsn);
                    continue;
                }

                // Check whether we should block execution.
                if (block && startswith(argv[i], "of=")) {
                    fprintf(stderr, "dd: %s\n", libclaymore_warning);
                    exit(EXIT_FAILURE);
                }

                // Remap arguments.
                if (startswith(argv[i], "ebs=")
                    || startswith(argv[i], "eflag=")
                    || startswith(argv[i], "eseek=")
                    || startswith(argv[i], "tbs=")
                    || startswith(argv[i], "tflag=")
                    || startswith(argv[i], "tseek=")
                ) {
                    bnchr(&argsb, &argsn, 'o');
                    bnstrcat(&argsb, &argsn, argv[i] + 1);
                    bnnul(&argsb, &argsn);
                } else if (startswith(argv[i], "enemy=")) {
                    bnstrcat(&argsb, &argsn, "of=");
                    bnstrcat(&argsb, &argsn, argv[i] + strlen("enemy="));
                    bnnul(&argsb, &argsn);
                } else if (startswith(argv[i], "target=")) {
                    bnstrcat(&argsb, &argsn, "of=");
                    bnstrcat(&argsb, &argsn, argv[i] + strlen("target="));
                    bnnul(&argsb, &argsn);
                } else {
                    bnstrcat(&argsb, &argsn, argv[i]);
                    bnnul(&argsb, &argsn);
                }
            }

            // Walk the arguments and update the pointers.
            argsb = args_block;
            for (int i = 0; i < argc; i++) {
                argv[i] = argsb;
                argsb += strlen(argsb) + 1;
                debugp("modified argv[%d]: \"%s\"\n", i, argv[i]);
            }
        }

        // Strictly speaking, we could just not free this because it's a
        // trivial amount of ram that the operating system will reclaim
        // when we exit, but if we don't some jackass will whine about it.
        free(argv0_copy);
    }

    int ret = real_main(argc, argv, envp);
    // Again, freeing memory when we're exiting is pointless, but hYgIeNe.
    if (args_block != NULL) { free(args_block); }
    return ret;
}

int wrap___libc_start_main(
    int (*main)(int, char **, char **),
    int argc,
    char **argv,
    void *init,
    void *fini,
    void *rtld_fini,
    void *stack_end
) {
    debugp("im in ur `_start`, hookin ur runtime");
    real_main = main;
    return _real___libc_start_main(wrap_main, argc, argv, init, fini, rtld_fini, stack_end);
}
