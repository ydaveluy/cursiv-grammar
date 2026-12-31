#pragma once

#include "cursiv/syntax-tree/AstNode.hpp"

namespace muddb::ast {

struct Room;

struct KeyExpr : cursiv::Extends<cursiv::AstNode> {};
struct KeyReference : cursiv::Extends<KeyExpr> {
  reference<Room> value;
};
struct LegacyKey : cursiv::Extends<KeyExpr> {
  string_view text;
};
struct KeyNot : cursiv::Extends<KeyExpr> {
  KeyExpr* operand = nullptr;
};
struct KeyBinary : cursiv::Extends<KeyExpr> {
  string_view op;
  KeyExpr* left = nullptr;
  KeyExpr* right = nullptr;
};
struct ExtraLine : cursiv::Extends<cursiv::AstNode> {
  string_view text;
};

struct Room : cursiv::Extends<cursiv::AstNode> {
  string_view name;  // the object number, without `#`
  optional<string_view> title;
  optional<string_view> description;
  reference<Room> location;
  reference<Room> contents;
  reference<Room> exits;
  reference<Room> next_room;
  KeyExpr* key = nullptr;
  optional<string_view> fail_message;
  optional<string_view> succ_message;
  optional<string_view> ofail;
  optional<string_view> osuccess;
  reference<Room> owner;
  optional<string_view> pennies;
  optional<string_view> flags;
  optional<string_view> password;
  vector<ExtraLine*> extras;
};

struct Db : cursiv::Extends<cursiv::AstNode> {
  vector<Room*> rooms;
};

}  // namespace muddb::ast
