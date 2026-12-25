// The smoke test of the language: every file in example/ parses clean, with no
// diagnostics, and builds a Module.

#include <sstream>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "haskell/CoreServices.hpp"
#include "haskell/ast.hpp"
#include "native_followup_cases.hpp"
#include "port_audit_cases.hpp"

namespace {

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> parts;
  std::stringstream ss(s);
  std::string item;
  while (std::getline(ss, item, sep))
    if (!item.empty()) parts.push_back(item);
  return parts;
}

void the_examples_parse() {
  {
    const auto language =
        cursiv::createLanguage<haskell::HaskellCoreServices,
                               haskell::HaskellSharedCoreServices,
                               haskell::install_core_module>();
    port_audit_cases::run(*language.language.parser);
    haskell_native_followup::run(language.language);
  }
  {
    const auto audit_language =
        cursiv::createLanguage<haskell::HaskellCoreServices,
                               haskell::HaskellSharedCoreServices,
                               haskell::install_core_module>();
    bool app = false, quote = false, binary = false;
    for (const char* source :
         {"f = let x = 1 in x\n", "g = h @Int 1\n", "q = [sql| select x |]\n",
          "app = f x y\n", "module Audit where x = 1; y = 2\n",
          "f = let x = 1 in x\ng = h @Int 1\nq = [sql| select x |]\n"}) {
      const auto result = cursiv::test::expectCleanParse(
          *audit_language.language.parser, source, source);

      for (const auto* node : result.nodes()) {
        if (const auto* t = cursiv::ast_cast<haskell::ast::TypeApp>(node))
          app = app || (t->func && t->arg);
        if (const auto* q = cursiv::ast_cast<haskell::ast::QuasiQuote>(node))
          quote = quote || (q->quoter == "sql" && q->body == " select x ");
        if (const auto* a = cursiv::ast_cast<haskell::ast::App>(node)) {
          const auto* f = cursiv::ast_cast<haskell::ast::App>(a->func);
          if (f) binary = binary || (f->func && f->arg && a->arg);
        }
      }
    }
    REQUIRE(app);
    REQUIRE(quote);
    CHECK(binary);
  }

  const auto language =
      cursiv::createLanguage<haskell::HaskellCoreServices,
                             haskell::HaskellSharedCoreServices,
                             haskell::install_core_module>();
  // Blank and comment lines before the first declaration keep the level, and
  // the declarations may stand indented.
  for (const char* source :
       {"\n\n-- a\n  -- b\n\n{- c -}\n  {- d\n  -}\nx = 1\n",
        "   -- c\nx = 1\n", "  x = 1\n  y = 2\n"}) {
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }

  for (const std::string& path : split(CURSIV_SAMPLES, ',')) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<haskell::ast::Module>();
    CHECK(root != nullptr);
  }

  for (const char* spelling : {"qualified Data.List", "Data.List qualified"}) {
    const std::string source =
        "module M where { import " + std::string(spelling) + "; x = 1 }";
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const haskell::ast::ImportDecl* imported = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* value = cursiv::ast_cast<haskell::ast::ImportDecl>(node))
        imported = value;

    REQUIRE(imported);
    REQUIRE(imported->qualified);
    CHECK(imported->moduleName == "Data.List");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("haskell_grammar_test");
}
