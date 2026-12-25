#pragma once
#include <string>
#include <utility>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "hexpat/CoreServices.hpp"
#include "hexpat/ast.hpp"

namespace hexpat_native_followup {
inline void run(const hexpat::HexpatCoreServices& services) {
  const std::string source = R"hexpat(
namespace Audit::Inner {
  using Forward<T>;
  using Alias<T, auto N> = T [[sealed]];
  using Ref = ref be u24;
  u48 placed @ (4 + 8) in (1 + 2);
  str name = typenameof(char16);
  u96 count = 1'000u;
  double scale = 12f;
  str escaped = "\u0041\U0001F600\xFF";
  fn defaults(u32, ref be u24 value = 3, auto ...rest) {
    u8 data[4];
    return value;
  };
}
)hexpat";
  const auto result = cursiv::test::expectCleanParse(*services.parser, source);
  const auto* document = result.valueAs<hexpat::ast::Document>();
  CHECK(document && document->items.size() == 1);
  const auto* space =
      document && document->items.size() == 1
          ? cursiv::ast_cast<hexpat::ast::Namespace>(document->items[0])
          : nullptr;
  CHECK(space && space->name == "Audit::Inner");
  bool forward = false, alias = false, ref = false, placement = false;
  bool typenameofPrimitive = false, array = false, parameters = false,
       integer = false, floating = false;
  for (const auto* node : result.nodes()) {
    if (const auto* use = cursiv::ast_cast<hexpat::ast::UsingAlias>(node)) {
      forward |=
          use->name == "Forward" && use->typeParams.size() == 1 && !use->type;
      alias |= use->name == "Alias" && use->typeParams.size() == 2 &&
               use->typeParams[1]->isAuto && use->type &&
               use->type->name == "T" && use->attr;
      ref |= use->name == "Ref" && use->type && use->isRef &&
             use->endian == "be" && use->type->name == "u24";
    }
    if (const auto* at = cursiv::ast_cast<hexpat::ast::At>(node))
      placement |= cursiv::ast_cast<hexpat::ast::BinaryExpr>(at->expr) &&
                   cursiv::ast_cast<hexpat::ast::BinaryExpr>(at->section);
    if (const auto* type = cursiv::ast_cast<hexpat::ast::TypenameofExpr>(node))
      typenameofPrimitive |= type->primType == "char16" && !type->operand;
    if (const auto* value = cursiv::ast_cast<hexpat::ast::IntLit>(node))
      integer |= value->text == "1'000u";
    if (const auto* value = cursiv::ast_cast<hexpat::ast::FloatLit>(node))
      floating |= value->text == "12f";
    if (const auto* local = cursiv::ast_cast<hexpat::ast::VarDeclarator>(node))
      array |= local->name == "data" && local->isArray && local->size;
    if (const auto* fn = cursiv::ast_cast<hexpat::ast::Fn>(node))
      parameters |= fn->params.size() == 3 && fn->params[0]->name.empty() &&
                    fn->params[1]->isRef && fn->params[1]->endian == "be" &&
                    fn->params[1]->defaultValue && fn->params[2]->isPack &&
                    fn->params[2]->name == "rest";
  }
  CHECK(forward && alias && ref && placement && typenameofPrimitive && array &&
        parameters && integer && floating);
  for (const auto& [text, code] :
       {std::pair{"fn f(u32 x = 1, u32 y) {};", "hexpat.default-order"},
        std::pair{"fn f(auto ...rest, u32 x) {};", "hexpat.parameter-pack"},
        std::pair{"fn f(u32 ...rest) {};", "hexpat.parameter-pack"},
        std::pair{"str s = \"\\uD800\";", "hexpat.literal"},
        std::pair{"char c = '\\u00E9';", "hexpat.literal"}}) {
    cursiv::Document checked(
        cursiv::TextDocument::create("memory:hexpat", "hexpat", 0, text));
    checked.language = &services;
    checked.parseResult = services.parser->parse(text, cursiv::kNoCancel);
    const auto diagnostics = services.documentValidator->validateDocument(
        checked, cursiv::kNoCancel);
    CHECK(checked.parseResult.accepted &&
          !checked.parseResult.cst().recovered() &&
          checked.parseResult.diagnostics.empty());
    CHECK(diagnostics.size() == 1 && diagnostics[0].code &&
          diagnostics[0].code->isString() &&
          diagnostics[0].code->string() == code);
  }
  for (const char* text :
       {"str s = \"\\q\";", "str s = \"a\nb\";", "char c = '\\xG0';"}) {
    const auto invalid = services.parser->parse(text, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
}
}  // namespace hexpat_native_followup
