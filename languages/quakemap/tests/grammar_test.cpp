// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "quakemap/CoreServices.hpp"
#include "quakemap/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<quakemap::QuakemapCoreServices,
                             quakemap::QuakemapSharedCoreServices,
                             quakemap::install_core_module>();

  {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, R"map(
// Classic Quake1 MAP syntax; properties may follow brushes.
{
"classname" "worldspawn"
{
( 0 0 0 ) ( 0 1 0 ) ( 1 0 0 ) *water 0 0 0 .5 1.
( 0 0 0 )
( 0 1 0 )
( 1 0 0 ) +0light 0 0 0 1e0 1
( 0 0 0 ) ( 0 1 0 ) ( 1 0 0 ) a 0 0 0 1 1
( 0 0 0 ) ( 0 1 0 ) ( 1 0 0 ) textures/stone_1 0 0 0 1 1
( "0" 0 0 ) ( 0 1 0 ) ( 1 0 0 ) 0 0 0 0 "1" 1
}
"path" "C:\maps\a.map"
}
)map");
    const auto* map = result.valueAs<quakemap::ast::Map>();

    REQUIRE(map);
    REQUIRE(map->entities.size() == 1);
    const auto* entity = map->entities[0];
    REQUIRE(entity->keyvalues.size() == 2);
    REQUIRE(entity->brushes.size() == 1);
    CHECK(entity->keyvalues[1]->value == R"(C:\maps\a.map)");
    const auto& lines = entity->brushes[0]->lines;
    REQUIRE(lines.size() == 5);
    CHECK(lines[0]->texture == "*water");
    CHECK(lines[1]->texture == "+0light");
    CHECK(lines[2]->texture == "a");
    CHECK(lines[3]->texture == "textures/stone_1");
    CHECK(lines[4]->texture == "0");
    REQUIRE(lines[0]->values.size() == 5);
    CHECK(lines[0]->values[3] == .5);
    CHECK(lines[0]->values[4] == 1);
    CHECK(lines[1]->values[3] == 1);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "{\n\"message\" \"the \"\"hidden\"\" room\"\n}\n");
    const auto* map = result.valueAs<quakemap::ast::Map>();

    REQUIRE(map);
    REQUIRE(map->entities.size() == 1);
    REQUIRE(map->entities[0]->keyvalues.size() == 2);
    CHECK(map->entities[0]->keyvalues[0]->value == "the ");
    CHECK(map->entities[0]->keyvalues[1]->key == "hidden");
    CHECK(map->entities[0]->keyvalues[1]->value == " room");
  }
  for (const auto* source :
       {"{\n{\n(0 0) (0 1 0) (1 0 0) a 0 0 0 1 1\n}\n}",
        "{\n{\n(0 0 0) (0 1 0) a 0 0 0 1 1\n}\n}",
        "{\n{\n(0 0 0) (0 1 0) (1 0 0) a 0 0 0 1\n}\n}",
        "{\n{\n(0 0 0) (0 1 0) (1 0 0) a 0 0 0 1\n1\n}\n}",
        "{\n{\n(0\n0 0) (0 1 0) (1 0 0) a 0 0 0 1 1\n}\n}"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  {
    constexpr char key[] = "{\n\"before\0after\" \"value\"\n}\n";
    constexpr char value[] = "{\n\"key\" \"before\0after\"\n}\n";
    for (const auto source : {std::string_view(key, sizeof(key) - 1),
                              std::string_view(value, sizeof(value) - 1)}) {
      const auto result =
          language.language.parser->parse(source, cursiv::kNoCancel);
      CHECK(!result.accepted || result.cst().recovered() ||
            !result.diagnostics.empty());
    }
  }

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".map")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<quakemap::ast::Map>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("quakemap_grammar_test");
}
