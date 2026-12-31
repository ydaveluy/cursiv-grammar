// The grammar end to end: every document under example/ and tests/ parses
// clean (recovered() false, no diagnostics, the right root type), and a few
// real field values come back out of one document's AST.

#include <filesystem>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "javacc/CoreServices.hpp"
#include "javacc/ast.hpp"
#include "native_followup_cases.hpp"

namespace {

namespace fs = std::filesystem;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<javacc::JavaccCoreServices,
                               javacc::JavaccSharedCoreServices,
                               javacc::install_core_module>();
    cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "PARSER_BEGIN(P)\nclass P { void f(int x) { switch (x) { case 1: "
        "break; } } }\nPARSER_END(P)\nvoid Empty():{} { }\n");
  }

  const auto language = cursiv::createLanguage<javacc::JavaccCoreServices,
                                               javacc::JavaccSharedCoreServices,
                                               javacc::install_core_module>();

  javacc_native_followup::run(language);

  std::vector<fs::path> docs;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir)) {
      if (entry.is_regular_file() && (entry.path().extension() == ".jj" ||
                                      entry.path().extension() == ".jjt"))
        docs.push_back(entry.path());
    }
  REQUIRE(!docs.empty());

  fs::path simple1_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result = cursiv::parseDocumentText(
        language.language, cursiv::pathToFileUri(doc.string()), text,
        cursiv::kNoCancel);
    REQUIRE(!result.cst().recovered());
    CHECK(result.diagnostics.empty());
    const auto* const root = result.valueAs<javacc::ast::JavaccInput>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "Simple1.jj") simple1_doc = doc;
  }
  REQUIRE(!simple1_doc.empty());

  // Simple1.jj: an options block (LOOKAHEAD=1, STATIC=true, ...),
  // PARSER_BEGIN(Simple1)/PARSER_END(Simple1), and two void bnf productions.
  {
    const std::string text = cursiv::test::readFile(simple1_doc.string());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& input =
        *static_cast<const javacc::ast::JavaccInput*>(result.value);

    CHECK(input.parserBeginName == "Simple1");
    CHECK(input.parserEndName == "Simple1");

    bool found_static_true = false;
    for (const javacc::ast::OptionBinding* const opt : input.options)
      if (opt != nullptr && opt->name == "STATIC")
        if (const bool* const v = std::get_if<bool>(&opt->value))
          if (*v) found_static_true = true;
    REQUIRE(found_static_true);

    REQUIRE(input.productions.size() == 2);
    const javacc::ast::Production* const prod0 = input.productions[0];
    REQUIRE(prod0 != nullptr);
    REQUIRE(prod0->type == &cursiv::kAstTypeTag<javacc::ast::BnfProduction>);
    const auto& input_prod =
        *static_cast<const javacc::ast::BnfProduction*>(prod0);
    CHECK(input_prod.name == "Input");
    REQUIRE(input_prod.resultType != nullptr);
    CHECK(input_prod.resultType->isVoid);
  }

  // `-` is never part of a name, and a letter past ASCII is.
  {
    const std::string text =
        "PARSER_BEGIN(P) public class P { int m(int a, int b) { "
        "int caf\u00e9 = a-b; return-1; } } PARSER_END(P) void S() : {} { "
        "<EOF> }";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, simple1_doc.filename().string());

    const auto* const input = as<javacc::ast::JavaccInput>(result.value);
    const auto* const cls =
        input != nullptr && input->unit != nullptr &&
                input->unit->types.size() == 1
            ? as<javacc::ast::ClassOrInterfaceDecl>(input->unit->types[0])
            : nullptr;
    const auto* const method =
        cls != nullptr && cls->body != nullptr && cls->body->members.size() == 1
            ? as<javacc::ast::MethodDecl>(cls->body->members[0])
            : nullptr;
    REQUIRE(method != nullptr);
    REQUIRE(method->body != nullptr);
    REQUIRE(method->body->items.size() == 2);
    const auto* const decl = as<javacc::ast::VarDecl>(method->body->items[0]);
    REQUIRE(decl != nullptr);
    REQUIRE(decl->decls.size() == 1);
    REQUIRE(decl->decls[0]->id != nullptr);
    CHECK(decl->decls[0]->id->name == "caf\u00e9");
    const auto* const* const init =
        std::get_if<javacc::ast::Expr*>(&decl->decls[0]->init);
    const auto* const sum =
        init != nullptr ? as<javacc::ast::BinaryExpr>(*init) : nullptr;
    REQUIRE(sum != nullptr);
    CHECK(sum->op == "-");
    REQUIRE(as<javacc::ast::NameExpr>(sum->left) != nullptr);
    REQUIRE(as<javacc::ast::NameExpr>(sum->right) != nullptr);
    const auto* const ret = as<javacc::ast::ReturnStmt>(method->body->items[1]);
    const auto* const negation =
        ret != nullptr ? as<javacc::ast::PrefixExpr>(ret->value) : nullptr;
    REQUIRE(negation != nullptr);
    CHECK(negation->op == "-");
  }

  // A first `LOOKAHEAD(...)` is the lookahead of the expansion, any later one
  // is a unit.
  {
    struct Case {
      std::string_view expansion, lookahead, items;
    };
    static constexpr Case cases[] = {
        {"", "", ""},
        {"LOOKAHEAD(2)", "2", ""},
        {"LOOKAHEAD(2) A() \"b\"", "2", "unit A()\nunit \"b\"\n"},
        {"LOOKAHEAD(A() | B()) C() #X", "A() | B()", "unit C() #X\n"},
        {"LOOKAHEAD(2) LOOKAHEAD(3) A()", "2",
         "lookahead LOOKAHEAD(3)\nunit A()\n"},
        {"A() LOOKAHEAD(2) B()", "",
         "unit A()\nlookahead LOOKAHEAD(2)\nunit B()\n"},
        {"LOOKAHEAD = A()", "", "unit LOOKAHEAD = A()\n"}};
    for (const Case& c : cases) {
      const std::string text =
          "PARSER_BEGIN(P) class P {} PARSER_END(P) void S() : {} { " +
          std::string(c.expansion) + " }";
      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, c.expansion);
      const auto* const input = as<javacc::ast::JavaccInput>(result.value);
      REQUIRE(input != nullptr && input->productions.size() == 1);
      const auto* const production =
          as<javacc::ast::BnfProduction>(input->productions[0]);
      REQUIRE(production != nullptr && production->body != nullptr);
      REQUIRE(production->body->alts.size() == 1);
      const javacc::ast::Expansion& expansion = *production->body->alts[0];
      const javacc::ast::LocalLookahead* const own = expansion.lookahead;
      CHECK((own != nullptr ? result.cst().text(own->cstNodeId) : "") ==
            c.lookahead);
      std::string items;
      for (const javacc::ast::ExpansionItem* const item : expansion.items) {
        const bool lookahead =
            as<javacc::ast::LookaheadUnit>(item->unit) != nullptr;
        items += lookahead ? "lookahead " : "unit ";
        items += result.cst().text(item->cstNodeId);
        items += '\n';
      }
      CHECK(items == c.items);
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("javacc_grammar_test");
}
