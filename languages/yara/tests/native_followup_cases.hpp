#pragma once

#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"

namespace yara_followup {
template <class Language>
void run(const Language& language) {
  const auto& parser = *language.language.parser;
  constexpr std::string_view invalid[] = {
      "rule true {condition:true}",
      "rule rule {condition:true}",
      "rule uint32be {condition:true}",
      "rule int8be {condition:true}",
      "rule r {meta:true=1 condition:true}",
      "rule r:and {condition:true}",
      "rule r {condition:for any all in (1,2):(all>0)}",
      "rule r {meta:s=\"",
      "include \"",
  };
  for (const auto source : invalid) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  constexpr std::string_view valid[] = {
      "rule include {condition:true}",
      "rule then {condition:true}",
      "rule true1 {condition:true}",
      "rule uint32be_x {condition:true}",
      "private private rule r {condition:true}",
      "global global rule r {condition:true}",
      "rule r {strings:$true=\"a\" condition:$true}",
  };
  for (const auto source : valid) {
    cursiv::test::expectCleanParse(parser, source, source);
  }
}
}  // namespace yara_followup
