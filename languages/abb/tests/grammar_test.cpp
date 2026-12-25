// The grammar's end to end check: every document under example/ parses
// clean, with no recovery and no diagnostics, and builds a Module root.

#include <filesystem>
#include <string>

#include "abb/AbbGrammar.hpp"
#include "abb/CoreServices.hpp"
#include "abb/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "native_regressions.hpp"
#include "rapid_families.hpp"

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;

  const auto language =
      cursiv::createLanguage<abb::AbbCoreServices, abb::AbbSharedCoreServices,
                             abb::install_core_module>();

  // The converter must also reject incomplete recovery fragments safely.
  {
    for (std::string_view text : {"", "\"", "plain", "\"unterminated", "\"\\\"",
                                  "\"\\4\"", "\"\\GG\"", "\"bad\"quote\""})
      CHECK(!abb::string_value(text));
    for (std::string_view text : {"", "'", "'x", "x'"})
      CHECK(!abb::unquote(text));
    const auto empty = abb::string_value("\"\"");
    REQUIRE(empty);
    CHECK(empty.value->empty());
  }

  // ABB RAPID kernel, RobotWare 7, section 2.7: quoted delimiters are
  // doubled and \HH codes denote characters, including non-ASCII values.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, R"RAPID(MODULE Strings
VAR string quote := "Contains a "" character";
VAR string slash := "Contains a \\ character";
VAR string codes := "\00\07\41\E9";
ENDMODULE)RAPID");

    const auto* module = result.valueAs<abb::ast::Module>();
    const std::string expected[] = {"Contains a \" character",
                                    "Contains a \\ character",
                                    std::string("\0\aA\xc3\xa9", 5)};
    REQUIRE(module);
    REQUIRE(module->declarations.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) {
      const auto& value = module->declarations[i]->value;
      const auto* text = cursiv::ast_cast<abb::ast::StringLiteral>(value);
      REQUIRE(text);
      CHECK(text->value == expected[i]);
    }
    for (const char* source :
         {R"RAPID(MODULE M VAR string s := "\n"; ENDMODULE)RAPID",
          R"RAPID(MODULE M VAR string s := "\4"; ENDMODULE)RAPID"}) {
      const auto bad =
          language.language.parser->parse(source, cursiv::kNoCancel);
      CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
    }
  }

  // Regression: inspect the semantic payload, not only clean acceptance.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "MODULE T\nVAR num x := +12;\nVAR num y := -'H1F';\nVAR num z := "
        "999999999999999999999999;\nVAR tooldata a := [-1,+2];\n"
        "PROC Q()\nCall -3;\nENDPROC\nENDMODULE");

    const auto* module = result.valueAs<abb::ast::Module>();
    REQUIRE(module);
    REQUIRE(module->declarations.size() == 4);
    REQUIRE(module->procedures.size() == 1);
    const std::string_view expected[] = {"12", "'H1F'",
                                         "999999999999999999999999"};
    for (std::size_t i = 0; i < 3; ++i) {
      const auto* decl = module->declarations[i];
      const auto* sign = cursiv::ast_cast<abb::ast::Unary>(decl->value);
      const auto* integer = cursiv::ast_cast<abb::ast::Integer>(
          sign ? sign->operand : decl->value);
      CHECK(decl->type == "num");
      REQUIRE(integer);
      CHECK(integer->text == expected[i]);
      CHECK(!(i < 2 ? !sign || sign->op != (i == 0 ? "+" : "-")
                    : sign != nullptr));
    }
    const auto& arrayValue = module->declarations[3]->value;
    const auto* array = cursiv::ast_cast<abb::ast::Array>(arrayValue);
    REQUIRE(array);
    REQUIRE(array->items.size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
      const auto* sign = cursiv::ast_cast<abb::ast::Unary>(array->items[i]);
      const auto* value =
          sign ? cursiv::ast_cast<abb::ast::Integer>(sign->operand) : nullptr;
      REQUIRE(sign);
      CHECK(sign->op == (i == 0 ? "-" : "+"));
      REQUIRE(value);
      CHECK(value->text == (i == 0 ? "1" : "2"));
    }
    const auto& calls = module->procedures[0]->statements;
    const auto* call = calls.size() == 1
                           ? cursiv::ast_cast<abb::ast::Call>(calls[0])
                           : nullptr;
    REQUIRE(call);
    REQUIRE(call->arguments.size() == 1);
    const auto* sign = cursiv::ast_cast<abb::ast::Unary>(call->arguments[0]);
    const auto* argument =
        sign ? cursiv::ast_cast<abb::ast::Integer>(sign->operand) : nullptr;
    REQUIRE(sign);
    CHECK(sign->op == "-");
    REQUIRE(argument);
    CHECK(argument->text == "3");
  }

  abb_tests::nativeRegressions(language.language);
  abb_tests::rapidFamilies(language.language);

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".sys")
        continue;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<abb::ast::Module>();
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
  return cursiv::test::report("abb_grammar_test");
}
