#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "turing/ast.hpp"

namespace turing_three_types {
struct Case {
  const char* id;
  std::string_view source;
  bool valid;
};
inline constexpr Case cases[] = {
    {"enum", "type Color : enum(red, green, blue)", true},
    {"enum-singleton", "type Bit : enum(zero)", true},
    {"enum-variable", "var c : enum(red, green)", true},
    {"enum-array-index", "var a : array enum(left,right) of int", true},
    {"set-range", "type Small : set of 0..2", true},
    {"set-named", "var s : set of Color", true},
    {"set-enum", "type Flags : set of enum(off,on)", true},
    {"composed-array", "var a : array enum(left,right), 1..2 of set of Color",
     true},
    {"pointer", "type Link : pointer to list", true},
    {"pointer-record", "type Node : record next : pointer to list end record",
     true},
    {"qualified-index", "type Colors : set of M.Color", true},
    {"parameter-types",
     "proc visit(p : pointer to list, s : set of Color) end visit", true},
    {"result-type", "fcn head : pointer to list result nil(list) end head",
     true},
    {"enum-empty", "type E : enum()", false},
    {"enum-trailing-comma", "type E : enum(a,)", false},
    {"enum-missing-comma", "type E : enum(a b)", false},
    {"enum-keyword", "type E : enum(int)", false},
    {"enum-duplicate", "type E : enum(red, red)", false},
    {"set-missing-of", "type S : set Color", false},
    {"set-missing-base", "type S : set of", false},
    {"set-record", "type S : set of record x : int end record", false},
    {"pointer-caret-alias", "type P : ^List", false},
    {"pointer-array", "type P : pointer to array 1..2 of int", false},
    {"pointer-missing-to", "type P : pointer List", false},
    {"pointer-qualified-collection", "type P : pointer to M.List", false},
};

inline void run(const auto& services) {
  namespace ast = turing::ast;
  for (const auto& test : cases) {
    const auto v =
        cursiv::test::validationHelper(services, std::string(test.source));
    const auto& r = v.document->parseResult;
    const bool syntax =
        r.accepted && !r.cst().recovered() && r.diagnostics.empty();
    const bool clean = syntax && v.diagnostics.empty();
    CHECK(clean == test.valid);
    if (!syntax) continue;
    const auto* root = r.template valueAs<ast::Program>();
    REQUIRE(root);
    CHECK(root->parent == v.document.get());
    REQUIRE(root->items.size() == 1);
    std::unordered_set<const cursiv::AstNode*> seen;

    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      REQUIRE(seen.insert(&node).second);
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &node);
            REQUIRE(node.cstNodeId < r.cst().size());
            REQUIRE(child.cstNodeId < r.cst().size());
            CHECK(r.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    walk(walk, *root);

    REQUIRE(seen.size() == r.nodes().size());
    const auto* declaration = cursiv::ast_cast<ast::TypeDecl>(root->items[0]);
    const auto* variable = cursiv::ast_cast<ast::VarDecl>(root->items[0]);
    const auto* subprogram =
        cursiv::ast_cast<ast::SubprogramDecl>(root->items[0]);
    const std::string_view id = test.id;
    if (id == "enum-duplicate") {
      const auto* enumeration =
          declaration ? cursiv::ast_cast<ast::EnumType>(declaration->typeSpec)
                      : nullptr;
      const auto offset = test.source.rfind("red");
      REQUIRE(enumeration);
      REQUIRE(enumeration->names.size() == 2);
      CHECK(enumeration->names[0] == "red");
      CHECK(enumeration->names[1] == "red");
      REQUIRE(v.diagnostics.size() == 1);
      REQUIRE(v.diagnostics[0].code);
      REQUIRE(v.diagnostics[0].code->isString());
      CHECK(v.diagnostics[0].code->string() == "turing.enum-duplicate");
      CHECK(v.diagnostics[0].range.begin == offset);
      CHECK(v.diagnostics[0].range.end == offset + 3);
      continue;
    }
    REQUIRE(clean);
    const auto* type = declaration  ? declaration->typeSpec
                       : variable   ? variable->typeSpec
                       : subprogram ? subprogram->returnType
                                    : nullptr;
    if (id == "parameter-types") {
      REQUIRE(subprogram);
      REQUIRE(!subprogram->isFunction);
      CHECK(subprogram->name == "visit");
      CHECK(subprogram->endName == "visit");
      REQUIRE(subprogram->params.size() == 2);
      const auto* first =
          cursiv::ast_cast<ast::SimpleParamType>(subprogram->params[0]->type);
      const auto* second =
          cursiv::ast_cast<ast::SimpleParamType>(subprogram->params[1]->type);
      const auto* pointer =
          first ? cursiv::ast_cast<ast::PointerType>(first->type) : nullptr;
      const auto* set =
          second ? cursiv::ast_cast<ast::SetType>(second->type) : nullptr;
      const auto* named =
          set ? cursiv::ast_cast<ast::NamedType>(set->base) : nullptr;
      REQUIRE(pointer);
      CHECK(pointer->collection == "list");
      REQUIRE(named);
      CHECK(named->name == "Color");
    } else if (id == "enum" || id == "enum-singleton" ||
               id == "enum-variable") {
      const auto* enumeration = cursiv::ast_cast<ast::EnumType>(type);
      const std::size_t expected = id == "enum"             ? 3
                                   : id == "enum-singleton" ? 1
                                                            : 2;
      REQUIRE(enumeration);
      REQUIRE(enumeration->names.size() == expected);
      CHECK(enumeration->names[0] == (id == "enum-singleton" ? "zero" : "red"));
      REQUIRE(expected <= 1 || enumeration->names[1] == "green");
      REQUIRE(expected <= 2 || enumeration->names[2] == "blue");
    } else if (id == "set-range" || id == "set-named" || id == "set-enum" ||
               id == "qualified-index") {
      const auto* set = cursiv::ast_cast<ast::SetType>(type);
      REQUIRE(set);
      if (id == "set-range") {
        const auto* range = cursiv::ast_cast<ast::SubrangeType>(set->base);
        const auto* low =
            range ? cursiv::ast_cast<ast::IntLit>(range->low) : nullptr;
        const auto* high =
            range ? cursiv::ast_cast<ast::IntLit>(range->high) : nullptr;
        REQUIRE(low);
        CHECK(low->value == 0);
        REQUIRE(high);
        CHECK(high->value == 2);
      } else if (id == "set-enum") {
        const auto* enumeration = cursiv::ast_cast<ast::EnumType>(set->base);
        REQUIRE(enumeration);
        REQUIRE(enumeration->names.size() == 2);
        CHECK(enumeration->names[0] == "off");
        CHECK(enumeration->names[1] == "on");
      } else {
        const auto* named = cursiv::ast_cast<ast::NamedType>(set->base);
        REQUIRE(named);
        CHECK(named->name == (id == "qualified-index" ? "M.Color" : "Color"));
      }
    } else if (id == "enum-array-index" || id == "composed-array") {
      const auto* array = cursiv::ast_cast<ast::ArrayType>(type);
      const auto* enumeration =
          array && !array->indices.empty()
              ? cursiv::ast_cast<ast::EnumType>(array->indices[0])
              : nullptr;
      REQUIRE(array);
      REQUIRE(array->indices.size() == (id == "composed-array" ? 2u : 1u));
      REQUIRE(enumeration);
      REQUIRE(enumeration->names.size() == 2);
      CHECK(enumeration->names[0] == "left");
      CHECK(enumeration->names[1] == "right");
      if (id == "composed-array") {
        const auto* set = cursiv::ast_cast<ast::SetType>(array->element);
        const auto* named =
            set ? cursiv::ast_cast<ast::NamedType>(set->base) : nullptr;
        REQUIRE(cursiv::ast_cast<ast::SubrangeType>(array->indices[1]));
        REQUIRE(named);
        CHECK(named->name == "Color");
      }
    } else if (id == "pointer-record") {
      const auto* record = cursiv::ast_cast<ast::RecordType>(type);
      const auto* pointer =
          record && record->fields.size() == 1
              ? cursiv::ast_cast<ast::PointerType>(record->fields[0]->type)
              : nullptr;
      REQUIRE(pointer);
      CHECK(pointer->collection == "list");
      REQUIRE(record->fields[0]->names.size() == 1);
      CHECK(record->fields[0]->names[0] == "next");
    } else {
      const auto* pointer = cursiv::ast_cast<ast::PointerType>(type);
      REQUIRE(pointer);
      CHECK(pointer->collection == "list");
      REQUIRE(id != "result-type" ||
              (subprogram && subprogram->isFunction &&
               subprogram->body.size() == 1 &&
               cursiv::ast_cast<ast::ResultStmt>(subprogram->body[0])));
    }
  }
}
}  // namespace turing_three_types
