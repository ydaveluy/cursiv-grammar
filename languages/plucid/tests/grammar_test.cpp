// The smoke test of the language: the documents under tests/ exercise
// represented syntax and AST values, and the example parses clean.
// Native comparison evidence and coverage limits live in the audit report.

#include <filesystem>
#include <limits>
#include <string>
#include <variant>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "plucid/CoreServices.hpp"
#include "plucid/ast.hpp"

namespace {

namespace ast = plucid::ast;

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<T*>(n)
             : nullptr;
}

void the_examples_parse() {
  const std::string dir = CURSIV_TEST_DIR;
  const char* const names[] = {"arithmetic.plu", "text.plu", "flow.plu",
                               "precedence.plu"};

  // Every string_view in a tree points into the text that produced it: keep
  // them all alive for the whole function.
  std::vector<std::string> texts;
  for (const char* const name : names)
    texts.push_back(cursiv::test::readFile(dir + "/" + name));
  texts.push_back(cursiv::test::readFile(CURSIV_EXAMPLE_DIR "/signals.plu"));
  for (const std::string& t : texts) CHECK(!t.empty());

  const auto language = cursiv::createLanguage<plucid::PlucidCoreServices,
                                               plucid::PlucidSharedCoreServices,
                                               plucid::install_core_module>();
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());
  for (const auto source :
       {"~5", "a ^ b", "'plain string'", "filter(a,b,c)", "substr(x,y,z)",
        "if p then a elseif q then b elseif r then c else d fi",
        "case x of 1:2; default:3; end", "x where // comment\n x=1; end"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source : {"filter a,b,c", "substr x,y,z", "x where if=1; end",
                            "if p then a elseif q then b endif"}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "[% ~5, 'text', filter(a,b,c), substr(x,y,z), "
        "if p then a elseif q then b elseif r then c else d fi %]");
    const auto* p = r.valueAs<ast::Program>();
    const auto* list = p ? as<ast::ListExpr>(p->expression) : nullptr;

    REQUIRE(list);
    REQUIRE(list->items.size() == 5);
    const auto* number = as<ast::IntegerLit>(list->items[0]);
    const auto* text = as<ast::StringLit>(list->items[1]);
    const auto* filter = as<ast::FilterExpr>(list->items[2]);
    const auto* substr = as<ast::SubstrExpr>(list->items[3]);
    const auto* conditional = as<ast::IfExpr>(list->items[4]);
    const auto* first =
        conditional ? as<ast::ElseifTail>(conditional->tail) : nullptr;
    const auto* second = first ? as<ast::ElseifTail>(first->tail) : nullptr;
    const auto* last = second ? as<ast::ElseTail>(second->tail) : nullptr;
    const auto* result = last ? as<ast::Identifier>(last->value) : nullptr;
    REQUIRE(number);
    CHECK(number->value == -5);
    REQUIRE(text);
    CHECK(text->value == "text");
    REQUIRE(filter);
    REQUIRE(filter->args.size() == 3);
    REQUIRE(substr);
    REQUIRE(substr->args.size() == 3);
    REQUIRE(result);
    CHECK(result->name == "d");
  }

  {
    for (const std::string& source :
         {std::string("9223372036854775808"),
          std::string("˜9223372036854775809"), std::string(400, '9') + ".0"}) {
      const auto result =
          language.language.parser->parse(source, cursiv::kNoCancel);
      CHECK(result.accepted);
      CHECK(!result.cst().recovered());
      REQUIRE(result.diagnostics.size() == 1);
      CHECK(result.diagnostics[0].kind ==
            cursiv::DiagnosticKind::ConversionError);
    }
    const std::string source = "˜9223372036854775808";
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* program = result.valueAs<ast::Program>();
    const auto* integer =
        program ? cursiv::ast_cast<ast::IntegerLit>(program->expression)
                : nullptr;

    REQUIRE(integer);
    CHECK(integer->value == std::numeric_limits<std::int64_t>::min());
  }

  std::vector<cursiv::ParseResult> results;
  for (const std::string& t : texts)
    results.push_back(
        cursiv::test::expectCleanParse(*language.language.parser, t));

  for (const cursiv::ParseResult& r : results)
    REQUIRE(as<ast::Program>(r.value) != nullptr);

  // arithmetic.plu: every numeric infix operator and prefix operator, plus
  // the sign-parity fold of a leading `˜`.
  {
    ast::Program* const program = as<ast::Program>(results[0].value);
    ast::ListExpr* const root = as<ast::ListExpr>(program->expression);
    REQUIRE(root != nullptr);
    REQUIRE(root->items.size() == 9);

    ast::Expression* leaf = root->items[0];
    while (ast::BinaryExpr* const bin = as<ast::BinaryExpr>(leaf))
      leaf = bin->left;
    ast::IntegerLit* const five = as<ast::IntegerLit>(leaf);
    REQUIRE(five != nullptr);
    CHECK(five->value == -5);

    ast::PrefixExpr* const log10Call = as<ast::PrefixExpr>(root->items[6]);
    ast::IntegerLit* const log10Arg =
        log10Call != nullptr ? as<ast::IntegerLit>(log10Call->operand)
                             : nullptr;
    REQUIRE(log10Call != nullptr);
    CHECK(log10Call->op == ast::PrefixOp::log10);
    REQUIRE(log10Arg != nullptr);
    CHECK(log10Arg->value == 100);

    ast::PrefixExpr* const logCall = as<ast::PrefixExpr>(root->items[7]);
    ast::IntegerLit* const logArg =
        logCall != nullptr ? as<ast::IntegerLit>(logCall->operand) : nullptr;
    REQUIRE(logCall != nullptr);
    CHECK(logCall->op == ast::PrefixOp::log);
    REQUIRE(logArg != nullptr);
    CHECK(logArg->value == 10);
  }

  // text.plu: quoted word content, a bare string, nil, [], and a nested
  // populated list.
  {
    ast::Program* const program = as<ast::Program>(results[1].value);
    ast::ListExpr* const root = as<ast::ListExpr>(program->expression);
    REQUIRE(root != nullptr);
    REQUIRE(root->items.size() == 10);

    const char* const words[] = {"abc123", "+-*", "(", ".", ","};
    for (std::size_t i = 0; i < 5; ++i) {
      ast::WordLit* const w = as<ast::WordLit>(root->items[i]);
      REQUIRE(w != nullptr);
      CHECK(w->value == words[i]);
    }
    ast::WordLit* const quoteChar = as<ast::WordLit>(root->items[5]);
    REQUIRE(quoteChar != nullptr);
    CHECK(quoteChar->value == "\"");

    ast::StringLit* const str = as<ast::StringLit>(root->items[6]);
    REQUIRE(str != nullptr);
    CHECK(str->value == "a string with spaces!");

    REQUIRE(as<ast::NilLit>(root->items[7]) != nullptr);
    ast::ListLit* const empty = as<ast::ListLit>(root->items[8]);
    REQUIRE(empty != nullptr);
    CHECK(empty->elements.empty());

    ast::ListLit* const nested = as<ast::ListLit>(root->items[9]);
    REQUIRE(nested != nullptr);
    REQUIRE(nested->elements.size() == 10);
    ast::Expression* const* const firstElem =
        std::get_if<ast::Expression*>(&nested->elements[0]);
    ast::IntegerLit* const firstInt =
        firstElem != nullptr ? as<ast::IntegerLit>(*firstElem) : nullptr;
    REQUIRE(firstInt != nullptr);
    CHECK(firstInt->value == 1);
  }

  // flow.plu: if/case/cond, filter/substr/length/arg, every remaining
  // prefix and infix operator, function_call, error/eod, a bare identifier.
  {
    ast::Program* const program = as<ast::Program>(results[2].value);
    ast::ListExpr* const root = as<ast::ListExpr>(program->expression);
    REQUIRE(root != nullptr);
    REQUIRE(root->items.size() == 37);

    ast::IfExpr* const ifElse = as<ast::IfExpr>(root->items[0]);
    ast::ElseTail* const elseTail =
        ifElse != nullptr ? as<ast::ElseTail>(ifElse->tail) : nullptr;
    REQUIRE(ifElse != nullptr);
    REQUIRE(elseTail != nullptr);

    ast::IfExpr* const ifElseif = as<ast::IfExpr>(root->items[1]);
    ast::ElseifTail* const elseifTail =
        ifElseif != nullptr ? as<ast::ElseifTail>(ifElseif->tail) : nullptr;
    REQUIRE(ifElseif != nullptr);
    REQUIRE(elseifTail != nullptr);

    ast::CaseExpr* const caseExpr = as<ast::CaseExpr>(root->items[2]);
    REQUIRE(caseExpr != nullptr);
    REQUIRE(caseExpr->cases.size() == 2);
    REQUIRE(as<ast::IntegerLit>(caseExpr->default_) != nullptr);

    ast::CondExpr* const condExpr = as<ast::CondExpr>(root->items[3]);
    REQUIRE(condExpr != nullptr);
    REQUIRE(condExpr->cases.size() == 1);
    REQUIRE(as<ast::IntegerLit>(condExpr->default_) != nullptr);

    ast::FunctionCall* const call = as<ast::FunctionCall>(root->items[8]);
    REQUIRE(call != nullptr);
    CHECK(call->name == "foo");
    REQUIRE(call->args.size() == 3);

    REQUIRE(as<ast::ErrorLit>(root->items[34]) != nullptr);
    REQUIRE(as<ast::EodLit>(root->items[35]) != nullptr);
    ast::Identifier* const bare = as<ast::Identifier>(root->items[36]);
    REQUIRE(bare != nullptr);
    CHECK(bare->name == "myvar");
  }

  // precedence.plu: every adjacent pair of the pLucid precedence table
  // (Wadge & Ashcroft 1985, Appendix F.2) and its associativity, plus
  // grouping parens and a where-clause with both binding forms.
  {
    ast::Program* const program = as<ast::Program>(results[3].value);
    ast::ListExpr* const root = as<ast::ListExpr>(program->expression);
    REQUIRE(root != nullptr);
    REQUIRE(root->items.size() == 10);

    ast::BinaryExpr* const p0 = as<ast::BinaryExpr>(root->items[0]);
    ast::BinaryExpr* const p0Right =
        p0 != nullptr ? as<ast::BinaryExpr>(p0->right) : nullptr;
    REQUIRE(p0 != nullptr);
    CHECK(p0->op == ast::InfixOp::add);
    REQUIRE(as<ast::IntegerLit>(p0->left) != nullptr);
    REQUIRE(p0Right != nullptr);
    CHECK(p0Right->op == ast::InfixOp::multiply);

    ast::BinaryExpr* const p1 = as<ast::BinaryExpr>(root->items[1]);
    ast::BinaryExpr* const p1Left =
        p1 != nullptr ? as<ast::BinaryExpr>(p1->left) : nullptr;
    REQUIRE(p1 != nullptr);
    CHECK(p1->op == ast::InfixOp::power);
    REQUIRE(p1Left != nullptr);
    CHECK(p1Left->op == ast::InfixOp::power);
    REQUIRE(as<ast::IntegerLit>(p1->right) != nullptr);

    ast::BinaryExpr* const p2 = as<ast::BinaryExpr>(root->items[2]);
    ast::BinaryExpr* const p2Right =
        p2 != nullptr ? as<ast::BinaryExpr>(p2->right) : nullptr;
    REQUIRE(p2 != nullptr);
    CHECK(p2->op == ast::InfixOp::concat);
    REQUIRE(as<ast::Identifier>(p2->left) != nullptr);
    REQUIRE(p2Right != nullptr);
    CHECK(p2Right->op == ast::InfixOp::concat);

    ast::BinaryExpr* const p3 = as<ast::BinaryExpr>(root->items[3]);
    ast::BinaryExpr* const p3Right =
        p3 != nullptr ? as<ast::BinaryExpr>(p3->right) : nullptr;
    REQUIRE(p3 != nullptr);
    CHECK(p3->op == ast::InfixOp::list_cons);
    REQUIRE(p3Right != nullptr);
    CHECK(p3Right->op == ast::InfixOp::list_cons);

    ast::BinaryExpr* const p4 = as<ast::BinaryExpr>(root->items[4]);
    ast::PrefixExpr* const p4Left =
        p4 != nullptr ? as<ast::PrefixExpr>(p4->left) : nullptr;
    REQUIRE(p4 != nullptr);
    CHECK(p4->op == ast::InfixOp::logical_and);
    REQUIRE(p4Left != nullptr);
    CHECK(p4Left->op == ast::PrefixOp::lognot);

    ast::BinaryExpr* const p5 = as<ast::BinaryExpr>(root->items[5]);
    ast::BinaryExpr* const p5Left =
        p5 != nullptr ? as<ast::BinaryExpr>(p5->left) : nullptr;
    REQUIRE(p5 != nullptr);
    CHECK(p5->op == ast::InfixOp::logical_or);
    REQUIRE(p5Left != nullptr);
    CHECK(p5Left->op == ast::InfixOp::logical_and);

    ast::BinaryExpr* const p6 = as<ast::BinaryExpr>(root->items[6]);
    ast::BinaryExpr* const p6Left =
        p6 != nullptr ? as<ast::BinaryExpr>(p6->left) : nullptr;
    ast::BinaryExpr* const p6LeftLeft =
        p6Left != nullptr ? as<ast::BinaryExpr>(p6Left->left) : nullptr;
    REQUIRE(p6 != nullptr);
    CHECK(p6->op == ast::InfixOp::lt);
    REQUIRE(p6Left != nullptr);
    CHECK(p6Left->op == ast::InfixOp::eq);
    REQUIRE(p6LeftLeft != nullptr);
    CHECK(p6LeftLeft->op == ast::InfixOp::add);

    ast::BinaryExpr* const p7 = as<ast::BinaryExpr>(root->items[7]);
    ast::GroupExpr* const p7Left =
        p7 != nullptr ? as<ast::GroupExpr>(p7->left) : nullptr;
    ast::BinaryExpr* const p7Inner =
        p7Left != nullptr ? as<ast::BinaryExpr>(p7Left->inner) : nullptr;
    REQUIRE(p7 != nullptr);
    CHECK(p7->op == ast::InfixOp::multiply);
    REQUIRE(p7Left != nullptr);
    REQUIRE(p7Inner != nullptr);
    CHECK(p7Inner->op == ast::InfixOp::add);

    ast::WhereExpr* const p8 = as<ast::WhereExpr>(root->items[8]);
    REQUIRE(p8 != nullptr);
    REQUIRE(as<ast::Identifier>(p8->subject) != nullptr);
    CHECK(p8->decls.empty());
    REQUIRE(p8->definitions.size() == 2);
    CHECK(p8->definitions[0]->name == "f");
    CHECK(p8->definitions[1]->name == "g");
    ast::BinaryExpr* const fby0 =
        as<ast::BinaryExpr>(p8->definitions[0]->value);
    ast::BinaryExpr* const fby0Right =
        fby0 != nullptr ? as<ast::BinaryExpr>(fby0->right) : nullptr;
    REQUIRE(fby0 != nullptr);
    CHECK(fby0->op == ast::InfixOp::fby);
    REQUIRE(fby0Right != nullptr);
    CHECK(fby0Right->op == ast::InfixOp::add);

    ast::WhereExpr* const p9 = as<ast::WhereExpr>(root->items[9]);
    REQUIRE(p9 != nullptr);
    REQUIRE(p9->decls.size() == 1);
    REQUIRE(p9->definitions.size() == 2);
    CHECK(p9->decls[0]->name == "w");
    REQUIRE(as<ast::IntegerLit>(p9->decls[0]->value) != nullptr);
    CHECK(p9->definitions[0]->name == "scale");
    REQUIRE(p9->definitions[0]->params.size() == 1);
    CHECK(p9->definitions[0]->params[0] == "x");
    ast::FunctionCall* const call =
        as<ast::FunctionCall>(p9->definitions[1]->value);
    REQUIRE(call != nullptr);
    CHECK(call->name == "scale");
    CHECK(call->args.size() == 1);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("plucid_grammar_test");
}
