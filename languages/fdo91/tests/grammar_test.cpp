// The smoke test of the language: build the container the way a workspace
// does, then read every document under example/ and check its tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "fdo91/CoreServices.hpp"
#include "fdo91/ast.hpp"
#include "native_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<fdo91::Fdo91CoreServices,
                                               fdo91::Fdo91SharedCoreServices,
                                               fdo91::install_core_module>();

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "atom$de_set_data_type 1");
    const auto* doc = parsed.valueAs<fdo91::ast::Doc>();
    const auto* atom = doc && doc->atoms.size() == 1 ? doc->atoms[0] : nullptr;
    const auto* value = atom && atom->args.size() == 1
                            ? std::get_if<fdo91::ast::Number*>(&atom->args[0])
                            : nullptr;

    REQUIRE(atom);
    CHECK(atom->command == "de_set_data_type");
    REQUIRE(atom->atomPrefix);
    REQUIRE(!atom->bracketed);
    REQUIRE(value);
    REQUIRE(*value);
    CHECK((*value)->text == "1");
  }

  native_regressions::run(language.language, *language.shared);

  int count = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const std::filesystem::path& path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<fdo91::ast::Doc>();
    REQUIRE(root != nullptr);

    ++count;
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("fdo91_grammar_test");
}
