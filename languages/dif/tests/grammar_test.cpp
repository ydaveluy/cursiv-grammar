#include "audit_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, parse every example, and check each tree.

#include <cstddef>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "dif/CoreServices.hpp"
#include "dif/ast.hpp"

namespace {

struct Sample {
  const char* file;
  std::size_t items;
};

constexpr Sample kSamples[] = {
    {"/example1.dif", 10},
    {"/example2.dif", 10},
};

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<dif::DifCoreServices, dif::DifSharedCoreServices,
                             dif::install_core_module>();

  for (const Sample& sample : kSamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + sample.file;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<dif::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;
    REQUIRE(doc.header);
    REQUIRE(doc.header->sections.size() == 4);
    const std::string_view topics[]{"TABLE", "VECTORS", "TUPLES", "DATA"};
    for (std::size_t i = 0; i < 4; ++i) {
      REQUIRE(doc.header->sections[i]);
      CHECK(doc.header->sections[i]->topic == topics[i]);
    }
    CHECK(doc.items.size() == sample.items);
  }

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/stock_list.dif";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("dif_grammar_test");
}
