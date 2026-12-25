#pragma once

#include <string_view>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"

namespace native_regressions {
inline void run() {
  auto language =
      cursiv::createLanguage<itn::ItnCoreServices, itn::ItnSharedCoreServices,
                             itn::install_core_module>();

  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "\"Itinéraire\"\n~metadata\n\ufeff+1|-2||4|\r\n3|4|  café, λ b  |2|\n");
  const auto* route = cursiv::ast_cast<itn::ast::Itinerary>(result.value);

  CHECK(route && route->names.size() == 1 &&
        route->names[0] == "\"Itinéraire\"" && route->lines.size() == 2);
  if (route && route->lines.size() == 2) {
    CHECK(route->lines[0]->longitude == 1 && route->lines[0]->latitude == -2 &&
          route->lines[0]->descr.empty() && route->lines[0]->flag == "4");
    CHECK(route->lines[1]->descr == "  café, λ b  " &&
          route->lines[1]->flag == "2");
  }
  for (std::string_view invalid :
       {"1|2|a|0|3|4|b|2|", "1|2|a|0", "1|2|a|b|0|"}) {
    const auto parsed =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  const auto rawFlag =
      language.language.parser->parse("1|2|a|00|", cursiv::kNoCancel);
  const auto* flagged = cursiv::ast_cast<itn::ast::Itinerary>(rawFlag.value);
  CHECK(flagged && flagged->lines.size() == 1 &&
        flagged->lines[0]->flag == "00");
  for (const auto* text : {"1|2|a|00|", "1|2|a|1|", "1|2|a|3|", "1|2|a|7|"}) {
    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    CHECK(validation.diagnostics.empty());
  }
  for (const auto& [text, code] :
       {std::pair{"1|2|a|8|", "itn.flag"},
        std::pair{"1|2|a|99999999999999999999999999|", "itn.flag"},
        std::pair{"18000001|2|a|0|", "itn.longitude"},
        std::pair{"1|-9000001|a|0|", "itn.latitude"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    bool found = false;
    for (const auto& diagnostic : validation.diagnostics) {
      if (diagnostic.code && diagnostic.code->isString() &&
          diagnostic.code->string() == code)
        found = true;
    }
    CHECK(found);
  }
}
}  // namespace native_regressions
