// The smoke test of the language: parse every document in example/ the way a
// workspace does, and check each tree.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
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

int fail(const char* file, const char* what) {
  std::fprintf(stderr, "pegen: %s: %s\n", file, what);
  return 1;
}

}  // namespace

int main() {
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
    std::ifstream file(path);
    if (!file) return fail(path, "the sample document is not readable");
    const std::string text((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());

    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered())
      return fail(path, "the sample does not parse");
    if (!result.diagnostics.empty())
      return fail(path, "the sample parses with diagnostics");

    const cursiv::AstNode* const root = result.value;
    if (root == nullptr ||
        root->type != &cursiv::kAstTypeTag<pegen::ast::Grammar>)
      return fail(path, "the parse built no grammar");

    const auto& grammar = *static_cast<const pegen::ast::Grammar*>(root);
    if (grammar.rules.empty())
      return fail(path, "the grammar declares no rule");
  }

  const std::string source = R"GRAM(@empty ''
_entrée[List[Tuple[str, int]]](memo):
    | a[Token *]=NAME 'match' "match" { {"}": [a]} # ignored }
       }
)GRAM";
  const auto result =
      language.language.parser->parse(source, cursiv::kNoCancel);
  const auto* grammar = cursiv::ast_cast<pegen::ast::Grammar>(result.value);
  if (!grammar || result.cst().recovered() || !result.diagnostics.empty() ||
      grammar->rules.size() != 1 || grammar->metas.size() != 1)
    return fail("regression", "typed rule and quoted action do not parse");
  const auto* rule = grammar->rules[0];
  if (rule->name != "_entrée" || rule->returnType != "List[Tuple[str, int]]" ||
      !rule->memo || grammar->metas[0]->valueString != "''")
    return fail("regression", "rule type or metadata spelling was lost");
  const auto* alt = rule->body->alts[0];
  const auto* binding = cursiv::ast_cast<pegen::ast::Named>(alt->items[0]);
  const auto* hard = cursiv::ast_cast<pegen::ast::Named>(alt->items[1]);
  const auto* soft = cursiv::ast_cast<pegen::ast::Named>(alt->items[2]);
  if (!binding || binding->attrName != "a" || binding->attrType != "Token *" ||
      !hard || !soft ||
      cursiv::ast_cast<pegen::ast::StringLit>(hard->value->value)->value !=
          "'match'" ||
      cursiv::ast_cast<pegen::ast::StringLit>(soft->value->value)->value !=
          "\"match\"" ||
      alt->action.find("# ignored }") == std::string_view::npos)
    return fail("regression", "binding, keyword kind or action text was lost");
  for (const auto* invalid :
       {"start: NAME {}\n", "start[]: NAME\n", "start: x[]=NAME\n",
        "start: NAME { # only comment\n }\n"}) {
    const auto bad =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    if (bad.accepted && !bad.cst().recovered() && bad.diagnostics.empty())
      return fail("target-atoms", "empty outer action/annotation accepted");
  }
  {
    const auto nested = language.language.parser->parse(
        "start[[]]: NAME {{}}\n", cursiv::kNoCancel);
    const auto* root = nested.valueAs<pegen::ast::Grammar>();
    const auto* r = root && root->rules.size() == 1 ? root->rules[0] : nullptr;
    if (!nested.accepted || nested.cst().recovered() ||
        !nested.diagnostics.empty() || !r || r->returnType != "[]" ||
        r->body->alts.size() != 1 || r->body->alts[0]->action != "{}")
      return fail("target-atoms",
                  "nested empty containers lost their source text");
  }
  for (const std::string newline : {"\n", "\r", "\r\n"}) {
    const auto type = "List[unsigned" + newline + "int]";
    const auto action = " return(a # note" + newline + "+ b) ";
    const auto source = "start[" + type + "]: a[" + type + "]=NAME [" +
                        newline + " NAME" + newline + "] {" + action + "}" +
                        newline;
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* root = parsed.valueAs<pegen::ast::Grammar>();
    const auto* r = root && root->rules.size() == 1 ? root->rules[0] : nullptr;
    if (!r || !parsed.accepted || !parsed.diagnostics.empty() ||
        parsed.cst().recovered() || r->returnType != type || !r->body ||
        r->body->alts.size() != 1)
      return fail("target-lines", "lost a line ending in a rule annotation");
    const auto* alt = r->body->alts[0];
    const auto* binding =
        alt->items.empty() ? nullptr
                           : cursiv::ast_cast<pegen::ast::Named>(alt->items[0]);
    if (!binding || binding->attrType != type || alt->action != action)
      return fail("target-lines", "lost a line ending in a binding or action");
  }
  const std::string duplicate = "start: NAME\nstart: STRING\n";
  const auto validation =
      cursiv::test::validationHelper(language.language, duplicate);
  bool diagnosed = false;
  for (const auto& diagnostic : validation.diagnostics)
    diagnosed |= diagnostic.code && diagnostic.code->isString() &&
                 diagnostic.code->string() == "pegen.duplicateRule" &&
                 diagnostic.range.begin == 12 && diagnostic.range.end == 17;
  if (!diagnosed)
    return fail("regression", "duplicate rule has no precise diagnostic");

  std::puts("pegen: every sample parses");
  return cursiv::test::report("pegen_grammar_test");
}
