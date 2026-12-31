// The antlr language: its AST for one grammar file (lexer, parser or
// combined). Plain structs -- the grammar names their members, and the
// generated builder fills them.
#pragma once

#include "cursiv/syntax-tree/AstNode.hpp"

namespace antlr::ast {

enum class EbnfKind : std::uint8_t { none, question, star, plus };

// Shared by every element an alternative can hold: what comes after it
// (`?`, `*`, `+`, and their non-greedy twin) is one shape regardless of what
// the element itself is.
struct Element : cursiv::Extends<cursiv::AstNode> {
  EbnfKind suffix = EbnfKind::none;
  boolean nonGreedy;
};

struct ParserRule;

// A call to a parser rule: `expr`, `expr[3]`, `id<assoc=right>`.
struct RuleRef : cursiv::Extends<Element> {
  reference<ParserRule> rule;
  string_view args;  // the `[...]` text, unquoted of its brackets; empty
  vector<string_view> options;
};

// What a token name links to: an entry of `tokens {}`, or a lexer rule.
struct Token : cursiv::VirtualExtends<cursiv::AstNode> {
  string_view name;
};

// A reference to a token by name: `ID`, `EOF`. In a lexer rule, it calls
// another lexer rule.
struct TokenRef : cursiv::Extends<Element> {
  reference<Token> token;
  vector<string_view> options;
};

// A quoted literal used as a token: `'if'`, `'a'`. Kept quoted, like every
// other raw-text member in this AST.
struct StringLit : cursiv::Extends<Element> {
  string_view text;
  vector<string_view> options;
};

// `'a'..'z'`: both endpoints quoted, as written.
struct CharRange : cursiv::Extends<Element> {
  string_view from;
  string_view to;
};

struct Wildcard : cursiv::Extends<Element> {
  vector<string_view> options;
};

// `[a-zA-Z_]`, `[\r\n]`: the bracket set of a lexer rule, brackets stripped.
struct CharSet : cursiv::Extends<Element> {
  string_view body;
};

// `~X`, `~(X | Y | Z)`: one or more of TokenRef/StringLit/CharRange/CharSet.
struct NotSet : cursiv::Extends<Element> {
  vector<Element*> items;
};

struct Option;
struct NamedAction;
struct Alt;

// A parenthesised group: `(a | b)`, also a lexer alternative block. `options`
// and `actions` hold the rare `(options {...} : a | b)` prelude.
struct Block : cursiv::Extends<Element> {
  vector<Option*> options;
  vector<NamedAction*> actions;
  vector<Alt*> alternatives;
};

// `x=atom`, `xs+=block`: a labeled element. `value` is a bare atom or block,
// its own suffix (if any) belongs to this node, not to `value`.
struct Labeled : cursiv::Extends<Element> {
  string_view name;
  boolean isList;  // `+=` rather than `=`
  Element* value;
};

// An inline action or semantic predicate: `{ ... }`, `{ ... }?`. `options`
// holds the rare `<...>` after a predicate.
struct Action : cursiv::Extends<Element> {
  string_view text;
  boolean isPredicate;
  vector<string_view> options;
};

struct Mode;

// An entry of `channels {}`.
struct Channel : cursiv::Extends<cursiv::AstNode> {
  string_view name;
};

// `-> skip`, `-> channel(HIDDEN)`, `-> type(NAME), mode(X)`: one command.
struct LexerCommand : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  // The name given to `type`, `mode`, `pushMode` or `channel`.
  reference<Token, Mode, Channel> target;
  string_view arg;  // a number, or what another command takes
};

// One alternative: a rule's top-level arm (`label` may be set, no
// `commands`), or a nested block's arm (`label` empty), or a lexer rule's
// arm (`commands` may be set, `label` empty).
struct Alt : cursiv::Extends<cursiv::AstNode> {
  vector<string_view> options;
  vector<Element*> elements;
  string_view label;  // the `#Name` after a top-level rule alternative
  vector<LexerCommand*> commands;
};

// `@parser::members {...}`, a rule's `@init {...}`: `scope` is only ever set
// on the grammar-level form.
struct NamedAction : cursiv::Extends<cursiv::AstNode> {
  string_view scope;
  string_view name;
  string_view text;
};

struct CatchClause : cursiv::Extends<cursiv::AstNode> {
  string_view argType;  // the `[...]` of `catch [...] {...}`
  string_view body;
};

struct Grammar;

// `name = value;` inside `options { ... }`. `value` is kept as its whole
// source span: a dotted name, a quoted string, an action or an int.
struct Option : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  string_view value;
  reference<Grammar> vocab;  // of `tokenVocab = Grammar`, instead of `value`
};

// `import Grammar;` or `import Label = Grammar;`.
struct Import : cursiv::Extends<cursiv::AstNode> {
  reference<Grammar> grammar;
  string_view label;  // empty unless the `label = Grammar` form is used
};

struct RuleDecl : cursiv::VirtualExtends<cursiv::AstNode> {};

struct ParserRule : cursiv::Extends<RuleDecl> {
  string_view name;
  string_view args;         // `ruleref`-style `[...]`, this rule's own params
  string_view returnsText;  // `returns [...]`
  vector<string_view> throwsTypes;
  string_view locals;  // `locals [...]`
  vector<Option*> ruleOptions;
  vector<NamedAction*> ruleActions;
  vector<Alt*> alternatives;
  vector<CatchClause*> catches;
  string_view finallyAction;  // empty when there is no `finally` clause
};

struct LexerRule : cursiv::Extends<RuleDecl, Token> {
  boolean fragment;
  vector<Option*> ruleOptions;
  vector<Alt*> alternatives;
};

struct Mode : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  vector<LexerRule*> rules;
};

// The document root: one grammar file. `lexerOnly`/`parserOnly` are both
// false for a combined grammar (`grammar X;`).
struct Grammar : cursiv::Extends<cursiv::AstNode> {
  boolean lexerOnly;
  boolean parserOnly;
  string_view name;
  vector<Option*> options;
  vector<Import*> imports;
  vector<Token*> tokens;
  vector<Channel*> channels;
  vector<NamedAction*> actions;
  vector<RuleDecl*> rules;
  vector<Mode*> modes;
};

}  // namespace antlr::ast
