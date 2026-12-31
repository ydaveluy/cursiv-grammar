#pragma once

#include "cursiv/syntax-tree/AstNode.hpp"

namespace rcs::ast {

struct Symbol : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  string_view revision;
};

struct Delta;

// A lock names its holder and the locked revision.
struct Lock : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  reference<Delta> revision;
};

struct NewPhrase : cursiv::Extends<cursiv::AstNode> {
  vector<string> words;
};

struct Admin : cursiv::Extends<cursiv::AstNode> {
  reference<Delta> head;
  optional<string_view> branch;
  vector<string_view> access;
  vector<Symbol*> symbols;
  vector<Lock*> locks;
  bool strict = false;
  optional<string> integrity;
  optional<string> comment;
  optional<string> expand;
  vector<NewPhrase*> newphrases;
};

struct Delta : cursiv::Extends<cursiv::AstNode> {
  string_view name;  // the revision number
  string_view date;
  string_view author;
  string_view state;
  vector<reference<Delta>> branches;
  reference<Delta> next;
  optional<string_view> commitid;
  vector<NewPhrase*> newphrases;
};

struct DeltaText : cursiv::Extends<cursiv::AstNode> {
  reference<Delta> revision;
  string log;
  vector<NewPhrase*> newphrases;
  string text;
  bool hasText = false;
};

struct File : cursiv::Extends<cursiv::AstNode> {
  Admin* admin;
  vector<Delta*> deltas;
  string desc;
  vector<DeltaText*> deltatexts;
};

}  // namespace rcs::ast
