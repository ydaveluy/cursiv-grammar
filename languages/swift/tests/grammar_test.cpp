#include "audit_regressions.hpp"
#include "native_followup_cases.hpp"
#include "native_regressions.hpp"
#include "raw_escape_cases.hpp"
// The smoke test of the language: every file under example/ parses clean (no
// recovery) and roots at ast::File.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "swift/CoreServices.hpp"
#include "swift/ast.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

// Swift's default operator precedence is ordinary Swift source
// (stdlib/public/core/Policy.swift's `precedencegroup`s), not a grammar
// rule, and a file may declare its own -- so `BinaryChainExpr` stays flat,
// left to right, same as this campaign's `haskell` port. This
// probe pins that shape down: it must not silently start grouping by
// precedence (or stop being flat) without this assertion being revisited.
void check_precedence_stays_flat(const cursiv::Parser& parser) {
  const std::string text =
      cursiv::test::readFile(CURSIV_TEST_DIR "/precedence.swift");
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(parser, text);

  const auto* file = as<swift::ast::File>(result.value);
  const auto* decl = file && !file->statements.empty()
                         ? as<swift::ast::VariableDecl>(file->statements[0])
                         : nullptr;
  const auto* chain =
      decl && !decl->bindings.empty()
          ? as<swift::ast::BinaryChainExpr>(decl->bindings[0]->initializer)
          : nullptr;
  REQUIRE(chain != nullptr);
  REQUIRE(chain->items.size() == 2);
  const auto* plus = as<swift::ast::BinaryOp>(chain->items[0]);
  const auto* times = as<swift::ast::BinaryOp>(chain->items[1]);
  REQUIRE(plus != nullptr);
  CHECK(plus->op == "+");
  REQUIRE(times != nullptr);
  CHECK(times->op == "*");
}

// `(Int)` is `Int` in parentheses, a tuple type having none or at least two
// elements (Types.md), and a bare `catch` has no pattern.
void check_parens_and_bare_catch(const cursiv::Parser& parser) {
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      parser, "var t: (Int) = 3\ndo {\n} catch {\n}\n");

  const auto* file = as<swift::ast::File>(result.value);
  REQUIRE(file != nullptr);
  REQUIRE(file->statements.size() == 2);
  const auto* decl = as<swift::ast::VariableDecl>(file->statements[0]);
  const auto* pattern =
      decl && !decl->bindings.empty()
          ? as<swift::ast::IdentifierPattern>(decl->bindings[0]->pattern)
          : nullptr;
  REQUIRE(pattern != nullptr);
  REQUIRE(as<swift::ast::NamedType>(pattern->type) != nullptr);
  const auto* stmt = as<swift::ast::DoStmt>(file->statements[1]);
  REQUIRE(stmt != nullptr);
  REQUIRE(stmt->catches.size() == 1);
  CHECK(stmt->catches[0]->patterns.empty());
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<swift::SwiftCoreServices,
                                               swift::SwiftSharedCoreServices,
                                               swift::install_core_module>();
  for (const auto source : {"let class = 1", "func return() {}",
                            "struct while {}", "let (ok, let) = (1, 2)"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const auto source :
       {"let `class` = 1\nlet value = `class`",
        "let actor = 1\nlet value = actor",
        "struct Box { let `class`: Int }\nlet x = box.class",
        "func f(in x: Int) {}\nf(in: 1)"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "precedencegroup Flags {\nassignment: true\nassignment: false\n}\n");
    const swift::ast::PrecedenceGroupDecl* group = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* n =
              cursiv::ast_cast<swift::ast::PrecedenceGroupDecl>(node))
        group = n;
    }

    REQUIRE(group);
    REQUIRE(group->assignments.size() == 2);
    REQUIRE(group->assignments[0]);
    REQUIRE(!group->assignments[1]);
    CHECK(!group->isAssignment());
  }

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "let a: Int? = 1\nvar g = 0\nif let n = a { g = n }\nlet b = 1\n");
    const auto* file = as<swift::ast::File>(parsed.value);

    REQUIRE(file);
    CHECK(file->statements.size() == 4);
  }

  native_regressions::run(language.language);
  native_followup::run(language.language);
  swift_raw_escapes::run(language.language);

  int seen = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".swift")
      continue;
    ++seen;

    const std::string text = cursiv::test::readFile(entry.path().string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<swift::ast::File>();
    CHECK(root != nullptr);
  }
  REQUIRE(seen != 0);

  check_precedence_stays_flat(*language.language.parser);
  check_parens_and_bare_catch(*language.language.parser);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("swift_grammar_test");
}
