#include "tree_sitter/parser.h"

enum Token {
  TEXT,
  AT,
  LINE_END,
  ARGUMENT_CONTENT,
  DOUBLE_CONTENT,
  TRIPLE_CONTENT,
};

static void advance(TSLexer *lexer) {
  lexer->advance(lexer, false);
}

static bool take(TSLexer *lexer, int32_t c) {
  if (lexer->lookahead != c) return false;
  advance(lexer);
  return true;
}

static bool space(TSLexer *lexer) {
  return take(lexer, ' ') || take(lexer, '\t');
}

static bool name_char(int32_t c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         c == '_' || c == '.';
}

// A directive occupies its line. Keep prose and at-rules with trailing
// content in the host language. Leave multiline arguments to the parser.
static bool directive(TSLexer *lexer) {
  take(lexer, '@');
  take(lexer, '!');
  if (!name_char(lexer->lookahead)) return false;
  while (name_char(lexer->lookahead)) advance(lexer);
  while (space(lexer)) {}
  if (take(lexer, '(')) {
    unsigned depth = 1;
    while (depth) {
      if (lexer->eof(lexer) || lexer->lookahead == '\n' ||
          lexer->lookahead == '{') return true;
      if (take(lexer, '(')) depth++;
      else if (take(lexer, ')')) depth--;
      else advance(lexer);
    }
    while (space(lexer)) {}
  }
  return lexer->eof(lexer) || lexer->lookahead == '~' ||
         lexer->lookahead == '\r' || lexer->lookahead == '\n';
}

// Stop before the opener so the grammar can distinguish {{, {{{ and {{--.
static bool text(TSLexer *lexer) {
  bool line_start = lexer->get_column(lexer) == 0;
  bool consumed = false;
  lexer->result_symbol = TEXT;
  while (!lexer->eof(lexer)) {
    lexer->mark_end(lexer);
    if (line_start && space(lexer)) {
      consumed = true;
      continue;
    }
    bool at = take(lexer, '@');
    if (take(lexer, '{')) {
      if (lexer->lookahead == '{') return consumed;
    } else if (at && line_start) {
      lexer->mark_end(lexer);
      if (directive(lexer)) {
        lexer->result_symbol = AT;
        return true;
      }
    } else if (!at) {
      if (take(lexer, '\n')) {
        lexer->mark_end(lexer);
        return true;
      }
      advance(lexer);
    }
    consumed = true;
    line_start = false;
  }
  lexer->mark_end(lexer);
  return consumed;
}

// Edge counts nested delimiter pairs without parsing JavaScript.
static bool content(TSLexer *lexer, enum Token token) {
  const int32_t left = token == ARGUMENT_CONTENT ? '(' : '{';
  const int32_t right = token == ARGUMENT_CONTENT ? ')' : '}';
  unsigned depth = 0;
  bool consumed = false;
  lexer->result_symbol = token;
  while (!lexer->eof(lexer)) {
    lexer->mark_end(lexer);
    if (take(lexer, left)) {
      depth++;
    } else if (take(lexer, right)) {
      if (depth) {
        depth--;
      } else if (token == ARGUMENT_CONTENT ||
                 (take(lexer, '}') && (token == DOUBLE_CONTENT || take(lexer, '}')))) {
        return consumed;
      }
    } else {
      advance(lexer);
    }
    consumed = true;
  }
  return false;
}

bool tree_sitter_edge_external_scanner_scan(void *payload, TSLexer *lexer,
                                            const bool *valid) {
  if (valid[TEXT] || valid[AT]) {
    return !lexer->eof(lexer) && text(lexer) && valid[lexer->result_symbol];
  }
  if (valid[LINE_END]) {
    while (space(lexer)) {}
    take(lexer, '\r');
    lexer->result_symbol = LINE_END;
    return lexer->eof(lexer) || take(lexer, '\n');
  }
  for (enum Token token = ARGUMENT_CONTENT; token <= TRIPLE_CONTENT; token++) {
    if (valid[token]) return content(lexer, token);
  }
  return false;
}

void *tree_sitter_edge_external_scanner_create(void) { return NULL; }
void tree_sitter_edge_external_scanner_destroy(void *payload) {}
unsigned tree_sitter_edge_external_scanner_serialize(void *payload, char *buffer) { return 0; }
void tree_sitter_edge_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {}
