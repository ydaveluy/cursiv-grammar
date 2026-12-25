#include <string_view>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "upnp/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto lang = cursiv::createLanguage<upnp::UpnpCoreServices,
                                           upnp::UpnpSharedCoreServices,
                                           upnp::install_core_module>();

  for (const auto& c : cases) {
    std::string_view text = c.source;
    auto r = cursiv::test::expectCleanParse(*lang.language.parser, text);

    CHECK(r.cst().text() == text);
    auto* d = cursiv::ast_cast<upnp::ast::SearchCrit>(r.value);
    CHECK(d);
    if (!d) continue;
    if (c.expected)
      CHECK(audit::view(*d) == cursiv::JsonValue::parse(c.expected));
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      if (auto* x = cursiv::ast_cast<upnp::ast::Comparison>(&n))
        CHECK(x->raw.size() >= 2 && text.find(x->raw) != text.npos);
      lang.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *d);
    CHECK(owned && seen.size() == r.nodes().size());
    auto v = cursiv::test::validationHelper(lang.language, std::string(text));
    const bool nul = std::string_view(c.name) == "escaped-zero";
    CHECK(nul ? v.diagnostics.size() == 1 : v.diagnostics.empty());
    if (nul && v.diagnostics.size() == 1) {
      const auto& x = v.diagnostics[0];
      CHECK(x.code && x.code->isString() &&
            x.code->string() == "upnp.value-nul" &&
            x.range.begin < x.range.end && x.range.end <= text.size());
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("upnp_native_values_test");
}
