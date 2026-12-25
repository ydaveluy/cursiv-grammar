#pragma once

#include <algorithm>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "doiurl/ast.hpp"

inline void doiurl_regressions(const cursiv::CoreServices& services) {
  struct Case {
    std::string_view source;
    std::vector<std::string_view> suffix;
    std::optional<std::string_view> query;
    std::optional<std::string_view> fragment;
  };

  for (const Case& c : std::vector<Case>{
           {"doi:10.1000/a", {"a"}, {}, {}},
           {"doi:10.1000/a?", {"a"}, "", {}},
           {"doi:10.1000/a#", {"a"}, {}, ""},
           {"doi:10.1000/a?#", {"a"}, "", ""},
           {"doi:10.1000//a/", {"", "a", ""}, {}, {}},
           {"doi:10.1000/", {""}, {}, {}},
           {"DOI:10.1000/a/%2f?x/y?z#%2f/", {"a", "%2f"}, "x/y?z", "%2f/"}}) {
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, c.source, c.source);
    const auto* uri = cursiv::ast_cast<doiurl::ast::DoiUri>(result.value);
    CHECK(uri && uri->prefix == "10.1000" &&
          std::equal(uri->suffix.begin(), uri->suffix.end(), c.suffix.begin(),
                     c.suffix.end()) &&
          uri->query == c.query && uri->fragment == c.fragment &&
          !uri->parent && result.nodes().size() == 1 &&
          result.cst().text() == c.source);
  }
  for (const auto text : {"doi :10.1000/a", "doi:10.1000 /a",
                          "doi:10.1000/a /b", "doi:10.1000/a? x"}) {
    const auto result = services.parser->parse(text, cursiv::kNoCancel);
    CHECK((!result.accepted || result.cst().recovered() ||
           !result.diagnostics.empty()));
  }
  for (const auto text :
       {"doi:10.1000/a?\n", "doi:10.1000/a#\r\n", "doi:10.1000/a?#\n"}) {
    cursiv::test::expectCleanParse(*services.parser, text, text);
  }
  for (const auto& [text, code] : {std::pair{"doi:/a", "doi.prefix"},
                                   std::pair{"doi:10.1000/", "doi.suffix"}}) {
    const auto validation = cursiv::test::validationHelper(services, text);
    CHECK(validation.diagnostics.size() == 1 &&
          validation.diagnostics[0].code &&
          validation.diagnostics[0].code->isString() &&
          validation.diagnostics[0].code->string() == code);
  }
}
