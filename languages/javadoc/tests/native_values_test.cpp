#include <algorithm>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "javadoc/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto lang = cursiv::createLanguage<javadoc::JavadocCoreServices,
                                           javadoc::JavadocSharedCoreServices,
                                           javadoc::install_core_module>();

  for (const auto& c : cases) {
    const std::string_view source = c.source;
    auto parsed = lang.language.parser->parse(source, cursiv::kNoCancel);
    CHECK((parsed.accepted && !parsed.cst().recovered()) == c.clean);
    CHECK(parsed.cst().text() == source);
    auto* doc = cursiv::ast_cast<javadoc::ast::Documentation>(parsed.value);
    CHECK(doc);
    if (!doc) continue;
    if (c.expected)
      CHECK(audit::view(*doc) == cursiv::JsonValue::parse(c.expected));
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = true;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      if (const auto* tag = cursiv::ast_cast<javadoc::ast::InlineTag>(&node)) {
        const auto raw = javadoc::raw_inline_content(*tag);
        const auto span = parsed.cst().text(tag->cstNodeId);
        const auto projected = std::string(tag->open) + std::string(tag->name) +
                               raw + std::string(tag->close);

        CHECK(source.find(raw) != source.npos && span == projected);
        if (c.clean) CHECK(tag->open == "{@" && tag->close == "}");
        if (std::string_view(c.name) == "unclosed-inline") {
          CHECK(tag->open == "{@" && tag->close.empty() &&
                parsed.cst().recovered());
        }
      }
      lang.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     parsed.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *doc);
    CHECK(owned && seen.size() == parsed.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(lang.language, std::string(source));
    std::vector<std::string> codes;
    for (const auto& d : validation.diagnostics) {
      // A check of the language states its code; a parse diagnostic carries
      // it in `data`.
      const std::string_view code = d.code && d.code->isString()
                                        ? std::string_view(d.code->string())
                                        : cursiv::dataCode(d);
      CHECK(!code.empty() && d.range.begin <= d.range.end &&
            d.range.end <= source.size());
      if (!code.empty()) codes.emplace_back(code);
    }
    std::sort(codes.begin(), codes.end());
    std::string actual;
    for (const auto& code : codes) {
      if (!actual.empty()) actual += ',';
      actual += code;
    }
    CHECK(actual == c.errors);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("javadoc_native_values_test");
}
