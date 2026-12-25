// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "guido/CoreServices.hpp"
#include "guido/ast.hpp"
#include "native_cases.hpp"
#include "score_shape_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<guido::GuidoCoreServices,
                                               guido::GuidoSharedCoreServices,
                                               guido::install_core_module>();

  {
    const std::string source =
        R"GMN([s1:3\:5:*1/4.. {s2:7:,s6:0:} \title<"a\:b">])GMN";
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = parsed.valueAs<guido::ast::Prog>();
    const auto* sequence =
        root && root->sequences.size() == 1 ? root->sequences[0] : nullptr;
    const auto* tab =
        sequence && sequence->items.size() == 3
            ? cursiv::ast_cast<guido::ast::Tablature>(sequence->items[0])
            : nullptr;
    const auto* tag =
        sequence && sequence->items.size() == 3
            ? cursiv::ast_cast<guido::ast::Tag>(sequence->items[2])
            : nullptr;

    REQUIRE(tab);
    CHECK(tab->string == "s1");
    CHECK(tab->frets == "3:5");
    CHECK(tab->dots == "..");
    REQUIRE(tab->duration);
    REQUIRE(tab->duration->numerator);
    CHECK(tab->duration->numerator->value == "1");
    REQUIRE(tag);
    REQUIRE(tag->parameters.size() == 1);
    CHECK(tag->parameters[0]->text == "a:b");
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  REQUIRE(!cursiv::test::validationHelper(language.language, "[s1:0:....]")
               .diagnostics.empty());

  for (const auto source :
       {R"GMN([\title<"a\"b">])GMN", R"GMN([\title<'a\'b'>])GMN"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source : {R"GMN([\title<"unfinished\">])GMN",
                            R"GMN([\title<'unfinished\'>])GMN"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  native_regressions::run(language);
  score_shape_cases::run(language);

  int total = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".gmn")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();
      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      if (path.filename() == "juxtaposed.gmn") {
        const auto result =
            language.language.parser->parse(text, cursiv::kNoCancel);
        CHECK(!result.accepted || result.cst().recovered() ||
              !result.diagnostics.empty());
        continue;
      }

      const auto result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.string());
      CHECK(result.value &&
            result.value->type == &cursiv::kAstTypeTag<guido::ast::Prog>);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("guido_grammar_test");
}
