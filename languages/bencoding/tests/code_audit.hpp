#pragma once
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"

inline void check_native_audit(const auto& services) {
  struct Case {
    const char* text;
    const char* code;
    unsigned count;
  };
  const Case cases[] = {
      {"", "bencoding.document-value", 1},
      {"i1ei2e", "bencoding.document-value", 1},
      {"d0:i0e0:i1ee", "bencoding.duplicate-key", 2},
      {"01:a", "bencoding.string-length", 1},
      {"00:", "bencoding.string-length", 1},
      {"i01e", "bencoding.integer-format", 1},
      {"i-01e", "bencoding.integer-format", 1},
      {"i-0e", "bencoding.integer-format", 1},
  };

  for (const auto& c : cases) {
    cursiv::test::expectCleanParse(*services.parser, c.text, c.code);
    const auto validated = cursiv::test::validationHelper(services, c.text);
    CHECK(validated.diagnostics.size() == c.count);
    for (const auto& d : validated.diagnostics) CHECK(d.code == c.code);
  }
  const auto length = cursiv::test::validationHelper(services, "01:a");
  REQUIRE(length.diagnostics.size() == 1);
  CHECK(length.diagnostics[0].range.begin == 0);
  CHECK(length.diagnostics[0].range.end == 2);
  const auto sorted = cursiv::test::validationHelper(services, "d0:i0e1:ai1ee");
  CHECK(sorted.diagnostics.empty());
  const auto mixed = cursiv::test::validationHelper(
      services, "d1:bi1e1:ai2e1:bi3e1:bi4ee");
  unsigned duplicates = 0, inversions = 0;
  for (const auto& d : mixed.diagnostics) {
    duplicates += d.code == "bencoding.duplicate-key";
    inversions += d.code == "bencoding.key-order";
  }
  CHECK(duplicates == 3 && inversions == 1);
}
