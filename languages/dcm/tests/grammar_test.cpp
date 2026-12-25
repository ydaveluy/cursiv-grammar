// The grammar end to end: every `.dcm` document under `tests/` and
// `example/` parses clean and builds a Document at the root.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "dcm/CoreServices.hpp"
#include "dcm/ast.hpp"

namespace {

namespace fs = std::filesystem;

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<dcm::DcmCoreServices, dcm::DcmSharedCoreServices,
                             dcm::install_core_module>();

  int count = 0;
  for (const char* dir : {CURSIV_TEST_DIR, CURSIV_EXAMPLE_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".dcm")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<dcm::ast::Document>();
      CHECK(root != nullptr);
    }
  }

  // Native DCM 2.x matrix syntax and numeric spellings. A dot is a comment
  // marker only at the beginning of a line, never inside a WERT line.
  {
    const std::string source =
        "* initial comment\nKONSERVIERUNG_FORMAT\t 2.0\n"
        "FESTWERTEBLOCK matrix 03 @ +2\n"
        "WERT .5 +1 012\n. comment between rows\n"
        "WERT -2 1e20 123456789012345678901234567890\nEND";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = cursiv::ast_cast<dcm::ast::Document>(result.value);
    const auto* block =
        doc && doc->items.size() == 1
            ? cursiv::ast_cast<dcm::ast::Kennwerteblock>(doc->items[0])
            : nullptr;
    CHECK(block && block->count == 3 && block->countY && *block->countY == 2 &&
          block->blocks.size() == 2 && block->blocks[0]->numbers.size() == 3 &&
          block->blocks[0]->numbers[0] == .5 &&
          block->blocks[0]->numbers[1] == 1 &&
          block->blocks[0]->numbers[2] == 12 &&
          block->blocks[1]->numbers.size() == 3 &&
          block->blocks[1]->numbers[2] > 1e29);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "KONSERVIERUNG_FORMAT 2.0\n"
        "FESTKENNLINIE curve 2\nWERT 1 2\nEND\n"
        "GRUPPENKENNFELD map 2 2\n*SSTX external_distribution\n"
        "WERT 1 2\nWERT 3 4\nEND\n! final comment");
    const auto* doc = cursiv::ast_cast<dcm::ast::Document>(result.value);
    const auto* curve =
        doc && doc->items.size() == 2
            ? cursiv::ast_cast<dcm::ast::Kennlinie>(doc->items[0])
            : nullptr;
    const auto* map = doc && doc->items.size() == 2
                          ? cursiv::ast_cast<dcm::ast::Kennfeld>(doc->items[1])
                          : nullptr;
    CHECK(curve && map && curve->kind == dcm::ast::CurveKind::Fixed &&
          curve->supportX.empty() && map->kind == dcm::ast::CurveKind::Group &&
          map->rows.size() == 1 && !map->rows[0]->y &&
          map->rows[0]->rows.size() == 2);
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("dcm_grammar_test");
}
