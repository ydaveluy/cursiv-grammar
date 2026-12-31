#pragma once

#include "cursiv/syntax-tree/AstNode.hpp"

namespace mps::ast {
struct RowDecl : cursiv::Extends<cursiv::AstNode> {
  string_view type;
  string_view name;
};
struct Entry : cursiv::Extends<cursiv::AstNode> {
  string_view value;
};
struct RowEntry : cursiv::Extends<Entry> {
  reference<RowDecl> row;
};
// An entry of a quadratic section names a column.
struct ColumnEntry : cursiv::Extends<Entry> {
  string_view column;
};
struct ColumnItem : cursiv::Extends<cursiv::AstNode> {};
struct ColumnCard : cursiv::Extends<ColumnItem> {
  string_view name;
  vector<Entry*> entries;
};
struct Marker : cursiv::Extends<ColumnItem> {
  string_view name;
  string_view kind;
};
struct DataCard : cursiv::Extends<cursiv::AstNode> {
  vector<string_view> fields;
};
struct BoundCard : cursiv::Extends<cursiv::AstNode> {
  string_view key;
  vector<string_view> fields;
};
struct QuadraticSection : cursiv::Extends<cursiv::AstNode> {
  string_view kind;
  optional<reference<RowDecl>> row;
  vector<ColumnCard*> cards;
};
struct Model : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  optional<string_view> remark;  // the rest of the NAME card
  boolean free;
  vector<string_view> objectiveSenses;
  vector<RowDecl*> rows;
  vector<ColumnItem*> columns;
  vector<DataCard*> rhs;
  vector<DataCard*> ranges;
  vector<BoundCard*> bounds;
  vector<QuadraticSection*> quadratic;
};
}  // namespace mps::ast
