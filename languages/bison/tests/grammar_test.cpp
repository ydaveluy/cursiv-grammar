// The grammar end to end: every document under example/ and tests/ parses
// clean (recovered() false, no diagnostics, the right root type), and a few
// real field values come back out of two documents' ASTs.

#include <filesystem>
#include <string>
#include <variant>
#include <vector>

#include "bison/CoreServices.hpp"
#include "bison/ast.hpp"
#include "code_audit.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace fs = std::filesystem;

const bison::ast::Production* find_production(const bison::ast::File& file,
                                              std::string_view name) {
  for (const bison::ast::GrammarItem& item : file.grammarSection)
    if (const auto* const* p = std::get_if<bison::ast::Production*>(&item))
      if (*p != nullptr && (*p)->name == name) return *p;
  return nullptr;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<bison::BisonCoreServices,
                                               bison::BisonSharedCoreServices,
                                               bison::install_core_module>();
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());
  code_audit::run(language);
  {
    constexpr auto text = R"(%{ namespace example { %}
%%
a: 'a' { f({1}); } %?{1};
%%
}
)";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    bool action = false, predicate = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<bison::ast::Action>(node)) {
        action |= value->code == " f({1}); ";
      } else if (const auto* value =
                     cursiv::ast_cast<bison::ast::Predicate>(node))
        predicate |= value->code == "1";
    }
    REQUIRE(action);
    CHECK(predicate);
  }

  std::vector<fs::path> docs;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".y")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path calc_doc, irc_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, doc.filename().string());

    const auto* const root = result.valueAs<bison::ast::File>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "calc.y") calc_doc = doc;
    if (doc.filename() == "irc.y") irc_doc = doc;
  }
  REQUIRE(!calc_doc.empty());
  REQUIRE(!irc_doc.empty());

  // calc.y: a %token/%left/%right declaration, and a production with seven
  // alternatives whose last one is a parenthesised expression.
  {
    const std::string text = cursiv::test::readFile(calc_doc.string());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& file = *static_cast<const bison::ast::File*>(result.value);

    bool found_num_token = false;
    for (const bison::ast::SectionItem& item : file.prologue)
      if (const auto* const* d = std::get_if<bison::ast::SymbolDecl*>(&item))
        if (*d != nullptr && (*d)->kind == "%token")
          for (const bison::ast::TokenGroup* const group : (*d)->groups)
            for (const bison::ast::TokenSymbol* const sym : group->symbols)
              if (sym->name == "NUM") found_num_token = true;
    CHECK(found_num_token);

    const bison::ast::Production* const exp = find_production(file, "exp");
    REQUIRE(exp != nullptr);
    CHECK(exp->alternatives.size() == 8);
  }

  // irc.y: a %union, and the 'tagged_message' production, whose first
  // alternative names a symbol with a bracketed named reference.
  {
    const std::string text = cursiv::test::readFile(irc_doc);
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& file = *static_cast<const bison::ast::File*>(result.value);

    bool found_union = false;
    for (const bison::ast::SectionItem& item : file.prologue)
      if (const auto* const* d = std::get_if<bison::ast::Directive*>(&item))
        if (*d != nullptr && (*d)->kind == "%union") found_union = true;
    REQUIRE(found_union);

    const bison::ast::Production* const tm =
        find_production(file, "tagged_message");
    REQUIRE(tm != nullptr);
    REQUIRE(!tm->alternatives.empty());
    bool found_named_ref = false;
    for (const bison::ast::RhsElement& el : tm->alternatives[0]->elements)
      if (const auto* const* s = std::get_if<bison::ast::SymbolRef*>(&el))
        if (*s != nullptr && (*s)->namedRef == "ts") found_named_ref = true;
    CHECK(found_named_ref);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bison_grammar_test");
}
