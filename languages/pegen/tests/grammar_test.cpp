// The smoke test of the language: parse every document in example/ the way a
// workspace does, and check each tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "layout_cases.hpp"
#include "pegen/CoreServices.hpp"
#include "pegen/ast.hpp"

namespace {

constexpr const char* kExamples[] = {
    CURSIV_EXAMPLE_DIR "/python-10.gram",
    CURSIV_EXAMPLE_DIR "/python-11.gram",
    CURSIV_EXAMPLE_DIR "/python-11-from-md.gram",
    CURSIV_TEST_DIR "/features.gram",
};

void the_examples_parse() {
  {
    auto language = cursiv::createLanguage<pegen::PegenCoreServices,
                                           pegen::PegenSharedCoreServices,
                                           pegen::install_core_module>();
    pegen_layout::run(language.language);
  }

  const auto language = cursiv::createLanguage<pegen::PegenCoreServices,
                                               pegen::PegenSharedCoreServices,
                                               pegen::install_core_module>();
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  for (const char* path : kExamples) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<pegen::ast::Grammar>();
    REQUIRE(root != nullptr);

    const auto& grammar = *root;
    CHECK(!grammar.rules.empty());
  }

  const std::string source = R"GRAM(@empty ''
_entrée[List[Tuple[str, int]]](memo):
    | a[Token *]=NAME 'match' "match" { {"}": [a]} # ignored }
       }
)GRAM";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* grammar = cursiv::ast_cast<pegen::ast::Grammar>(result.value);
  REQUIRE(grammar);

  REQUIRE(grammar->rules.size() == 1);
  REQUIRE(grammar->metas.size() == 1);
  const auto* rule = grammar->rules[0];
  CHECK(rule->name == "_entrée");
  CHECK(rule->returnType == "List[Tuple[str, int]]");
  REQUIRE(rule->memo);
  CHECK(grammar->metas[0]->valueString == "''");
  const auto* alt = rule->body->alts[0];
  const auto* binding = cursiv::ast_cast<pegen::ast::Named>(alt->items[0]);
  const auto* hard = cursiv::ast_cast<pegen::ast::Named>(alt->items[1]);
  const auto* soft = cursiv::ast_cast<pegen::ast::Named>(alt->items[2]);
  REQUIRE(binding);
  CHECK(binding->attrName == "a");
  CHECK(binding->attrType == "Token *");
  REQUIRE(hard);
  REQUIRE(soft);
  CHECK(cursiv::ast_cast<pegen::ast::StringLit>(hard->value->value)->value ==
        "'match'");
  CHECK(cursiv::ast_cast<pegen::ast::StringLit>(soft->value->value)->value ==
        "\"match\"");
  REQUIRE(alt->action.find("# ignored }") != std::string_view::npos);
  for (const auto* invalid :
       {"start: NAME {}\n", "start[]: NAME\n", "start: x[]=NAME\n",
        "start: NAME { # only comment\n }\n"}) {
    const auto bad =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
  {
    const auto nested = cursiv::test::expectCleanParse(
        *language.language.parser, "start[[]]: NAME {{}}\n");
    const auto* root = nested.valueAs<pegen::ast::Grammar>();
    const auto* r = root && root->rules.size() == 1 ? root->rules[0] : nullptr;

    REQUIRE(r);
    CHECK(r->returnType == "[]");
    REQUIRE(r->body->alts.size() == 1);
    CHECK(r->body->alts[0]->action == "{}");
  }
  for (const std::string newline : {"\n", "\r", "\r\n"}) {
    const auto type = "List[unsigned" + newline + "int]";
    const auto action = " return(a # note" + newline + "+ b) ";
    const auto source = "start[" + type + "]: a[" + type + "]=NAME [" +
                        newline + " NAME" + newline + "] {" + action + "}" +
                        newline;
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = parsed.valueAs<pegen::ast::Grammar>();
    const auto* r = root && root->rules.size() == 1 ? root->rules[0] : nullptr;
    REQUIRE(r);

    CHECK(r->returnType == type);
    REQUIRE(r->body);
    REQUIRE(r->body->alts.size() == 1);
    const auto* alt = r->body->alts[0];
    const auto* binding =
        alt->items.empty() ? nullptr
                           : cursiv::ast_cast<pegen::ast::Named>(alt->items[0]);
    REQUIRE(binding);
    CHECK(binding->attrType == type);
    CHECK(alt->action == action);
  }
  const std::string duplicate = "start: NAME\nstart: STRING\n";
  const auto validation =
      cursiv::test::validationHelper(language.language, duplicate);
  bool diagnosed = false;
  for (const auto& diagnostic : validation.diagnostics)
    diagnosed |= diagnostic.code && diagnostic.code->isString() &&
                 diagnostic.code->string() == "pegen.duplicateRule" &&
                 diagnostic.range.begin == 12 && diagnostic.range.end == 17;
  CHECK(diagnosed);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("pegen_grammar_test");
}
