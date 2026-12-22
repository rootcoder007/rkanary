/* SPDX-License-Identifier: GPL-3.0-or-later */

/* Force-included into every translation unit (see Makevars): the vendored
 * tree-sitter runtime and the yaml scanner call abort() on an invariant
 * failure, which R CMD check reports on macOS and Windows as
 *
 *   Found '_abort', possibly from 'abort' (C)
 *
 * A parser that hits a broken invariant should raise an R error, not end the
 * session, so abort() is mapped to a function that does exactly that. */
#ifndef RKANARY_ABORT_H
#define RKANARY_ABORT_H

void rk_abort(void);
#define abort rk_abort

#endif
