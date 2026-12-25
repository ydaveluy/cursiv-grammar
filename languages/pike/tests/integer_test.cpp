#include "pike/Integer.hpp"

#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "integer_cases.hpp"
#include "pike/CoreServices.hpp"
#include "pike/generated/Pike/Module.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<pike::PikeCoreServices,
                                               pike::PikeSharedCoreServices,
                                               pike::install_core_module>();
  const auto factory = pike::generated::Pike::createParser();
  for (const auto& c : cases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/numbers/" + c.file);
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    bool owned = true;
    const pike::ast::NumberLit* literal = nullptr;
    std::unordered_set<const cursiv::AstNode*> seen;

    CHECK(r.cst().text() == source);
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      if (auto* p = cursiv::ast_cast<pike::ast::NumberLit>(&n)) {
        if (literal) owned = false;
        literal = p;
      }
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *r.value);
    REQUIRE(owned);
    REQUIRE(seen.size() == r.nodes().size());
    REQUIRE(literal);
    CHECK(literal->value == c.raw);
    const auto value = pike::integer_value(literal->value);
    CHECK((value ? *value : std::string{}) == c.decimal);
    const bool negative = source.find("= -") != source.npos;
    const auto* unary = cursiv::ast_cast<pike::ast::UnaryExpr>(literal->parent);
    REQUIRE(!negative ||
            (unary && unary->op == "-" && unary->operand == literal));
    const auto v = cursiv::test::validationHelper(language.language, source);
    if (std::string_view(c.code).empty()) {
      CHECK(v.diagnostics.empty());
    } else {
      REQUIRE(v.diagnostics.size() == 1);
      REQUIRE(v.diagnostics[0].code);
      CHECK(v.diagnostics[0].code->string() == c.code);
      CHECK(std::string_view(source).substr(
                v.diagnostics[0].range.begin,
                v.diagnostics[0].range.end - v.diagnostics[0].range.begin) ==
            c.raw);
    }
    const auto other = cursiv::test::expectCleanParse(*factory, source);

    CHECK(other.cst().text() == source);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("pike_integer_test");
}
