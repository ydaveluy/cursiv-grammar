
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "rfc3080/CoreServices.hpp"
#include "rfc3080/ast.hpp"
// The grammar's end to end check: every sample under tests/ and
// example/ parses clean, with no recovery, and builds a Frame root.

#include <filesystem>
#include <string>
#include <string_view>

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<rfc3080::Rfc3080CoreServices,
                             rfc3080::Rfc3080SharedCoreServices,
                             rfc3080::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "MSG 0 0 . 0 3\r\nENDEND\r\n");

    const auto* frame = r.valueAs<rfc3080::ast::Frame>();
    REQUIRE(frame);
    CHECK(frame->payload == "END");
    CHECK(frame->size == "3");
  }
  {
    auto doc = language.shared->documentFactory->fromString(
        "MSG 0 0 . 0 2\r\nxEND\r\n", "file:///audit.beep", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
  for (const std::string_view text :
       {"MSG\t0 0 . 0 1\r\nxEND\r\n", " MSG 0 0 . 0 1\r\nxEND\r\n",
        "MSG 0 0 . 0 1 \r\nxEND\r\n", "MSG  0 0 . 0 1\r\nxEND\r\n"}) {
    const auto r = language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
}

#include "native_regressions.hpp"

namespace {

void the_examples_parse() {
  native_regressions();
  audit_regression();
  namespace fs = std::filesystem;

  const auto language =
      cursiv::createLanguage<rfc3080::Rfc3080CoreServices,
                             rfc3080::Rfc3080SharedCoreServices,
                             rfc3080::install_core_module>();

  int count = 0;
  for (const char* dir : {CURSIV_TEST_DIR, CURSIV_EXAMPLE_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".beep")
        continue;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<rfc3080::ast::Frame>();
      REQUIRE(root != nullptr);
      ++count;
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("rfc3080_grammar_test");
}
