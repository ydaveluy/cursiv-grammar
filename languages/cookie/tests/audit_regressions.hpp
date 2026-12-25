#include "cookie/CoreServices.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#pragma once
#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "cookie/Value.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"

namespace audit_regressions {
inline void run(const cookie::CookieCoreServices& services) {
  struct Case {
    const char* source;
    std::vector<std::pair<std::string, std::optional<std::string>>> pairs;
  };
  const std::array cases = {
      Case{"a=b; c=d", {{"a", "b"}, {"c", "d"}}},
      Case{"a=\"b\"; c=d;", {{"a", "b"}, {"c", "d"}}},
      Case{"a+b=one+two; Path=/x+y; Secure",
           {{"a+b", "one+two"}, {"Path", "/x+y"}, {"Secure", std::nullopt}}},
      Case{"id=; HttpOnly", {{"id", ""}, {"HttpOnly", std::nullopt}}},
      Case{"id=\"hello; world\"; SameSite=Lax",
           {{"id", "hello; world"}, {"SameSite", "Lax"}}},
      Case{"id=\"say\\\"hello\"; Path=/",
           {{"id", "say\"hello"}, {"Path", "/"}}},
      Case{"id=\"a\\141b\"; Expires=Wed, 09 Jun 2027 10:18:14 GMT",
           {{"id", "aab"}, {"Expires", "Wed, 09 Jun 2027 10:18:14 GMT"}}},
      Case{"a!#$%&'`|~:=v[]{}?@/+=", {{"a!#$%&'`|~:", "v[]{}?@/+="}}},
      Case{"id=abc; Partitioned",
           {{"id", "abc"}, {"Partitioned", std::nullopt}}},
      Case{"Path=/", {{"Path", "/"}}},
      Case{"Secure=token; HttpOnly",
           {{"Secure", "token"}, {"HttpOnly", std::nullopt}}},
      Case{"SameSite=Lax; Domain=example.com",
           {{"SameSite", "Lax"}, {"Domain", "example.com"}}},
  };
  for (const auto& test : cases) {
    const std::string source(test.source);
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, source);
    const auto* doc = result.valueAs<cookie::ast::Document>();

    REQUIRE(doc);
    REQUIRE(doc->pairs.size() == test.pairs.size());
    CHECK(cursiv::test::validationHelper(services, source).diagnostics.empty());
    for (std::size_t i = 0; i < test.pairs.size(); ++i) {
      const auto* pair = doc->pairs[i];
      CHECK(pair->name == test.pairs[i].first);
      CHECK(cookie::decoded_value(*pair) == test.pairs[i].second);
      CHECK(pair->parent == doc);
    }
  }
  for (const char* source :
       {"a=\"b\"c=d", "a=\"b\" c=d", "id=x; Secure HttpOnly"}) {
    const auto parsed = services.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const auto& test :
       std::array{std::pair{"na/me=1", "cookie.name"},
                  std::pair{"id=x; Path", "cookie.value"},
                  std::pair{"Secure", "cookie.attribute"},
                  std::pair{R"(id="a\012b")", "cookie.control"}}) {
    const std::string source(test.first);
    cursiv::test::expectCleanParse(*services.parser, source, source);

    const auto validation = cursiv::test::validationHelper(services, source);
    bool found = false;
    for (const auto& d : validation.diagnostics)
      found |= d.code && d.code->isString() && d.code->string() == test.second;
    CHECK(found);
  }
}
}  // namespace audit_regressions
