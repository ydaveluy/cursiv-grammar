#pragma once
#include <string>
#include <string_view>
#include <unordered_set>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "javacc/ast.hpp"
#include "unicode_input_cases.hpp"
namespace javacc_native_followup {
template <class Language>
void run(const Language& language) {
  namespace a = javacc::ast;
  unicode_input(language);

  constexpr std::string_view source =
      R"jj(options { TOKEN_EXTENDS = "base\n\12"; LOOKAHEAD = 1; }
PARSER_BEGIN(P)
class P {
  int x = 1_000;
  int [/* [ */] dimension;
  String s = "\12";
  void f() { object.<String>method(); if (a) if (b) x(); else y(); }
}
PARSER_END(P)
JAVACODE public void code() {}
private void S() : {} { <EOF> }
TOKEN : { <X: ["\n"-"\r", "é", "\377"]> }
)jj";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* root = result.template valueAs<a::JavaccInput>();
  CHECK(root);

  bool option = false, java = false, bnf = false, number = false,
       generic = false;
  bool dims = false, innerElse = false, outerElse = false, range = false,
       accent = false, octal = false;
  for (const auto* node : result.nodes()) {
    if (const auto* p = cursiv::ast_cast<a::OptionBinding>(node))
      if (const auto* text = std::get_if<std::string>(&p->value))
        option |= p->name == "TOKEN_EXTENDS" && *text == "base\n\n";
    if (const auto* p = cursiv::ast_cast<a::JavaCodeProduction>(node))
      java |= p->name == "code" && p->accessModifier == "public";
    if (const auto* p = cursiv::ast_cast<a::BnfProduction>(node))
      bnf |= p->name == "S" && p->accessModifier == "private";
    if (const auto* p = cursiv::ast_cast<a::IntLit>(node))
      number |= p->text == "1_000";
    if (const auto* p = cursiv::ast_cast<a::GenericMemberExpr>(node))
      generic |= p->field == "method" && p->typeArgs.size() == 1 &&
                 p->typeArgs[0]->parent == p;
    if (const auto* p = cursiv::ast_cast<a::ArrayType>(node))
      dims |= p->dims == 1;
    if (const auto* p = cursiv::ast_cast<a::IfStmt>(node)) {
      innerElse |= p->elseBranch && cursiv::ast_cast<a::IfStmt>(p->parent);
      outerElse |= !p->elseBranch && cursiv::ast_cast<a::IfStmt>(p->thenBranch);
    }
    if (const auto* p = cursiv::ast_cast<a::CharDescriptor>(node)) {
      range |= p->range && p->from == "\n" && p->to == "\r";
      accent |= !p->range && p->from == "é";
      octal |= !p->range && p->from == "ÿ";
    }
  }
  CHECK(option && java && bnf && number && generic && dims && innerElse &&
        outerElse && range && accent && octal);
  if (root && !result.cst().recovered()) {
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = true;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *root);
    CHECK(owned && seen.size() == result.nodes().size());
  }
  const auto jjt = cursiv::test::expectCleanParse(
      *language.language.parser,
      R"jjt(PARSER_BEGIN(P) class P {} PARSER_END(P) void S() #Node(")".equals("(")) : {} { <EOF> })jjt");
  bool argument = false;
  for (const auto* node : jjt.nodes())
    if (const auto* p = cursiv::ast_cast<a::NodeDescriptor>(node))
      argument |= p->args == R"jjt(")".equals("("))jjt";
  CHECK(argument);
  std::string many = "PARSER_BEGIN(P) class P { int ";
  for (int i = 0; i < 300; ++i) many += "[]";
  many += " dimension; } PARSER_END(P) void S():{} { <EOF> }";
  const auto large =
      cursiv::test::expectCleanParse(*language.language.parser, many);
  bool exact = false;
  for (const auto* node : large.nodes())
    if (const auto* p = cursiv::ast_cast<a::ArrayType>(node))
      exact |= p->dims == 300;
  CHECK(exact);
  struct Invalid {
    const char* source;
    const char* code;
  };
  for (
      const auto& c :
      {Invalid{
           R"jj(PARSER_BEGIN(P) class P {} PARSER_END(P) TOKEN:{<X:["ab"]>} void S():{}{<EOF>})jj",
           "javacc.character"},
       Invalid{
           R"jj(PARSER_BEGIN(P) class P {} PARSER_END(P) TOKEN:{<X:["a"-""]>} void S():{}{<EOF>})jj",
           "javacc.character"},
       Invalid{
           R"jj(PARSER_BEGIN(P) class P {} PARSER_END(P) TOKEN:{<X:["😀"]>} void S():{}{<EOF>})jj",
           "javacc.character"},
       Invalid{
           R"jj(PARSER_BEGIN(P) class P {} PARSER_END(P) TOKEN:{<X:["z"-"a"]>} void S():{}{<EOF>})jj",
           "javacc.character-order"},
       Invalid{"options{LOOKAHEAD=2147483648;} PARSER_BEGIN(P)class P{} "
               "PARSER_END(P)void S():{}{<EOF>}",
               "javacc.integer-range"},
       Invalid{"PARSER_BEGIN(P)class P{}PARSER_END(P)void "
               "S():{}{LOOKAHEAD(2147483648)<EOF>}",
               "javacc.integer-range"},
       Invalid{"PARSER_BEGIN(P)class P{}PARSER_END(P)void S():{}{try{<EOF>}}",
               "javacc.try-handler"}}) {
    const auto validation =
        cursiv::test::validationHelper(language.language, c.source);
    CHECK(validation.document->parseResult.accepted &&
          !validation.document->parseResult.cst().recovered() &&
          validation.diagnostics.size() == 1 &&
          validation.diagnostics[0].code == c.code);
  }
  for (
      const auto bad :
      {"anything{LOOKAHEAD=1;} PARSER_BEGIN(P)class P{}PARSER_END(P)void "
       "S():{}{<EOF>}",
       "PARSER_BEGIN(P)class P{int 😀;}PARSER_END(P)void S():{}{<EOF>}",
       "PARSER_BEGIN(P)class P{int null;}PARSER_END(P)void S():{}{<EOF>}",
       R"jj(PARSER_BEGIN(P)class P{String s="\u1";}PARSER_END(P)void S():{}{<EOF>})jj",
       "options{LOOKAHEAD=9223372036854775808;}PARSER_BEGIN(P)class "
       "P{}PARSER_END(P)void S():{}{<EOF>}"}) {
    const auto r = cursiv::parseDocumentText(language.language, kUri, bad,
                                             cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
}
}  // namespace javacc_native_followup
