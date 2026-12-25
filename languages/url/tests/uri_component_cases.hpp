#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"

inline void uri_component_cases(const auto& language) {
  struct Case {
    const char* source;
    const char* code;
  };
  static constexpr Case cases[] = {
      {"http://host/a:@!$&'()*+,;=-._~/%00%ff", ""},
      {"../a:b/c", ""},
      {"scheme:a:b", ""},
      {"http://host/?q=:/?@!$'()*+,;=&other=%26%3d%00", ""},
      {"http://host/?&&a=&=v&&", ""},
      {"http://host/#:/?@!$&'()*+,;=%00", ""},
      {"http://host/%C3%A9?q=%CE%B1#%F0%9F%98%80", ""},
      {"?a=b=c/d?e", ""},
      {"#", ""},
      {"http://host/a b", "url.path"},
      {"http://host/a\\b", "url.path"},
      {"http://host/a[b]", "url.path"},
      {"http://host/a^b", "url.path"},
      {"http://host/a%", "url.path"},
      {"http://host/%A", "url.path"},
      {"http://host/%GG", "url.path"},
      {"http://host/a\tb", "url.path"},
      {"http://host/a\177b", "url.path"},
      {"http://host/é", "url.path"},
      {"http://host/?a b=v", "url.query"},
      {"http://host/?a=v w", "url.query"},
      {"http://host/?a=bad%", "url.query"},
      {"http://host/?bad%Q1=v", "url.query"},
      {"http://host/?a=[v]", "url.query"},
      {"http://host/?a=é", "url.query"},
      {"http://host/#a b", "url.fragment"},
      {"http://host/#bad%", "url.fragment"},
      {"http://host/#%Q0", "url.fragment"},
      {"http://host/#a[b]", "url.fragment"},
      {"http://host/#a\\b", "url.fragment"},
      {"http://host/#é", "url.fragment"},
  };
  for (const auto& c : cases) {
    const std::string source(c.source);
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    CHECK(parsed.cst().text() == source);
    auto checked = cursiv::test::validationHelper(language.language, source);
    if (*c.code == 0) {
      CHECK(checked.diagnostics.empty());
    } else {
      CHECK(checked.diagnostics.size() == 1);
      if (checked.diagnostics.size() == 1) {
        const auto& diagnostic = checked.diagnostics[0];
        CHECK(diagnostic.code && diagnostic.code->isString() &&
              diagnostic.code->string() == c.code);
        CHECK(diagnostic.severity == cursiv::DiagnosticSeverity::Error);
        CHECK(diagnostic.range.begin < diagnostic.range.end);
        CHECK(diagnostic.range.end <= source.size());
      }
    }
    checked.dispose();
  }
}
