// Protobuf proto2/proto3 declarations: one node per grammar shape. A scalar
// field type is text, a named one a reference to its declaration.
#pragma once

#include <cstdint>
#include <string_view>
#include <variant>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace protobuf::ast {

struct Import : cursiv::Extends<cursiv::AstNode> {
  string path;
  boolean isPublic;
  boolean isWeak;
};

struct Package : cursiv::Extends<cursiv::AstNode> {
  string_view name;
};

struct MessageValue;
struct MessageListValue;
struct IdentRef;
struct NumberLiteral : cursiv::Extends<cursiv::AstNode> {
  string_view text;
  boolean floating;
};
struct EnumDef;
struct ExtendDef;
struct Group;
struct MessageDef;

using ConstantValue =
    std::variant<std::monostate, NumberLiteral*, bool, std::string, IdentRef*,
                 MessageValue*, MessageListValue*>;

struct IdentRef : cursiv::Extends<cursiv::AstNode> {
  string_view name;  // unresolved: names a const, an enum value, or an option
};

struct MessageFieldValue : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  ConstantValue value;
};

struct MessageValue : cursiv::Extends<cursiv::AstNode> {
  vector<MessageFieldValue*> fields;
};

struct MessageListValue : cursiv::Extends<cursiv::AstNode> {
  vector<ConstantValue> items;
};

struct OptionName : cursiv::Extends<cursiv::AstNode> {
  string_view name;  // fullIdent, or the '(' fullIdent ')' extension name
  boolean isExtension;
  optional<string_view> suffix;  // trailing .fullIdent after the ')'
};

struct OptionDecl : cursiv::Extends<cursiv::AstNode> {
  OptionName* name;
  ConstantValue value;
};

struct FieldOption : cursiv::Extends<cursiv::AstNode> {
  OptionName* name;
  ConstantValue value;
};

enum class FieldLabel : std::uint8_t { optional_, repeated_, required_ };

struct Field : cursiv::Extends<cursiv::AstNode> {
  optional<FieldLabel> label;
  string_view scalarType;               // empty for a named type
  reference<MessageDef, EnumDef> type;  // dotted, optional leading dot
  string_view name;
  string_view number;
  vector<FieldOption*> options;
};

struct OneofField : cursiv::Extends<cursiv::AstNode> {
  string_view scalarType;
  reference<MessageDef, EnumDef> type;
  string_view name;
  string_view number;
  vector<FieldOption*> options;
};

struct Oneof : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  vector<OneofField*> fields;
  vector<Group*> groups;
  vector<OptionDecl*> options;
};

struct MapField : cursiv::Extends<cursiv::AstNode> {
  string_view keyType;
  string_view scalarValueType;
  reference<MessageDef, EnumDef> valueType;
  string_view name;
  string_view number;
  vector<FieldOption*> options;
};

struct ReservedRange : cursiv::Extends<cursiv::AstNode> {
  string_view from;
  optional<string_view> to;  // set for "N to M"
  boolean toMax;             // set for "N to max"
};

struct Reserved : cursiv::Extends<cursiv::AstNode> {
  vector<ReservedRange*> ranges;  // "reserved 2, 9 to 11;"
  vector<string> fieldNames;      // "reserved \"foo\", \"bar\";"
};

// Options apply to every range in this source declaration.
struct Extensions : cursiv::Extends<cursiv::AstNode> {
  vector<ReservedRange*> ranges;
  vector<FieldOption*> options;
};

struct EnumField : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  string_view value;
  vector<FieldOption*> options;
};

struct EnumDef : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  vector<EnumField*> fields;
  vector<OptionDecl*> options;
  vector<Reserved*> reserved;
};

struct MessageDef : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  vector<Field*> fields;
  vector<EnumDef*> enums;
  vector<MessageDef*> messages;
  vector<ExtendDef*> extends_;
  vector<OptionDecl*> options;
  vector<Oneof*> oneofs;
  vector<MapField*> mapFields;
  vector<Reserved*> reserved;
  vector<Group*> groups;
  vector<Extensions*> extensions;
};

// name is the original group/type name; protoc's field name is its ASCII
// lowercase spelling. The inherited members are the group's message body.
struct Group : cursiv::Extends<MessageDef> {
  optional<FieldLabel> label;
  string_view number;
  vector<FieldOption*> fieldOptions;
};

struct ExtendDef : cursiv::Extends<cursiv::AstNode> {
  reference<MessageDef> target;
  vector<Field*> fields;
  vector<Group*> groups;
};

struct Rpc : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  boolean requestStream;
  reference<MessageDef> requestType;
  boolean responseStream;
  reference<MessageDef> responseType;
  vector<OptionDecl*> options;
};

struct ServiceDef : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  vector<Rpc*> rpcs;
  vector<OptionDecl*> options;
};

struct Document : cursiv::Extends<cursiv::AstNode> {
  string syntax = "proto2";  // protoc's default when no header is written
  vector<Import*> imports;
  vector<Package*> packages;  // the grammar allows more than one
  vector<OptionDecl*> options;
  vector<MessageDef*> messages;
  vector<EnumDef*> enums;
  vector<ExtendDef*> extends_;
  vector<ServiceDef*> services;
};

}  // namespace protobuf::ast
