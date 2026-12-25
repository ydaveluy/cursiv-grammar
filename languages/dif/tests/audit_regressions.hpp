#pragma once

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "dif/CoreServices.hpp"
#include "dif/ast.hpp"

namespace audit_regressions {
inline void run() {
  namespace ast = dif::ast;
  const auto language =
      cursiv::createLanguage<dif::DifCoreServices, dif::DifSharedCoreServices,
                             dif::install_core_module>();

  const std::string header =
      "TABLE\n0,1\n\"sample\"\nTUPLES\n0,1\n\"\"\n"
      "LABEL\n1,2\n\"column\"\nVECTORS\n0,4\n\"\"\nDATA\n0,0\n\"\"\n";
  const auto document = [&](std::string_view records) {
    return header + "-1,0\nBOT\n" + std::string(records) + "-1,0\nEOD\n";
  };
  const std::string text = document(
      "0,-3.75e+8\nV\n0,1\nTRUE\n0,0\nFALSE\n1,0\n\"a\"\"b\nline two\"\n");
  const auto parsed =
      cursiv::test::expectCleanParse(*language.language.parser, text);
  const auto* root = cursiv::ast_cast<ast::Document>(parsed.value);

  CHECK(root && root->header && root->header->sections.size() == 5 &&
        root->header->sections[1]->topic == "TUPLES" &&
        root->header->sections[2]->topic == "LABEL" &&
        root->header->sections[2]->label == "column");
  CHECK(root && root->items.size() == 6 &&
        root->items[1]->id->second == "-3.75e+8" &&
        root->items[1]->value == "V" && !root->items[1]->quoted &&
        root->items[2]->value == "TRUE" && root->items[3]->value == "FALSE" &&
        root->items[4]->quoted && root->items[4]->value == "a\"b\nline two");
  CHECK(cursiv::test::validationHelper(language.language, text)
            .diagnostics.empty());
  const auto hugeText =
      document("0,999999999999999999999999999999999999999\nV\n");
  const auto huge =
      cursiv::test::expectCleanParse(*language.language.parser, hugeText);
  const auto* hugeRoot = cursiv::ast_cast<ast::Document>(huge.value);
  CHECK(hugeRoot && hugeRoot->items[1]->id->second ==
                        "999999999999999999999999999999999999999");

  struct Invalid {
    std::string text;
    std::string_view code;
    std::string_view span;
  };
  for (const auto& item :
       {Invalid{document("999999999999999999999999,0\nV\n"), "dif.type",
                "999999999999999999999999"},
        Invalid{document("2,0\nV\n"), "dif.type", "2"},
        Invalid{document("0,1\nUNKNOWN\n"), "dif.indicator", "UNKNOWN"},
        Invalid{document("1,0\nnot quoted\n"), "dif.string", "not quoted"},
        Invalid{document("-1,0\nWRONG\n"), "dif.command", "WRONG"},
        Invalid{std::string("TABLE\n0,2\n\"\"\nDATA\n0,0\n\"\"\n"),
                "dif.headerValue", "2"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, item.text,
                                   item.text);

    const auto validation =
        cursiv::test::validationHelper(language.language, item.text);
    bool found = false;
    for (const auto& diagnostic : validation.diagnostics) {
      if (diagnostic.code && diagnostic.code->isString() &&
          diagnostic.code->string() == item.code &&
          std::string_view(item.text).substr(
              diagnostic.range.begin,
              diagnostic.range.end - diagnostic.range.begin) == item.span)
        found = true;
    }
    CHECK(found);
  }
}
}  // namespace audit_regressions
