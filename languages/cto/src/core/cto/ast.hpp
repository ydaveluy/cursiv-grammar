// The cto language: its AST. Plain structs -- the grammar names
// their members, and the generated builder fills them.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <variant>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace cto::ast {

struct DecoratorIdentifier : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  boolean isArray;
};

// Namespace scope, so the AstNode vocabulary is out of reach here and the
// std spelling is the only one.
using Val = std::variant<std::monostate, bool, std::int64_t, double,
                         std::string, DecoratorIdentifier*>;

struct Decorator : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  vector<Val> arguments;
};

struct Declaration;
struct ClassDeclaration;

// A field of a class body, of a primitive type, of a declared one or a
// relationship. `regex`/`rangeMin`/`rangeMax` apply only to the string and
// numeric kinds the grammar allows them on.
struct Property : cursiv::Extends<cursiv::AstNode> {
  vector<Decorator*> decorators;
  string_view typeName;               // a primitive type
  reference<Declaration> definition;  // any other type
  boolean isReference;
  boolean isArray;
  boolean isOptional;
  string_view name;
  Val defaultValue;
  string_view regex;
  string_view regexFlags;
  optional<float64> rangeMin;
  optional<float64> rangeMax;
  optional<std::int64_t> lengthMin;
  optional<std::int64_t> lengthMax;
  optional<std::int64_t> sizeMin;
  optional<std::int64_t> sizeMax;
};

struct EnumConstant : cursiv::Extends<cursiv::AstNode> {
  vector<Decorator*> decorators;
  string_view name;
  boolean isOptional;
};

struct Declaration : cursiv::Extends<cursiv::AstNode> {
  string_view name;
};

struct EnumDeclaration : cursiv::Extends<Declaration> {
  vector<Decorator*> decorators;
  vector<EnumConstant*> constants;
};

// `scalar Name extends String`: a primitive type with its default and bounds.
struct ScalarDeclaration : cursiv::Extends<Declaration> {
  vector<Decorator*> decorators;
  string_view typeName;
  Val defaultValue;
  string_view regex;
  string_view regexFlags;
  optional<float64> rangeMin;
  optional<float64> rangeMax;
  optional<std::int64_t> lengthMin;
  optional<std::int64_t> lengthMax;
};

// The key or the value of a map.
struct MapEntry : cursiv::Extends<cursiv::AstNode> {
  vector<Decorator*> decorators;
  string_view typeName;               // a primitive type
  reference<Declaration> definition;  // any other type
  boolean isReference;
};

struct MapDeclaration : cursiv::Extends<Declaration> {
  vector<Decorator*> decorators;
  MapEntry* key;
  MapEntry* value;
};

// The five class kinds share decorators, abstractness, heritage and fields.
// Concepts leave identifiedBy empty; the grammar controls each kind.
struct ClassDeclaration : cursiv::Extends<Declaration> {
  vector<Decorator*> decorators;
  boolean isAbstract;
  reference<ClassDeclaration> extends;
  boolean isIdentified;
  string_view identifiedBy;
  vector<Property*> properties;
};

struct AssetDeclaration : cursiv::Extends<ClassDeclaration> {};
struct ConceptDeclaration : cursiv::Extends<ClassDeclaration> {};
struct ParticipantDeclaration : cursiv::Extends<ClassDeclaration> {};
struct TransactionDeclaration : cursiv::Extends<ClassDeclaration> {};
struct EventDeclaration : cursiv::Extends<ClassDeclaration> {};

// One type of `import namespace.{Type as Alias}`.
struct ImportedType : cursiv::Extends<cursiv::AstNode> {
  reference<Declaration> definition;
  optional<string_view> alias;
};

// `import namespace.Type` sets `definition`; `.*` and `.{...}` set `path`.
struct Import : cursiv::Extends<cursiv::AstNode> {
  reference<Declaration> definition;
  string_view path;
  boolean wildcard;
  vector<ImportedType*> types;
  optional<string_view> uri;
};

struct Model : cursiv::Extends<cursiv::AstNode> {
  optional<string> concertoVersion;
  vector<Decorator*> decorators;
  string_view namespaceName;
  vector<Import*> imports;
  vector<Declaration*> declarations;
};

}  // namespace cto::ast
