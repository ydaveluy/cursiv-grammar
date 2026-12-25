#include "code_audit.hpp"
// The grammar end to end: every document under `example/`, subdirectories
// included, parses clean -- no recovery, no diagnostics -- and builds a
// Document at the root.

#include <filesystem>
#include <string>

#include "capnproto/CoreServices.hpp"
#include "capnproto/ast.hpp"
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
      cursiv::createLanguage<capnproto::CapnprotoCoreServices,
                             capnproto::CapnprotoSharedCoreServices,
                             capnproto::install_core_module>();
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "@0x934efea7f017fff0; const big :UInt64 = 1844674407370955161512345; "
        "const empty :List(UInt8) = []; struct Foo {} const obj :Foo = ();");

    bool exact = false, emptyList = false, emptyStruct = false;
    for (const auto* node : result.nodes()) {
      if (const auto* number =
              cursiv::ast_cast<capnproto::ast::IntegerLiteral>(node))
        exact |= number->text == "1844674407370955161512345";
      if (const auto* list = cursiv::ast_cast<capnproto::ast::ConstList>(node))
        emptyList |= list->items.empty();
      if (const auto* value =
              cursiv::ast_cast<capnproto::ast::ConstStruct>(node))
        emptyStruct |= value->fields.empty();
    }
    REQUIRE(exact);
    REQUIRE(emptyList);
    CHECK(emptyStruct);
  }

  int count = 0;
  for (const char* const dir :
       {CURSIV_EXAMPLE_DIR "/example", CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".capnp")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<capnproto::ast::Document>();
      CHECK(root != nullptr);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("capnproto_grammar_test");
}
