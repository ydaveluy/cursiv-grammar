#include "audit_regressions.hpp"
// The grammar's end to end check: every document under example/ parses
// clean, with no recovery and no diagnostics, and builds a Document root.

#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "thrift/CoreServices.hpp"
#include "thrift/ast.hpp"

namespace {

const auto language = cursiv::createLanguage<thrift::ThriftCoreServices,
                                             thrift::ThriftSharedCoreServices,
                                             thrift::install_core_module>();

void fields_and_oneway_methods_are_checked() {
  for (const auto* text :
       {"struct S { i32 a, string b }", "struct S { 1: i32 a, 2: i32 A }",
        "struct S { 3: i32 a, 1: i32 b, 2: i32 c }",
        "exception E {} service S { void f(1:i32 a) throws (1:E a) }",
        "service S { oneway void f() async void g() }"})
    CHECK(cursiv::test::validationHelper(language.language, text)
              .diagnostics.empty());
  for (const auto& [text, expected] :
       {std::pair{"struct S { 1: i32 a, 1: string b }", "thrift.field-id"},
        std::pair{"struct S { 3: i32 a, 1: i32 b, 3: i32 c }",
                  "thrift.field-id"},
        std::pair{"union U { 1: i32 a, 2: i32 a }", "thrift.field-name"},
        std::pair{"exception E { string a, i32 a }", "thrift.field-name"},
        std::pair{"struct S { i32 x xsd_attrs { i32 y, i32 y } }",
                  "thrift.field-name"},
        std::pair{"service S { void f(1:i32 a, 1:i64 b) }", "thrift.field-id"},
        std::pair{"exception E {} service S { void f() throws (1:E a,2:E a) }",
                  "thrift.field-name"},
        std::pair{"exception E {} service S { oneway void f() throws (1:E e) }",
                  "thrift.oneway-throws"},
        std::pair{"service S { async i32 f() }", "thrift.oneway-return"}}) {
    const auto result = cursiv::test::validationHelper(language.language, text);
    REQUIRE(result.diagnostics.size() == 1);
    const auto& diagnostic = result.diagnostics.front();
    CHECK(diagnostic.code && diagnostic.code->isString()
          && diagnostic.code->string() == expected);
    CHECK(diagnostic.severity
          == (std::string_view(expected) == "thrift.oneway-return"
                  ? cursiv::DiagnosticSeverity::Warning
                  : cursiv::DiagnosticSeverity::Error));
  }
  {
    std::string fields = "struct Wide {";
    for (int i = 1; i <= 256; ++i)
      fields += std::to_string(i) + ": i32 item" + std::to_string(i) + ",";
    CHECK(cursiv::test::validationHelper(language.language, fields + "}")
              .diagnostics.empty());
    const auto duplicate = cursiv::test::validationHelper(
        language.language, fields + "257: string item17}");
    REQUIRE(duplicate.diagnostics.size() == 1);
    const auto& diagnostic = duplicate.diagnostics.front();
    CHECK(diagnostic.code && *diagnostic.code == "thrift.field-name");
    CHECK(diagnostic.range.begin ==
          fields.size() + std::string_view("257: string ").size());
  }
}

void the_examples_parse() {
  namespace fs = std::filesystem;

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
  fields_and_oneway_methods_are_checked();
  the_examples_parse();
  return cursiv::test::report("thrift_grammar_test");
}
