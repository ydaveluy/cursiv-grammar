#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "ply/CoreServices.hpp"
#include "ply/Data.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<ply::PlyCoreServices, ply::PlySharedCoreServices,
                             ply::install_core_module>();
  unsigned seen = 0;
  for (const char* path : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(path)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".ply")
        continue;

      const std::string source = cursiv::test::readFile(entry.path().string());
      const auto r = cursiv::test::expectCleanParse(
          *language.language.parser, source, entry.path().filename().string());
      const auto* d = r.valueAs<ply::ast::Document>();
      REQUIRE(d);

      const auto data = ply::read_data(*d);
      if (entry.path().filename() == "types.ply") {
        REQUIRE(!data);
        REQUIRE(data.elements.size() == 2);
        REQUIRE(data.elements[0].properties.size() == 11);
      } else
        REQUIRE(data);
      ++seen;
    }
  }

  CHECK(seen == 5);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ply_grammar_test");
}
