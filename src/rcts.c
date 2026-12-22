/* SPDX-License-Identifier: GPL-3.0-or-later */

/* The .Call surface over the vendored tree-sitter runtime: list the
 * languages, compile a query once, parse a source text and return its
 * node table and the captures of a set of compiled queries. */

#include <stdlib.h>
#include <string.h>
#include <R.h>
#include <Rinternals.h>
#include <R_ext/Rdynload.h>
#include "tree_sitter/api.h"

/* The abort() replacement forced in by rkabort.h. */
void rk_abort(void) {
  Rf_error("internal parser failure");
}

const TSLanguage *tree_sitter_python(void);
const TSLanguage *tree_sitter_c(void);
const TSLanguage *tree_sitter_cpp(void);
const TSLanguage *tree_sitter_javascript(void);
const TSLanguage *tree_sitter_typescript(void);
const TSLanguage *tree_sitter_java(void);
const TSLanguage *tree_sitter_php(void);
const TSLanguage *tree_sitter_go(void);
const TSLanguage *tree_sitter_bash(void);
const TSLanguage *tree_sitter_rust(void);
const TSLanguage *tree_sitter_html(void);
const TSLanguage *tree_sitter_dockerfile(void);
const TSLanguage *tree_sitter_yaml(void);
const TSLanguage *tree_sitter_r(void);

typedef struct {
  const char *name;
  const TSLanguage *(*fn)(void);
} rc_lang_entry;

static const rc_lang_entry rc_langs[] = {
  {"python", tree_sitter_python}, {"c", tree_sitter_c},
  {"cpp", tree_sitter_cpp}, {"javascript", tree_sitter_javascript},
  {"typescript", tree_sitter_typescript}, {"java", tree_sitter_java},
  {"php", tree_sitter_php}, {"go", tree_sitter_go},
  {"bash", tree_sitter_bash}, {"rust", tree_sitter_rust},
  {"html", tree_sitter_html}, {"dockerfile", tree_sitter_dockerfile},
  {"yaml", tree_sitter_yaml}, {"r", tree_sitter_r}
};

#define RC_NLANG (sizeof(rc_langs) / sizeof(rc_langs[0]))

static const TSLanguage *rc_lang(SEXP name) {
  if (!isString(name) || XLENGTH(name) != 1)
    error("language must be one string");
  const char *want = CHAR(STRING_ELT(name, 0));
  for (size_t i = 0; i < RC_NLANG; i++)
    if (strcmp(rc_langs[i].name, want) == 0) return rc_langs[i].fn();
  error("no tree-sitter grammar for '%s'", want);
  return NULL;
}

SEXP rc_ts_langs(void) {
  SEXP out = PROTECT(allocVector(STRSXP, RC_NLANG));
  for (size_t i = 0; i < RC_NLANG; i++)
    SET_STRING_ELT(out, i, mkChar(rc_langs[i].name));
  UNPROTECT(1);
  return out;
}

static void rc_query_free(SEXP ptr) {
  TSQuery *q = (TSQuery *) R_ExternalPtrAddr(ptr);
  if (q) ts_query_delete(q);
  R_ClearExternalPtr(ptr);
}

/* Compile a query. Returns an external pointer with the predicates of
 * each pattern attached (captures prefixed by "@"), or a string with the
 * error offset when the query does not compile. */
SEXP rc_ts_query_new(SEXP lang, SEXP source) {
  const TSLanguage *language = rc_lang(lang);
  const char *src = translateCharUTF8(STRING_ELT(source, 0));
  uint32_t offset = 0;
  TSQueryError err = TSQueryErrorNone;
  TSQuery *q = ts_query_new(language, src, (uint32_t) strlen(src), &offset, &err);
  if (!q) {
    char buf[96];
    snprintf(buf, sizeof buf, "query error %d at offset %u", (int) err, offset);
    return mkString(buf);
  }
  SEXP ptr = PROTECT(R_MakeExternalPtr(q, R_NilValue, R_NilValue));
  R_RegisterCFinalizerEx(ptr, rc_query_free, TRUE);
  uint32_t npat = ts_query_pattern_count(q);
  SEXP preds = PROTECT(allocVector(VECSXP, npat));
  for (uint32_t p = 0; p < npat; p++) {
    uint32_t nstep = 0;
    const TSQueryPredicateStep *steps = ts_query_predicates_for_pattern(q, p, &nstep);
    SEXP v = PROTECT(allocVector(STRSXP, nstep));
    for (uint32_t s = 0; s < nstep; s++) {
      uint32_t len = 0;
      if (steps[s].type == TSQueryPredicateStepTypeCapture) {
        const char *nm = ts_query_capture_name_for_id(q, steps[s].value_id, &len);
        char *buf = R_alloc(len + 2, 1);
        buf[0] = '@';
        memcpy(buf + 1, nm, len);
        buf[len + 1] = '\0';
        SET_STRING_ELT(v, s, mkCharCE(buf, CE_UTF8));
      } else if (steps[s].type == TSQueryPredicateStepTypeString) {
        const char *str = ts_query_string_value_for_id(q, steps[s].value_id, &len);
        SET_STRING_ELT(v, s, mkCharLenCE(str, (int) len, CE_UTF8));
      } else {
        SET_STRING_ELT(v, s, mkChar(";"));
      }
    }
    SET_VECTOR_ELT(preds, p, v);
    UNPROTECT(1);
  }
  setAttrib(ptr, install("predicates"), preds);
  UNPROTECT(2);
  return ptr;
}

typedef struct {
  int n, cap;
  int *a[12];
} rc_buf;

static void rc_buf_grow(rc_buf *b) {
  if (b->n < b->cap) return;
  int cap = b->cap ? b->cap * 2 : 256;
  for (int i = 0; i < 12; i++) {
    int *p = (int *) realloc(b->a[i], sizeof(int) * cap);
    if (!p) error("out of memory");
    b->a[i] = p;
  }
  b->cap = cap;
}

static void rc_buf_free(rc_buf *b) {
  for (int i = 0; i < 12; i++) free(b->a[i]);
}

static SEXP rc_ivec(int *x, int n) {
  SEXP v = allocVector(INTSXP, n);
  if (n) memcpy(INTEGER(v), x, sizeof(int) * n);
  return v;
}

static SEXP rc_text(const char *src, TSNode node) {
  uint32_t a = ts_node_start_byte(node), b = ts_node_end_byte(node);
  return mkCharLenCE(src + a, (int) (b - a), CE_UTF8);
}

/* Node table in pre-order: id, parent, start/end row and column (1-based,
 * columns in bytes), start/end byte (0-based), named, type, field. */
static SEXP rc_nodes(TSTree *tree, const TSLanguage *lang) {
  rc_buf b = {0};
  TSTreeCursor cur = ts_tree_cursor_new(ts_tree_root_node(tree));
  int stack[1024];
  int depth = 0, next = 0, skipped = 0;
  for (;;) {
    TSNode node = ts_tree_cursor_current_node(&cur);
    rc_buf_grow(&b);
    int id = ++next;
    TSPoint s = ts_node_start_point(node), e = ts_node_end_point(node);
    b.a[0][b.n] = id;
    b.a[1][b.n] = depth ? stack[depth - 1] : 0;
    b.a[2][b.n] = (int) s.row + 1;
    b.a[3][b.n] = (int) s.column + 1;
    b.a[4][b.n] = (int) e.row + 1;
    b.a[5][b.n] = (int) e.column;
    b.a[6][b.n] = (int) ts_node_start_byte(node);
    b.a[7][b.n] = (int) ts_node_end_byte(node);
    b.a[8][b.n] = ts_node_is_named(node);
    b.a[9][b.n] = (int) ts_node_symbol(node);
    b.a[10][b.n] = (int) ts_tree_cursor_current_field_id(&cur);
    b.n++;
    /* Nesting deeper than 1024 is not descended into */
    if (depth < 1024 && ts_tree_cursor_goto_first_child(&cur)) {
      stack[depth++] = id;
      continue;
    }
    if (depth >= 1024) skipped = 1;
    while (!ts_tree_cursor_goto_next_sibling(&cur)) {
      if (!ts_tree_cursor_goto_parent(&cur)) goto done;
      depth--;
    }
  }
done:
  ts_tree_cursor_delete(&cur);
  (void) skipped;
  const char *names[] = {"id", "parent", "line", "col", "end_line", "end_col",
                         "start_byte", "end_byte", "named", "type", "field"};
  SEXP out = PROTECT(allocVector(VECSXP, 11));
  for (int i = 0; i < 8; i++) SET_VECTOR_ELT(out, i, rc_ivec(b.a[i], b.n));
  SEXP named = allocVector(LGLSXP, b.n);
  SET_VECTOR_ELT(out, 8, named);
  for (int i = 0; i < b.n; i++) LOGICAL(named)[i] = b.a[8][i];
  SEXP ty = allocVector(STRSXP, b.n);
  SET_VECTOR_ELT(out, 9, ty);
  SEXP fi = allocVector(STRSXP, b.n);
  SET_VECTOR_ELT(out, 10, fi);
  for (int i = 0; i < b.n; i++) {
    SET_STRING_ELT(ty, i, mkChar(ts_language_symbol_name(lang, (TSSymbol) b.a[9][i])));
    const char *f = b.a[10][i] ? ts_language_field_name_for_id(lang, (TSFieldId) b.a[10][i]) : NULL;
    SET_STRING_ELT(fi, i, f ? mkChar(f) : NA_STRING);
  }
  SEXP nm = PROTECT(allocVector(STRSXP, 11));
  for (int i = 0; i < 11; i++) SET_STRING_ELT(nm, i, mkChar(names[i]));
  setAttrib(out, R_NamesSymbol, nm);
  rc_buf_free(&b);
  UNPROTECT(2);
  return out;
}

static SEXP rc_captures(TSTree *tree, const char *src, TSQuery *q) {
  rc_buf b = {0};
  TSQueryCursor *qc = ts_query_cursor_new();
  ts_query_cursor_set_match_limit(qc, 4096);
  ts_query_cursor_exec(qc, q, ts_tree_root_node(tree));
  TSQueryMatch m;
  SEXP texts = PROTECT(allocVector(VECSXP, 0));
  int ntext = 0, captext = 0;
  while (ts_query_cursor_next_match(qc, &m)) {
    for (uint16_t i = 0; i < m.capture_count; i++) {
      TSNode node = m.captures[i].node;
      rc_buf_grow(&b);
      TSPoint s = ts_node_start_point(node), e = ts_node_end_point(node);
      b.a[0][b.n] = (int) m.id;
      b.a[1][b.n] = (int) m.pattern_index + 1;
      b.a[2][b.n] = (int) s.row + 1;
      b.a[3][b.n] = (int) s.column + 1;
      b.a[4][b.n] = (int) e.row + 1;
      b.a[5][b.n] = (int) e.column;
      b.a[6][b.n] = (int) m.captures[i].index;
      b.a[7][b.n] = (int) ts_node_start_byte(node);
      if (ntext >= captext) {
        captext = captext ? captext * 2 : 256;
        SEXP grown = PROTECT(allocVector(STRSXP, captext));
        for (int k = 0; k < ntext; k++) SET_STRING_ELT(grown, k, STRING_ELT(texts, k));
        UNPROTECT(2);
        texts = PROTECT(grown);
      }
      SET_STRING_ELT(texts, ntext++, rc_text(src, node));
      b.n++;
    }
  }
  ts_query_cursor_delete(qc);
  SEXP out = PROTECT(allocVector(VECSXP, 9));
  for (int i = 0; i < 6; i++) SET_VECTOR_ELT(out, i, rc_ivec(b.a[i], b.n));
  SEXP cap = PROTECT(allocVector(STRSXP, b.n));
  for (int i = 0; i < b.n; i++) {
    uint32_t len = 0;
    const char *nm = ts_query_capture_name_for_id(q, (uint32_t) b.a[6][i], &len);
    SET_STRING_ELT(cap, i, mkCharLenCE(nm, (int) len, CE_UTF8));
  }
  SET_VECTOR_ELT(out, 6, cap);
  SEXP tx = PROTECT(allocVector(STRSXP, b.n));
  for (int i = 0; i < b.n; i++) SET_STRING_ELT(tx, i, STRING_ELT(texts, i));
  SET_VECTOR_ELT(out, 7, tx);
  SET_VECTOR_ELT(out, 8, rc_ivec(b.a[7], b.n));
  const char *names[] = {"match", "pattern", "line", "col", "end_line",
                         "end_col", "capture", "text", "start_byte"};
  SEXP nm = PROTECT(allocVector(STRSXP, 9));
  for (int i = 0; i < 9; i++) SET_STRING_ELT(nm, i, mkChar(names[i]));
  setAttrib(out, R_NamesSymbol, nm);
  rc_buf_free(&b);
  UNPROTECT(5);
  return out;
}

/* Parse `text` once; return list(nodes = <table or NULL>, error = <has
 * error nodes>, captures = list of capture tables, one per query). */
SEXP rc_ts_run(SEXP lang, SEXP text, SEXP queries, SEXP want_nodes) {
  const TSLanguage *language = rc_lang(lang);
  const char *src = translateCharUTF8(STRING_ELT(text, 0));
  TSParser *parser = ts_parser_new();
  if (!ts_parser_set_language(parser, language)) {
    ts_parser_delete(parser);
    error("grammar ABI is not supported by the runtime");
  }
  TSTree *tree = ts_parser_parse_string(parser, NULL, src, (uint32_t) strlen(src));
  ts_parser_delete(parser);
  if (!tree) error("parse failed");
  SEXP out = PROTECT(allocVector(VECSXP, 3));
  if (asLogical(want_nodes) == TRUE) SET_VECTOR_ELT(out, 0, rc_nodes(tree, language));
  SET_VECTOR_ELT(out, 1, ScalarLogical(ts_node_has_error(ts_tree_root_node(tree))));
  R_xlen_t nq = XLENGTH(queries);
  SEXP caps = PROTECT(allocVector(VECSXP, nq));
  for (R_xlen_t i = 0; i < nq; i++) {
    SEXP ptr = VECTOR_ELT(queries, i);
    TSQuery *q = TYPEOF(ptr) == EXTPTRSXP ? (TSQuery *) R_ExternalPtrAddr(ptr) : NULL;
    if (q) SET_VECTOR_ELT(caps, i, rc_captures(tree, src, q));
  }
  SET_VECTOR_ELT(out, 2, caps);
  ts_tree_delete(tree);
  SEXP nm = PROTECT(allocVector(STRSXP, 3));
  SET_STRING_ELT(nm, 0, mkChar("nodes"));
  SET_STRING_ELT(nm, 1, mkChar("error"));
  SET_STRING_ELT(nm, 2, mkChar("captures"));
  setAttrib(out, R_NamesSymbol, nm);
  UNPROTECT(3);
  return out;
}

static const R_CallMethodDef rc_calls[] = {
  {"rc_ts_langs", (DL_FUNC) &rc_ts_langs, 0},
  {"rc_ts_query_new", (DL_FUNC) &rc_ts_query_new, 2},
  {"rc_ts_run", (DL_FUNC) &rc_ts_run, 4},
  {NULL, NULL, 0}
};

void R_init_rkanary(DllInfo *dll) {
  R_registerRoutines(dll, NULL, rc_calls, NULL, NULL);
  R_useDynamicSymbols(dll, FALSE);
}
