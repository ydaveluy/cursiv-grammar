// The grammar end to end: every corpus document under example/ parses (or
// fails exactly where its own name declares it will), and a few field
// values are read back out of the tree -- a converter that silently yields
// the wrong value passes every structural check alone.

#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "logo/CoreServices.hpp"
#include "logo/ast.hpp"

namespace {

namespace ast = logo::ast;

template <class T>
const T* as(const cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(n)
             : nullptr;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<logo::LogoCoreServices,
                                               logo::LogoSharedCoreServices,
                                               logo::install_core_module>();

  const std::string dir = CURSIV_EXAMPLE_DIR;

  // Every corpus document; `true` marks the one the corpus itself declares
  // as failing (a non-empty `.errors` sibling).
  const std::vector<std::pair<std::string, bool>> corpus = {
      {"example1.logo", false},
      {"example2.logo", false},
      {"example3.logo", false},
      {"example4.logo", false},
      {"expression.logo", false},
      {"flower.logo", false},
      {"fractal.logo", false},
      {"garden.logo", false},
      {"make.logo", false},
      {"octagon.logo", false},
      {"procedure1.logo", false},
      {"procedure2.logo", false},
      {"random.logo", false},
      {"recursive1.logo", false},
      {"repeat.logo", false},
      {"spiral.logo", false},
      {"spiral2.logo", false},
      {"tree.logo", false},
      {"tree2.logo", false},
      {"logo_fail_1.logo", false},
      {"logo_fail_2.logo", true},
      {"logo_feature_butfail.logo", false},
      // The native lexer rejects the malformed/unsupported text in this
      // quoted token list; preserve the corpus's error classification.
      {"logo_feature_butfail_2.logo", true},
  };

  std::vector<std::string> texts;
  texts.reserve(corpus.size());
  for (const auto& [name, wants_diagnostic] : corpus) {
    texts.push_back(cursiv::test::readFile(dir + "/" + name));
    const std::string& text = texts.back();
    CHECK(!text.empty());
    if (wants_diagnostic) {
      CHECK(!language.language.parser->parse(text, cursiv::kNoCancel)
                 .diagnostics.empty());
    } else {
      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, text, name);
      CHECK(as<ast::Program>(result.value) != nullptr);
    }
  }

  // example3.logo: `make "first_programmer "Ada_Lovelace` then
  // `print :first_programmer` -- the leading `"` is stripped from both
  // STRINGLITERAL reads, and the deref carries the plain name.
  {
    const std::string text = cursiv::test::readFile(dir + "/example3.logo");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& program = *as<ast::Program>(result.value);
    CHECK(program.lines.size() == 2);

    const auto& line0 = *as<ast::CommandLine>(program.lines[0]);
    CHECK(line0.commands.size() == 1);
    const auto& make = *as<ast::MakeCmd>(line0.commands[0]);
    CHECK(make.name == "first_programmer");
    CHECK(std::holds_alternative<std::string_view>(make.value));
    CHECK(std::get<std::string_view>(make.value) == "Ada_Lovelace");

    const auto& line1 = *as<ast::PrintLine>(program.lines[1]);
    CHECK(std::holds_alternative<ast::Expression*>(line1.value));
    const auto& deref =
        *as<ast::Deref>(std::get<ast::Expression*>(line1.value));
    CHECK(deref.name == "first_programmer");
  }

  // expression.logo: `print 2*3` -- the infix table and the operator
  // converters both read back the right shape and the right constant.
  {
    const std::string text = cursiv::test::readFile(dir + "/expression.logo");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& program = *as<ast::Program>(result.value);
    const auto& line1 = *as<ast::PrintLine>(program.lines[1]);
    const auto& bin =
        *as<ast::BinaryExpression>(std::get<ast::Expression*>(line1.value));
    CHECK(bin.op == ast::Op::multiply);
    CHECK(as<ast::NumberLiteral>(bin.left)->value == "2");
    CHECK(as<ast::NumberLiteral>(bin.right)->value == "3");
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "fd 123456789012345678901234567890\n");
    const auto* p = result.valueAs<ast::Program>();
    const auto* line =
        p && p->lines.size() == 1 ? as<ast::CommandLine>(p->lines[0]) : nullptr;
    const auto* forward = line && line->commands.size() == 1
                              ? as<ast::ForwardCmd>(line->commands[0])
                              : nullptr;
    const auto* number =
        forward ? as<ast::NumberLiteral>(forward->distance) : nullptr;

    CHECK(number && number->value == "123456789012345678901234567890");
  }
  // The blank lines of a procedure hold no line, wherever they are. In a list
  // of arguments, a sign after an argument goes on with it.
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "to a\n\nfd 1\n\nb 1 -2 3\nend\nto c cs\nend\nsetxy 1 -2\n");
    const auto* program = result.valueAs<ast::Program>();
    REQUIRE(program && program->lines.size() == 3);
    const auto* a = as<ast::ProcedureDeclaration>(program->lines[0]);
    const auto* c = as<ast::ProcedureDeclaration>(program->lines[1]);
    REQUIRE(a && a->body.size() == 2 && c && c->body.size() == 1);
    const auto* line = as<ast::CommandLine>(a->body[1]);
    const auto* call = line && line->commands.size() == 1
                           ? as<ast::ProcedureInvocation>(line->commands[0])
                           : nullptr;
    REQUIRE(call && call->args.size() == 2);
    const auto* difference = as<ast::BinaryExpression>(call->args[0]);
    CHECK(difference && difference->op == ast::Op::subtract);
    CHECK(as<ast::NumberLiteral>(call->args[1]) != nullptr);
    const auto* last = as<ast::CommandLine>(program->lines[2]);
    const auto* setxy = last ? as<ast::SetxyCmd>(last->commands[0]) : nullptr;
    CHECK(setxy && as<ast::NumberLiteral>(setxy->x) &&
          as<ast::SignExpression>(setxy->y));
  }
  for (const auto text : {"to repeat\nfd 1\nend\n", "end\n", "print :repeat\n",
                          "repeat 1+2 [fd 1]\n", "repeat -2 [fd 1]\n",
                          "print [λ]\n", "print [hi @]\n", "print [; hi ]\n"}) {
    const auto result =
        language.language.parser->parse(text, cursiv::kNoCancel);

    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto text :
       {"to repeatMore\nfd 1\nend\n", "repeat 2 [fd 1]\n",
        "print [one [two] :three + 2]\n", "print [; hi ]\nword]\n"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("logo_grammar_test");
}
