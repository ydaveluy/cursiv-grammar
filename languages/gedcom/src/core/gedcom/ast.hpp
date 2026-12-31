#pragma once
#include "cursiv/syntax-tree/AstNode.hpp"

namespace gedcom::ast {

struct Line : cursiv::Extends<cursiv::AstNode> {
  string_view level;
  string_view name;
  string_view tag;
  // A value is either text or a pointer to the line with that `name`.
  string_view value;
  reference<Line> pointer;
  boolean hasValue = false;
};

struct Document : cursiv::Extends<cursiv::AstNode> {
  vector<Line*> lines;
  boolean bom = false;
};

}  // namespace gedcom::ast
