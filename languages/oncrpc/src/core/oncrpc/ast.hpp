// The oncrpc language: its AST for XDR (RFC 4506) type/constant definitions
// and ONCRPCv2 (RFC 5531) program/version/procedure declarations.
#pragma once

#include <cstdint>
#include <string_view>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace oncrpc::ast {

// A value is written as a literal, kept as text, or as the name of a constant.
using ConstValue = std::string_view;

struct ConstantDef;
struct EnumConst;
struct ProgramDef;
struct VersionDef;
struct ProcedureDef;
struct StructDef;
struct UnionDef;
struct EnumDef;
struct ValueDecl;

// The name of a constant, of an enum value or of a part of a program.
using ConstantRef = cursiv::reference<ConstantDef, EnumConst, ProgramDef,
                                      VersionDef, ProcedureDef>;

struct Definition : cursiv::Extends<cursiv::AstNode> {};

struct TypeSpec : cursiv::Extends<cursiv::AstNode> {};

enum class Primitive : std::uint8_t {
  int_,
  unsigned_int,
  hyper,
  unsigned_hyper,
  float_,
  double_,
  quadruple,
  bool_,
  char_,
  unsigned_char,
  short_,
  unsigned_short,
  long_,
  unsigned_long,
};

struct PrimitiveType : cursiv::Extends<TypeSpec> {
  Primitive kind;
};

// The name of a `typedef`, `enum`, `struct` or `union`.
struct NamedType : cursiv::Extends<TypeSpec> {
  reference<StructDef, UnionDef, EnumDef, ValueDecl> name;
  string_view prefix;
};

struct OpaqueType : cursiv::Extends<TypeSpec> {};
struct StringType : cursiv::Extends<TypeSpec> {};

struct EnumConst : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  ConstValue value;
  ConstantRef constant;
};

struct EnumType : cursiv::Extends<TypeSpec> {
  vector<EnumConst*> consts;
};

struct Declaration : cursiv::Extends<cursiv::AstNode> {};

struct VoidDecl : cursiv::Extends<Declaration> {
  string_view name;
};

enum class Bound : std::uint8_t { plain, fixed, variable };

struct ValueDecl : cursiv::Extends<Declaration> {
  TypeSpec* type;
  string_view name;
  vector<string_view> extraNames;
  boolean pointer;
  Bound bound;
  optional<ConstValue> size;  // a literal bound of an array
  ConstantRef constant;
};

struct StructType : cursiv::Extends<TypeSpec> {
  vector<Declaration*> members;
};

struct CaseLabel : cursiv::Extends<cursiv::AstNode> {
  ConstValue value;
  ConstantRef constant;
};

struct CaseSpec : cursiv::Extends<cursiv::AstNode> {
  vector<CaseLabel*> labels;
  Declaration* body;
};

struct UnionType : cursiv::Extends<TypeSpec> {
  Declaration* discriminant;
  vector<CaseSpec*> cases;
  Declaration* defaultCase;  // null when the union has no default arm
};

struct TypedefDef : cursiv::Extends<Definition> {
  Declaration* decl;
};

struct EnumDef : cursiv::Extends<Definition> {
  string_view name;
  EnumType* body;
};

struct StructDef : cursiv::Extends<Definition> {
  string_view name;
  StructType* body;
};

struct UnionDef : cursiv::Extends<Definition> {
  string_view name;
  UnionType* body;
};

struct ConstantDef : cursiv::Extends<Definition> {
  string_view name;
  ConstValue value;
  ConstantRef constant;
};

struct ProcedureDef : cursiv::Extends<cursiv::AstNode> {
  TypeSpec* returnType;  // null for `void`
  string_view name;
  vector<Declaration*> arguments;
  ConstValue number;
  ConstantRef constant;
};

struct VersionDef : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  vector<ProcedureDef*> procedures;
  ConstValue number;
  ConstantRef constant;
};

struct ProgramDef : cursiv::Extends<Definition> {
  string_view name;
  vector<VersionDef*> versions;
  ConstValue number;
  ConstantRef constant;
};

struct Specification : cursiv::Extends<cursiv::AstNode> {
  vector<Definition*> items;
};

}  // namespace oncrpc::ast
