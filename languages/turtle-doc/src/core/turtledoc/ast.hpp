// The turtledoc language: its AST. RDF terms share one base so subject,
// predicate and object positions all read as `Term*`; a prefixed name links its
// `prefix:` to the declaration and keeps the local part as text.
#pragma once

#include "cursiv/syntax-tree/AstNode.hpp"

namespace turtledoc::ast {

struct Term : cursiv::Extends<cursiv::AstNode> {};

struct IriRef : cursiv::Extends<Term> {
  string value;
};

struct PrefixDecl;
struct SparqlPrefixDecl;

// `ex:Type`, `:x` or `ex:`.
struct PrefixedTerm : cursiv::Extends<Term> {
  reference<PrefixDecl, SparqlPrefixDecl> prefix;  // `ex:`, colon included
  string_view local;                               // empty for `ex:`
};

struct BlankNode : cursiv::Extends<Term> {
  string_view label;  // empty for the anonymous `[]` spelling
};

struct Collection : cursiv::Extends<Term> {
  vector<Term*> items;
};

// The `a` shorthand for rdf:type. No payload: the node's type is the fact.
struct RdfType : cursiv::Extends<Term> {};

struct NumberLit : cursiv::Extends<Term> {
  string_view text;  // integer/decimal/double are shapes of one lexeme
};

struct BoolLit : cursiv::Extends<Term> {
  boolean value;
};

struct RdfLiteral : cursiv::Extends<Term> {
  string value;
  string_view lang;  // set for a `@lang` tag, else empty
  Term* datatype{};  // set for a `^^iri` suffix, else null
};

struct PredicateObject : cursiv::Extends<cursiv::AstNode> {
  Term* predicate{};
  vector<Term*> objects;
};

struct PredicateObjectList : cursiv::Extends<cursiv::AstNode> {
  vector<PredicateObject*> items;
};

struct BlankNodePropertyList : cursiv::Extends<Term> {
  PredicateObjectList* properties{};
};

struct Statement : cursiv::Extends<cursiv::AstNode> {};

struct Triples : cursiv::Extends<Statement> {
  Term* subject{};
  PredicateObjectList* properties{};  // null for a bare `[ ... ] .`
};

struct PrefixDecl : cursiv::Extends<Statement> {
  string_view name;  // `ex:`, colon included
  string iri;
};

struct BaseDecl : cursiv::Extends<Statement> {
  string iri;
};

struct SparqlPrefixDecl : cursiv::Extends<Statement> {
  string_view name;
  string iri;
};

struct SparqlBaseDecl : cursiv::Extends<Statement> {
  string iri;
};

struct Document : cursiv::Extends<cursiv::AstNode> {
  vector<Statement*> statements;
};

}  // namespace turtledoc::ast
