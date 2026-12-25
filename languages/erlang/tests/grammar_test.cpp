
#include <filesystem>
#include <initializer_list>
#include <string>
#include <utility>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "erlang/CoreServices.hpp"
#include "erlang/ErlangGrammar.hpp"
#include "erlang/ast.hpp"
#include "port_audit_cases.hpp"
#include "primary_chains.hpp"

namespace {

namespace fs = std::filesystem;

void check_right_assoc(erlang::ErlangCoreServices& language) {
  {
    const std::string text = "-module(p).\nf() -> [1,2,3]--[1]--[2].\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.parser, text);

    const auto* const forms = result.valueAs<erlang::ast::Forms>();
    const auto* const* fn =
        std::get_if<erlang::ast::FunctionDecl*>(&forms->forms[1]);
    REQUIRE(fn != nullptr);
    const auto* const top =
        static_cast<const erlang::ast::BinaryExpr*>((*fn)->clauses[0]->body[0]);
    CHECK(top->op == erlang::ast::Operator::list_subtract);
    REQUIRE(top->right->type == &cursiv::kAstTypeTag<erlang::ast::BinaryExpr>);
    const auto* const right =
        static_cast<const erlang::ast::BinaryExpr*>(top->right);
    CHECK(right->op == erlang::ast::Operator::list_subtract);
  }
  {
    const std::string text = "-module(p).\nf(A, B, C) -> A = B = C.\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.parser, text);

    const auto* const forms = result.valueAs<erlang::ast::Forms>();
    const auto* const* fn =
        std::get_if<erlang::ast::FunctionDecl*>(&forms->forms[1]);
    REQUIRE(fn != nullptr);
    const auto* const top =
        static_cast<const erlang::ast::BinaryExpr*>((*fn)->clauses[0]->body[0]);
    CHECK(top->op == erlang::ast::Operator::match);
    REQUIRE(top->right->type == &cursiv::kAstTypeTag<erlang::ast::BinaryExpr>);
    const auto* const right =
        static_cast<const erlang::ast::BinaryExpr*>(top->right);
    CHECK(right->op == erlang::ast::Operator::match);
  }
}

void the_examples_parse() {
  // Atom conversion also sees recovery fragments: incomplete delimiters and
  // escapes must produce diagnostics without indexing beyond their text.
  {
    for (std::string_view text :
         {"", "'", "'unterminated", R"('\')", R"('\x')", R"('\x4')",
          R"('\xGG')", R"('\x{')", R"('\x{41')", R"('\x{}')", R"('\x{GG}')",
          R"('\x{110000}')", R"('\x{d800}')", R"('\^')", R"('\^!')", "'a'b'"})
      CHECK(!erlang::unquoteAtom(text));
    for (const auto& [text, expected] :
         std::initializer_list<std::pair<std::string_view, std::string_view>>{
             {"bare", "bare"},
             {"''", ""},
             {R"('\x41')", "A"},
             {R"('\x{41}')", "A"},
             {R"('\377')", "ÿ"},
             {R"('\^?')", "\x7f"},
             {R"('\q')", "q"},
             {R"('\'')", "'"},
             {R"('\\')", "\\"},
             {R"('\x{0}')", std::string_view("\0", 1)},
             {R"('\x{10ffff}')", "\xf4\x8f\xbf\xbf"}}) {
      const auto converted = erlang::unquoteAtom(text);
      REQUIRE(converted);
      CHECK(*converted.value == expected);
    }
  }
  {
    const auto audit_language =
        cursiv::createLanguage<erlang::ErlangCoreServices,
                               erlang::ErlangSharedCoreServices,
                               erlang::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "-spec f() -> integer() | atom().\nf(X) -> <<X/integer-little>>.\n");

    bool types = false, bits = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* t = cursiv::ast_cast<erlang::ast::TypeExpr>(node))
        types = types || (t->parts.size() == 7 &&
                          std::get<std::string>(t->parts[0]) == "integer" &&
                          std::get<std::string>(t->parts[3]) == "|" &&
                          std::get<std::string>(t->parts[4]) == "atom");
      if (const auto* b = cursiv::ast_cast<erlang::ast::BinElement>(node))
        bits = b->bitTypes == "integer-little";
    }
    REQUIRE(types);
    CHECK(bits);
  }

  const auto language = cursiv::createLanguage<erlang::ErlangCoreServices,
                                               erlang::ErlangSharedCoreServices,
                                               erlang::install_core_module>();
  erlang_chains::run(language.language);

  for (const char* source :
       {"f() -> fun f/0.", "-module(sample).", "-author foo, bar.",
        "f(F, X) -> F()(X).", "-spec f() -> fun((...) -> term()).",
        "else@node() -> {'else', elsewhere, after@node}.",
        "f() -> {16#a.f, 2#1.1#e-2, 10#1.5}."}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        R"('a\n\x{e9}\377\^A\q'() -> 'a\n\x{e9}\377\^A\q'.)");
    const std::string_view expected = "a\néÿ\1q";
    unsigned names = 0;
    for (const auto* node : parsed.nodes()) {
      if (const auto* f = cursiv::ast_cast<erlang::ast::FunctionClause>(node)) {
        CHECK(f->name == expected);
        ++names;
      }
      if (const auto* a = cursiv::ast_cast<erlang::ast::AtomLit>(node)) {
        CHECK(a->name == expected);
        ++names;
      }
    }

    CHECK(names == 2);
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "f(X) -> R = catch g(X), 1 + catch 2 * 3.");
    bool match = false, addition = false;
    for (const auto* node : parsed.nodes()) {
      if (const auto* binary =
              cursiv::ast_cast<erlang::ast::BinaryExpr>(node)) {
        const auto* caught =
            cursiv::ast_cast<erlang::ast::CatchExpr>(binary->right);
        if (binary->op == erlang::ast::Operator::match)
          match =
              caught && cursiv::ast_cast<erlang::ast::Call>(caught->operand);
        if (binary->op == erlang::ast::Operator::add) {
          const auto* product =
              caught
                  ? cursiv::ast_cast<erlang::ast::BinaryExpr>(caught->operand)
                  : nullptr;
          addition = product && product->op == erlang::ast::Operator::multiply;
        }
      }
    }

    REQUIRE(match);
    CHECK(addition);
  }
  for (const char* source :
       {"f() -> 1 < 2 < 3.", "-module foo).", "-module(foo.", "f() -> 2#2.",
        "f() -> 1#0.", "f() -> 37#0.", "f() -> 16#f_g.", "f() -> 1_.",
        "f() -> 1.0e1_.", "f() -> end.", "f() -> else.", "f() -> \'\\x\'.",
        "f() -> $\\^0.", R"(f() -> '\x{41'.)", R"(f() -> '\^'.)", "-spec",
        "-callback"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }

  port_audit_cases::run(*language.language.parser);

  check_right_assoc(language.language);

  const fs::path exampleDir = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  int total = 0;
  for (const fs::directory_entry& entry : fs::directory_iterator(exampleDir)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".erl")
      continue;
    ++total;
    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<erlang::ast::Forms>();
    CHECK(root != nullptr);
  }
  REQUIRE(total != 0);

  {
    const fs::path testDir = fs::path(CURSIV_TEST_DIR) / "data";
    const std::string text =
        cursiv::test::readFile((testDir / "features.erl").string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<erlang::ast::Forms>();
    CHECK(root != nullptr);
  }

  {
    const std::string text =
        cursiv::test::readFile((exampleDir / "fac.erl").string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const forms = result.valueAs<erlang::ast::Forms>();
    REQUIRE(forms != nullptr);
    REQUIRE(!forms->forms.empty());

    bool sawModule = false;
    bool sawFac = false;
    for (const auto& form : forms->forms) {
      if (const auto* const* attr =
              std::get_if<erlang::ast::Attribute*>(&form)) {
        if ((*attr)->name == "module") {
          sawModule = true;
          REQUIRE((*attr)->args.size() == 1);
          const auto* const name =
              static_cast<const erlang::ast::AtomLit*>((*attr)->args[0]);
          REQUIRE(name->type == &cursiv::kAstTypeTag<erlang::ast::AtomLit>);
          CHECK(name->name == "fac");
        }
      } else if (const auto* const* fn =
                     std::get_if<erlang::ast::FunctionDecl*>(&form)) {
        if (!(*fn)->clauses.empty() && (*fn)->clauses[0]->name == "fac")
          sawFac = true;
      }
    }
    REQUIRE(sawModule);
    CHECK(sawFac);
  }

  {
    const std::string text =
        cursiv::test::readFile((exampleDir / "helloword.erl").string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const forms = result.valueAs<erlang::ast::Forms>();
    bool sawString = false;
    for (const auto& form : forms->forms) {
      const auto* const* fn = std::get_if<erlang::ast::FunctionDecl*>(&form);
      if (fn == nullptr) continue;
      for (const erlang::ast::FunctionClause* const clause : (*fn)->clauses) {
        if (clause->name != "hello_world") continue;
        REQUIRE(clause->body.size() == 1);
        const auto* const call =
            static_cast<const erlang::ast::Call*>(clause->body[0]);
        REQUIRE(call->type == &cursiv::kAstTypeTag<erlang::ast::Call>);
        REQUIRE(call->args.size() == 1);
        const auto* const str =
            static_cast<const erlang::ast::StringLit*>(call->args[0]);
        REQUIRE(str->type == &cursiv::kAstTypeTag<erlang::ast::StringLit>);
        REQUIRE(str->parts.size() == 1);
        CHECK(str->parts[0] == "\"hello, world\\n\"");
        sawString = true;
      }
    }
    CHECK(sawString);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("erlang_grammar_test");
}
