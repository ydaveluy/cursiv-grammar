// The grammar end to end: every document under example/ (the upstream
// corpus) and tests/ (constructs the corpus never reaches) parses clean
// (recovered() false, no diagnostics, the right root type), and a few real
// field values come back out of two documents' ASTs.

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "bcpl/CoreServices.hpp"
#include "bcpl/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "section_tags.hpp"

namespace {

namespace fs = std::filesystem;

const bcpl::BcplCoreServices& services() {
  static const auto language =
      cursiv::createLanguage<bcpl::BcplCoreServices,
                             bcpl::BcplSharedCoreServices,
                             bcpl::install_core_module>();
  return language.language;
}

const cursiv::Parser& engine() { return *services().parser; }

const bcpl::ast::FunctionDef* find_function(const bcpl::ast::Program& program,
                                            std::string_view name) {
  for (const bcpl::ast::Decl* const decl : program.declarations) {
    if (decl->type != &cursiv::kAstTypeTag<bcpl::ast::LetDecl>) continue;
    const auto& let = *static_cast<const bcpl::ast::LetDecl*>(decl);
    for (const bcpl::ast::Definition* const def : let.definitions) {
      if (def->type != &cursiv::kAstTypeTag<bcpl::ast::FunctionDef>) continue;
      const auto& fn = *static_cast<const bcpl::ast::FunctionDef*>(def);
      if (fn.name != nullptr && fn.name->name == name) return &fn;
    }
  }
  return nullptr;
}

void the_examples_parse() {
  bcpl_sections::run(services());
  {
    const auto r = cursiv::test::expectCleanParse(
        engine(), "LET f() = a - b +\n c * d << e");
    const auto* program = r.valueAs<bcpl::ast::Program>();
    REQUIRE(program);
    const auto* fn = find_function(*program, "f");
    REQUIRE(fn);
    using Binary = bcpl::ast::BinaryExpr;
    const auto* shift = cursiv::ast_cast<Binary>(fn->body);
    REQUIRE(shift && shift->op == "<<");
    const auto* sum = cursiv::ast_cast<Binary>(shift->left);
    REQUIRE(sum && sum->op == "+");
    const auto* diff = cursiv::ast_cast<Binary>(sum->left);
    const auto* product = cursiv::ast_cast<Binary>(sum->right);
    CHECK(diff && diff->op == "-");
    CHECK(product && product->op == "*");
  }
  // Richards, BCPL Cintsys/Cintpos manual, chapter 2: radix separators,
  // floating constants, nested comments, and escaped string delimiters.
  for (const char* literal :
       {"1_234_456", "#B_1011_1100", "#o377", "#x_DEADC0DE", "1234.0", "12.",
        ".34", "1.234_456e-5", "10e6"}) {
    const std::string source = std::string("LET native() = ") + literal;
    const auto r = cursiv::test::expectCleanParse(engine(), source);
    const auto* program = cursiv::ast_cast<bcpl::ast::Program>(r.value);
    const auto* function =
        program != nullptr ? find_function(*program, "native") : nullptr;
    const auto* value =
        function != nullptr
            ? cursiv::ast_cast<bcpl::ast::NumberLit>(function->body)
            : nullptr;

    REQUIRE(value != nullptr);
    CHECK(value->text == literal);
  }
  {
    const std::string literal =
        "\"a* // the quote and star \" * stay in the comment\n *b\"";
    const std::string source = "SECTION \"ab**cd\"\nLET native() = " + literal;
    const auto r = cursiv::test::expectCleanParse(engine(), source);
    const auto* program = cursiv::ast_cast<bcpl::ast::Program>(r.value);
    const auto* fn = program ? find_function(*program, "native") : nullptr;
    const auto* value =
        fn ? cursiv::ast_cast<bcpl::ast::StringLit>(fn->body) : nullptr;

    REQUIRE(value);
    CHECK(value->text == literal);
    REQUIRE(program->directives.size() == 1);
    CHECK(program->directives.front()->text == "\"ab**cd\"");
  }
  for (const char* source :
       {R"(LET f() = "escaped *[")", R"(LET f() = "*4_7_7")",
        R"(LET f() = '*#g*#A')", "LET f() = \"a\nb\"",
        "LET f() = a\n + b", "LET f() = a\n * b",
        "LET f(c) = c -> TABLE 1, 2"}) {
    const auto r = engine().parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const char* source :
       {"/* outer /* nested */ outer */ LET native() = 1",
        R"bcpl(LET native() = "He said *"hi*"**")bcpl",
        R"bcpl(LET native() = '*x41')bcpl", R"bcpl(LET native() = '*x_A')bcpl",
        R"bcpl(LET native() = "*#g*#1234*#u*#FACE")bcpl",
        R"bcpl(LET native() = '*377')bcpl",
        R"bcpl(LET native() = '*#C13F')bcpl", "LET native(a) = a #/ 2.0",
        "LET native() BE { x -:= 1; x #-:= 2.0 }",
        "LET native(x) = MATCH(x) : 1..3 -> 1 : ? -> 0 ."}) {
    const auto r = cursiv::test::expectCleanParse(engine(), source, source);

    CHECK(cursiv::ast_cast<bcpl::ast::Program>(r.value) != nullptr);
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        engine(), "LET FLT native(FLT x) = x #-> 1.0, 2.0");
    const auto* program = cursiv::ast_cast<bcpl::ast::Program>(r.value);
    const auto* function =
        program != nullptr ? find_function(*program, "native") : nullptr;
    const auto* conditional =
        function != nullptr
            ? cursiv::ast_cast<bcpl::ast::CondExpr>(function->body)
            : nullptr;

    REQUIRE(function != nullptr);
    REQUIRE(function->name->floating);
    REQUIRE(function->params.size() == 1);
    REQUIRE(function->params[0]->floating);
    REQUIRE(conditional != nullptr);
    CHECK(conditional->op == "#->");
  }
  // Labels that end a line belong to the next command, also under `THEN`; a
  // `;` or the closing bracket leaves them alone.
  {
    const auto r = cursiv::test::expectCleanParse(engine(), R"(LET s() BE $(
        L: CASE 1: // comment
        DEFAULT:
          x := 1
        M:; y := 2
        IF a THEN N:
          f()
        O:
          $( LET b = 1
             P:
             b := 2; Q: $)
        R:
      $))");
    std::string commands;
    for (const auto* node : r.nodes())
      if (const auto* command = cursiv::ast_cast<bcpl::ast::Command>(node))
        commands += std::to_string(command->prefixes.size()) +
                    (command->body != nullptr ? "+body " : " ");
    // An inner command comes before the one that holds it.
    CHECK(commands ==
          "3+body 1 0+body 1+body 0+body 1+body 1 1+body 1 0+body ");
  }
  {
    const char* source = "LET native(o) = 1#(o,2)";
    const auto r = cursiv::test::expectCleanParse(engine(), source, source);
    const auto* program = cursiv::ast_cast<bcpl::ast::Program>(r.value);
    const auto* function =
        program != nullptr ? find_function(*program, "native") : nullptr;
    const auto* call =
        function != nullptr
            ? cursiv::ast_cast<bcpl::ast::CallExpr>(function->body)
            : nullptr;

    REQUIRE(call != nullptr);
    REQUIRE(call->method);
    CHECK(call->args.size() == 2);
  }
  {
    // The legacy cg8086 corpus used another `/*` to label an outer
    // closer. Under native nested-comment rules that leaves it unclosed.
    const auto r =
        engine().parse("/*<8086\nLET x = 1\n/*8086>*/", cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }

  std::vector<fs::path> docs;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".bcpl")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path fact_doc;
  fs::path match_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(engine(), text, doc.filename().string());

    const auto* const root = result.valueAs<bcpl::ast::Program>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "fact.bcpl") fact_doc = doc;
    if (doc.filename() == "match.bcpl") match_doc = doc;
  }
  REQUIRE(!fact_doc.empty());
  REQUIRE(!match_doc.empty());

  // Read a few real field values out of fact.bcpl: a converter or a
  // structural mistake would still leave `recovered()` false and the root
  // type right, so only reading the fields back catches it.
  {
    const std::string text = cursiv::test::readFile(fact_doc.string());
    const cursiv::ParseResult result = engine().parse(text, cursiv::kNoCancel);
    const auto& program = *static_cast<const bcpl::ast::Program*>(result.value);
    REQUIRE(program.directives.size() == 1);
    CHECK(program.directives[0]->kw == "GET");
    const bcpl::ast::FunctionDef* const factorial =
        find_function(program, "factorial");
    REQUIRE(factorial != nullptr);
    const auto& fn = *factorial;
    REQUIRE(fn.params.size() == 1);
    CHECK(fn.params[0]->name == "n");
    CHECK(fn.body->type == &cursiv::kAstTypeTag<bcpl::ast::CondExpr>);
  }

  // ...and from match.bcpl, that a pattern clause and its result survive.
  {
    const std::string text = cursiv::test::readFile(match_doc.string());
    const cursiv::ParseResult result = engine().parse(text, cursiv::kNoCancel);
    const auto& program = *static_cast<const bcpl::ast::Program*>(result.value);
    const bcpl::ast::FunctionDef* const classify =
        find_function(program, "classify");
    REQUIRE(classify != nullptr);
    const auto& fn = *classify;
    CHECK(fn.body->type == &cursiv::kAstTypeTag<bcpl::ast::ValofExpr>);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bcpl_grammar_test");
}
