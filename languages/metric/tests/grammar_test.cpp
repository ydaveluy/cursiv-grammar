

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "metric/CoreServices.hpp"
#include "metric/ast.hpp"
// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <filesystem>
#include <string>

#include "audit_regressions.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

static void audit_regression() {
  const auto language = cursiv::createLanguage<metric::MetricCoreServices,
                                               metric::MetricSharedCoreServices,
                                               metric::install_core_module>();
  for (const auto* source : {"k m", "m s", "µ m", "da\nm"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, " km / s ");

    const auto* ratio = result.valueAs<metric::ast::BinaryUom>();
    const auto* unit =
        ratio ? cursiv::ast_cast<metric::ast::Measure>(ratio->left) : nullptr;
    REQUIRE(unit);
    CHECK(unit->prefix == metric::ast::Prefix::k);
    CHECK(unit->unit == metric::ast::Unit::m);
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, "s^-2");

    const auto* m = cursiv::ast_cast<metric::ast::PowerUom>(r.value);
    REQUIRE(m);
    CHECK(m->exponent == "-2");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "°C");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "Qg");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "yg");
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, "s^+2");

    const auto* measure = cursiv::ast_cast<metric::ast::PowerUom>(r.value);
    REQUIRE(measure);
    CHECK(measure->exponent == "+2");
  }
}

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language = cursiv::createLanguage<metric::MetricCoreServices,
                                               metric::MetricSharedCoreServices,
                                               metric::install_core_module>();

  metric_regressions(language.language);

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".metric")
        continue;
      const std::filesystem::path& file = entry.path();
      ++total;

      const std::string text = cursiv::test::readFile(file.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, file.filename().string());

      const cursiv::AstNode* const root = result.value;
      CHECK(root != nullptr &&
            root->type->derivesFrom(&cursiv::kAstTypeTag<metric::ast::Uom>));
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("metric_grammar_test");
}
