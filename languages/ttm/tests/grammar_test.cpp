// The ttm conformance suite: every document under example/ must parse without
// recovery and root a Program.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "ttm/CoreServices.hpp"
#include "ttm/ast.hpp"

namespace {

namespace fs = std::filesystem;

void check(const fs::path& file) {
  const std::string text = cursiv::test::readFile(file.string());
  CHECK(!text.empty());

  const auto language =
      cursiv::createLanguage<ttm::TtmCoreServices, ttm::TtmSharedCoreServices,
                             ttm::install_core_module>();

  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, file.filename().string());

  const auto* const root = result.valueAs<ttm::ast::Program>();
  CHECK(root != nullptr);
}

void the_examples_parse() {
  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".ttm")
        continue;
      ++count;
      check(entry.path());
    }
  }

  {
    const auto language =
        cursiv::createLanguage<ttm::TtmCoreServices, ttm::TtmSharedCoreServices,
                               ttm::install_core_module>();
    const std::string source =
        "before;> #<ps;;a#<ad;1;2>b;<##<ps;quoted>>;@;> after";
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* program = r.valueAs<ttm::ast::Program>();
    const auto* held = program && program->parts.size() == 3
                           ? std::get_if<ttm::ast::Call*>(&program->parts[1])
                           : nullptr;
    const auto* call = held ? *held : nullptr;

    REQUIRE(call);
    REQUIRE(cursiv::ast_cast<ttm::ast::Active>(call));
    REQUIRE(call->name);
    REQUIRE(call->name->parts.size() == 1);
    CHECK(std::get<std::string_view>(call->name->parts[0]) == "ps");
    REQUIRE(call->args.size() == 4);
    CHECK(call->args[0]->parts.empty());
    REQUIRE(call->args[1]->parts.size() == 3);
    REQUIRE(std::holds_alternative<ttm::ast::Call*>(call->args[1]->parts[1]));
    CHECK(std::get<std::string_view>(call->args[2]->parts[0]) ==
          "<##<ps;quoted>>");
    CHECK(std::get<std::string_view>(call->args[3]->parts[0]) == "@;");
    CHECK(call->args[1]->parent == call);
    for (const char* text :
         {"plain Unicode λ text", "#<ps;>", "#<ps;<>>", "#<ps;<a;<b>;c>>",
          "#<ps;a@>b>", "#<ps;a@;b>", "##<ps;a>", "a#b###<ps;c>"}) {
      cursiv::test::expectCleanParse(*language.language.parser, text, text);
    }
    for (const char* text : {"#<ps;", "#<ps;<a>", "<unbalanced", "#<ps;@"}) {
      const auto parsed =
          language.language.parser->parse(text, cursiv::kNoCancel);
      CHECK(!parsed.accepted || parsed.cst().recovered() ||
            !parsed.diagnostics.empty());
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ttm_grammar_test");
}
