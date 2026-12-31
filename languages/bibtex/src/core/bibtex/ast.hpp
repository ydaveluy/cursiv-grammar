#pragma once
#include "cursiv/syntax-tree/AstNode.hpp"

namespace bibtex::ast {
struct StringMacro;
struct ValuePart : cursiv::Extends<cursiv::AstNode> {};
struct TextPart : cursiv::Extends<ValuePart> {
  string_view text;
};
struct BracedPart : cursiv::Extends<TextPart> {};
struct QuotedPart : cursiv::Extends<TextPart> {};
struct NumberPart : cursiv::Extends<TextPart> {};
struct MacroPart : cursiv::Extends<ValuePart> {
  reference<StringMacro> macro;
};
struct Value : cursiv::Extends<cursiv::AstNode> {
  vector<ValuePart*> parts;
};
struct Field : cursiv::Extends<cursiv::AstNode> {
  string_view key;
  Value* value = nullptr;
};
// One name and its value in an `@string`.
struct StringMacro : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  Value* value = nullptr;
};
struct Declaration : cursiv::Extends<cursiv::AstNode> {};
struct Entry : cursiv::Extends<Declaration> {
  string_view type;
  string_view citekey;
  string_view open, close;
  boolean hasKeySeparator = false;
  vector<Field*> fields;
};
struct StringDef : cursiv::Extends<Declaration> {
  string_view open, close;
  vector<StringMacro*> fields;
};
struct Preamble : cursiv::Extends<Declaration> {
  string_view open, close;
  Value* value = nullptr;
};
struct Comment : cursiv::Extends<Declaration> {
  string_view raw;
};
struct Document : cursiv::Extends<cursiv::AstNode> {
  vector<Declaration*> declarations;
};
}  // namespace bibtex::ast
