#include "attribute_regressions.hpp"
#include "audit_regressions.hpp"
#include "modern_cases.hpp"
#include "native_followup.hpp"
// The smoke test of the language: every document in `example/` parses
// clean -- no repair, no diagnostic, and the right root type.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "verilog/CoreServices.hpp"
#include "verilog/ast.hpp"

namespace {

void the_examples_parse() {
  static constexpr const char* kSamples[] = {
      CURSIV_EXAMPLE_DIR "/axiluart.v",   CURSIV_EXAMPLE_DIR "/rxuart.v",
      CURSIV_EXAMPLE_DIR "/rxuartlite.v", CURSIV_EXAMPLE_DIR "/txuart.v",
      CURSIV_EXAMPLE_DIR "/txuartlite.v", CURSIV_EXAMPLE_DIR "/skidbuffer.v",
      CURSIV_EXAMPLE_DIR "/udp_lfsr.v",   CURSIV_EXAMPLE_DIR "/ufifo.v",
      CURSIV_EXAMPLE_DIR "/wbuart.v",

      CURSIV_TEST_DIR "/gates.v",         CURSIV_TEST_DIR "/udp.v",
      CURSIV_TEST_DIR "/specify.v",       CURSIV_TEST_DIR "/config.v",
      CURSIV_TEST_DIR "/constructs.v",    CURSIV_TEST_DIR "/ifdef.v",
  };

  const auto language =
      cursiv::createLanguage<verilog::VerilogCoreServices,
                             verilog::VerilogSharedCoreServices,
                             verilog::install_core_module>();
  verilog_audit::modern_cases(language);
  verilog_native_followup::run(*language.language.parser);
  verilog_attributes::run(language.language, *language.shared);

  for (const char* const path : kSamples) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<verilog::ast::SourceText>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("verilog_grammar_test");
}
