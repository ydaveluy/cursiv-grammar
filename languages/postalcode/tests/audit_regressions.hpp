#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "postalcode/ast.hpp"

inline void postalcode_regressions(const cursiv::CoreServices& language) {
  const auto check = [&](std::string_view source, bool valid) {
    cursiv::Document document(cursiv::TextDocument::create(
        "memory:postalcode", "postalcode", 0, std::string(source)));
    document.language = &language;
    document.parseResult =
        cursiv::test::expectCleanParse(*language.parser, source, source);
    const auto& result = document.parseResult;
    const auto* code = result.valueAs<postalcode::ast::PostalCode>();
    REQUIRE(code);
    CHECK(code->forwardSortationArea == source.substr(0, 3));
    CHECK(code->localDeliveryUnit == source.substr(source.size() - 3));
    CHECK(!code->parent);
    CHECK(result.nodes().size() == 1);
    CHECK(result.cst().text() == source);
    const auto diagnostics = language.documentValidator->validateDocument(
        document, cursiv::kNoCancel);
    CHECK(diagnostics.empty() == valid);
  };
  for (const std::string_view source :
       {"k1a0b1", "k1a-0b1", "K1A\t0B1", "K1A\v0B1", "K1A\f0B1",
        "K1A\xC2\xA0"
        "0B1",
        "K1A\xEF\xBB\xBF"
        "0B1",
        "K1A\xE2\x80\xA8"
        "0B1",
        "K1A\xE2\x80\xA9"
        "0B1"})
    check(source, true);
  for (const std::string_view source :
       {"d1a0b1", "w1a0b1", "Z1A0B1", "K1D0B1", "K1A0d1"})
    check(source, false);
  cursiv::Document partial(cursiv::TextDocument::create(
      "memory:partial-postalcode", "postalcode", 0, "K1A"));
  partial.language = &language;
  partial.parseResult = language.parser->parse("K1A", cursiv::kNoCancel);
  const auto diagnostics =
      language.documentValidator->validateDocument(partial, cursiv::kNoCancel);
  CHECK(!diagnostics.empty());
}
