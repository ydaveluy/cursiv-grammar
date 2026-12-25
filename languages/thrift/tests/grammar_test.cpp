#include "audit_regressions.hpp"
// The grammar's end to end check: every document under example/ parses
// clean, with no recovery and no diagnostics, and builds a Document root.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "thrift/CoreServices.hpp"
#include "thrift/ast.hpp"

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;

  const auto language = cursiv::createLanguage<thrift::ThriftCoreServices,
                                               thrift::ThriftSharedCoreServices,
                                               thrift::install_core_module>();

  for (const char* source :
       {"const i32 missing", "const i32 missing;", "const string missing ="}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const char* source : {"const i32 zero = 0", "const string empty = ''"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".thrift")
        continue;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      REQUIRE(!result.cst().recovered());

      // BrokenConstants.thrift declares an i64 literal past INT64_MAX: the
      // conversion diagnostic is the point of the file, so it is required,
      // not merely tolerated.
      const bool wants_diagnostic = path.filename() == "BrokenConstants.thrift";
      REQUIRE(result.diagnostics.empty() != wants_diagnostic);

      const auto* const root = result.valueAs<thrift::ast::Document>();
      REQUIRE(root != nullptr);
      ++count;
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("thrift_grammar_test");
}
