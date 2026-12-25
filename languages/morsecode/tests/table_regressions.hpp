#pragma once

#include <algorithm>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "morsecode/ast.hpp"

inline void morse_table_regressions(const cursiv::CoreServices& services) {
  struct Case {
    std::string_view source;
    std::vector<std::uint8_t> decoded;
  };

  for (const Case& c :
       std::vector<Case>{{".-.-.- --..-- ..--.. .--.-.", {'.', ',', '?', '@'}},
                         {"-.--. -.--.- -..-. -...-", {'(', ')', '/', '='}},
                         {"..-- .-.- ---.", {0xDC, 0xC4, 0xD6}},
                         {"...-.- -...-.- ...-. .-... -.-.- .-.-..",
                          {'<', '>', '!', '&', '^', '~'}},
                         {". ........ ..-..", {'e', '\b', 0xC9}}}) {
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, c.source, c.source);
    const auto* message =
        cursiv::ast_cast<morsecode::ast::Message>(result.value);
    CHECK(message && !message->parent && result.nodes().size() == 1 &&
          result.cst().text() == c.source &&
          std::equal(message->letters.begin(), message->letters.end(),
                     c.decoded.begin(), c.decoded.end()));
  }
}
