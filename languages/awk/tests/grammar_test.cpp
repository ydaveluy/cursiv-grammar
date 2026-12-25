#include <filesystem>
#include <string>
#include <string_view>

#include "awk/CoreServices.hpp"
#include "awk/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace fs = std::filesystem;

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<awk::AwkCoreServices, awk::AwkSharedCoreServices,
                             awk::install_core_module>();

  int count = 0;
  const fs::path root = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  for (const fs::directory_entry& entry :
       fs::recursive_directory_iterator(root)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".awk")
      continue;
    ++count;

    const std::string text = cursiv::test::readFile(entry.path().string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const rootNode = result.valueAs<awk::ast::Program>();
    CHECK(rootNode != nullptr);
  }

  REQUIRE(count != 0);

  {
    const fs::path path = root / "count_words.awk";

    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& program = *static_cast<const awk::ast::Program*>(result.value);
    auto is = [](const cursiv::AstNode* node, auto tagOf) {
      return node != nullptr && node->type == tagOf;
    };
    CHECK(program.items.size() == 3);
    if (program.items.size() == 3) {
      const auto* begin = static_cast<const awk::ast::Rule*>(program.items[0]);
      const auto* main = static_cast<const awk::ast::Rule*>(program.items[1]);
      const auto* end = static_cast<const awk::ast::Rule*>(program.items[2]);
      CHECK(is(begin->pattern, &cursiv::kAstTypeTag<awk::ast::BeginPattern>));
      CHECK(main->pattern == nullptr);
      CHECK(is(end->pattern, &cursiv::kAstTypeTag<awk::ast::EndPattern>));
      CHECK(main->action != nullptr && !main->action->items.empty() &&
            is(main->action->items[0], &cursiv::kAstTypeTag<awk::ast::IfStmt>));
      if (main->action != nullptr && !main->action->items.empty() &&
          is(main->action->items[0], &cursiv::kAstTypeTag<awk::ast::IfStmt>)) {
        const auto* ifStmt =
            static_cast<const awk::ast::IfStmt*>(main->action->items[0]);
        CHECK(is(ifStmt->cond, &cursiv::kAstTypeTag<awk::ast::BinaryExpr>) &&
              static_cast<const awk::ast::BinaryExpr*>(ifStmt->cond)->op ==
                  awk::ast::BinOp::Gt);
      }
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("awk_grammar_test");
}
