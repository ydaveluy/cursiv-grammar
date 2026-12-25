#pragma once

#include <initializer_list>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "graphemes/ast.hpp"
#include "graphemes/generated/Graphemes/Module.hpp"

namespace native_regressions {
inline void run() {
  using namespace std::literals;
  auto parser = graphemes::generated::Graphemes::createParser();

  const auto check = [&](std::string_view text,
                         std::initializer_list<std::string_view> expected) {
    const auto parsed = parser->parse(text, cursiv::kNoCancel);
    const auto* document =
        cursiv::ast_cast<graphemes::ast::Document>(parsed.value);
    bool same = parsed.accepted && !parsed.cst().recovered() &&
                parsed.diagnostics.empty() && document &&
                document->clusters.size() == expected.size();
    if (same) {
      std::size_t index = 0;
      for (const auto cluster : expected)
        same &= document->clusters[index++]->text == cluster;
    }
    CHECK(same);
  };
  check("", {});
  check("\r\ń", {"\r\n", "́"});
  check("\0a\ń"sv, {"\0"sv, "a", "\n", "́"});
  check("a‍b", {"a‍", "b"});
  check("©̀‍©", {"©̀‍©"});
  check("❤ः‍❤", {"❤ः‍", "❤"});
  check("क्‍क", {"क्‍क"});
  check("क्a", {"क्", "a"});
  check("؀؀", {"؀؀"});
  check("🇦🇧🇨🇩🇪", {"🇦🇧", "🇨🇩", "🇪"});
  check("ᄀᅠᆨ", {"ᄀᅠᆨ"});
}
}  // namespace native_regressions
