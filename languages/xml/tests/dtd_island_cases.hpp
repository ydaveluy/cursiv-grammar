#pragma once
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "xml/ast.hpp"
namespace xml_dtd_islands {
inline void run(const cursiv::Parser& parser) {
  struct Case {
    const char* id;
    const char* source;
    bool valid;
  };
  const Case cases[] = {
      {"comment", "<!DOCTYPE a [<!-- plain -->]><a/>", true},
      {"comment-delimiters", "<!DOCTYPE a [<!-- ] > ' \"> ?> -->]><a/>", true},
      {"pi-delimiters", "<!DOCTYPE a [<?p ] > ' \"> ?>]><a/>", true},
      {"pi-no-data", "<!DOCTYPE a [<?p?>]><a/>", true},
      {"pi-prefix-not-reserved", "<!DOCTYPE a [<?xml-stylesheet?>]><a/>", true},
      {"quoted-islands",
       "<!DOCTYPE a [<!ENTITY x '<?xml?> <!-- a--b -->'>]><a/>", true},
      {"mixed-declarations",
       "<!DOCTYPE a [<!-- ok --><?p ] ?><!ELEMENT a EMPTY>]><a/>", true},
      {"comment-double-hyphen", "<!DOCTYPE a [<!--a--b-->]><a/>", false},
      {"comment-ending-hyphen", "<!DOCTYPE a [<!--a--->]><a/>", false},
      {"comment-unclosed", "<!DOCTYPE a [<!--a ]><a/>", false},
      {"pi-xml-reserved", "<!DOCTYPE a [<?xml?>]><a/>", false},
      {"pi-XML-reserved", "<!DOCTYPE a [<?XmL?>]><a/>", false},
      {"pi-empty", "<!DOCTYPE a [<?\?>]><a/>", false},
      {"pi-leading-space", "<!DOCTYPE a [<? p?>]><a/>", false},
      {"pi-bad-name", "<!DOCTYPE a [<?1?>]><a/>", false},
      {"pi-unclosed", "<!DOCTYPE a [<?p ]><a/>", false},
  };
  for (const auto& test : cases) {
    const auto result = parser.parse(test.source, cursiv::kNoCancel);
    const bool clean = result.accepted && !result.cst().recovered() &&
                       result.diagnostics.empty();
    CHECK(clean == test.valid);
    if (!test.valid) continue;
    const auto* document = cursiv::ast_cast<xml::ast::Document>(result.value);
    const std::string_view source(test.source);
    const auto rootAt = source.rfind("<a/>");
    REQUIRE(document);
    REQUIRE(document->doctypes.size() == 1);
    CHECK(document->doctypes[0] == source.substr(0, rootAt));
    REQUIRE(document->root);
    CHECK(document->root->name == "a");
    CHECK(document->root->children.empty());
    CHECK(document->root->parent == document);
    CHECK(
        result.cst().contains(document->cstNodeId, document->root->cstNodeId));
  }
}
}  // namespace xml_dtd_islands
