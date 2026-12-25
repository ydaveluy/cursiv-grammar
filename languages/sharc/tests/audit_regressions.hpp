#pragma once
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "sharc/ast.hpp"
#include "sharc/generated/Sharc/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = sharc::generated::Sharc::createParser();

  namespace ast = sharc::ast;
  cursiv::test::expectCleanParse(*parser,
                                 ".var n = (1 + 2) * 3;\nr0 = n + 1;\n");

  // Analog Devices Programming Reference, tables 12-3 and 12-5:
  // averaging uses /2, and multiplier operands are data registers.
  for (const char* source :
       {"r0 = (r1 + r2) / 2;", "r3 = r3 * r4;", "R0 = R1 - R2 + CI - 1;"}) {
    cursiv::test::expectCleanParse(*parser, source, source);
  }
  for (const char* source :
       {"r0 = (r1 + r2) / r3;", "r3 = mr0f * r4;", "bit set astat r1;"}) {
    const auto invalid = parser->parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
  {
    // Programming reference rev2.4, Type18a example (pp9-66/9-67):
    // the final operand is an immediate mask, not a data register.
    const auto parsed =
        cursiv::test::expectCleanParse(*parser, "bit set mode2 0x00000070;");
    const auto* root = parsed.valueAs<ast::Program>();
    const auto* statement =
        root && root->statements.size() == 1 ? root->statements[0] : nullptr;
    const auto* misc =
        statement ? cursiv::ast_cast<ast::Misc>(statement->atom) : nullptr;
    CHECK(statement && statement->parent == root && misc &&
          misc->parent == statement && misc->raw == "bit set mode2 0x00000070");
  }
  const auto expressions = cursiv::test::expectCleanParse(
      *parser,
      ".SECTION program;\n.VAR p = 1 + 2 * 3;\n.VAR q = 1 ^ 2 | 3 & 4;\n"
      ".VAR n = ~1 + 2;\n.VAR bits = B#1010;\n.VAR f = 0.5r;\n"
      ".VAR ptr = ADDRESS(foo$bar);\n.ALIGN 1 << 3;\nIF EQ JUMP Target;\nR0 = "
      "ABS R1;\n");

  const auto* program = expressions.valueAs<ast::Program>();
  CHECK(program && program->statements.size() == 10);
  if (program && program->statements.size() == 10) {
    const auto* section =
        cursiv::ast_cast<ast::SectionDecl>(program->statements[0]->atom);
    CHECK(section && section->qualifier.empty() && section->name == "program");
    const auto value = [&](std::size_t index) -> ast::ValueExpr* {
      const auto* declaration =
          cursiv::ast_cast<ast::Declaration>(program->statements[index]->atom);
      return declaration && declaration->values.size() == 1
                 ? declaration->values[0]
                 : nullptr;
    };
    const auto* plus = cursiv::ast_cast<ast::BinaryExpr>(value(1));
    const auto* times =
        plus ? cursiv::ast_cast<ast::BinaryExpr>(plus->right) : nullptr;
    CHECK(plus && plus->op == ast::Operator::add && times &&
          times->op == ast::Operator::multiply);
    const auto* xorExpr = cursiv::ast_cast<ast::BinaryExpr>(value(2));
    const auto* orExpr =
        xorExpr ? cursiv::ast_cast<ast::BinaryExpr>(xorExpr->right) : nullptr;
    const auto* andExpr =
        orExpr ? cursiv::ast_cast<ast::BinaryExpr>(orExpr->right) : nullptr;
    CHECK(xorExpr && xorExpr->op == ast::Operator::bit_xor && orExpr &&
          orExpr->op == ast::Operator::bit_or && andExpr &&
          andExpr->op == ast::Operator::bit_and);
    const auto* unaryPlus = cursiv::ast_cast<ast::BinaryExpr>(value(3));
    CHECK(unaryPlus && cursiv::ast_cast<ast::BitNot>(unaryPlus->left));
    const auto* bits = cursiv::ast_cast<ast::NumberLit>(value(4));
    const auto* fraction = cursiv::ast_cast<ast::NumberLit>(value(5));
    const auto* address = cursiv::ast_cast<ast::AddrOf>(value(6));
    CHECK(bits && bits->value == "B#1010" && fraction &&
          fraction->value == "0.5r" && address && address->name == "foo$bar");
    const auto* directive =
        cursiv::ast_cast<ast::Directive>(program->statements[7]->atom);
    const auto* shift =
        directive && directive->values.size() == 1
            ? cursiv::ast_cast<ast::BinaryExpr>(directive->values[0])
            : nullptr;
    const auto* flow =
        cursiv::ast_cast<ast::FlowControl>(program->statements[8]->atom);
    const auto* compute =
        cursiv::ast_cast<ast::Compute>(program->statements[9]->atom);
    CHECK(shift && shift->op == ast::Operator::shift_left && flow &&
          flow->raw == "IF EQ JUMP Target" && compute &&
          compute->raw == "R0 = ABS R1");
  }
  // A conditional return or jump may stand alone, or take a compute with or
  // without ELSE.
  for (const std::string_view source :
       {"IF NE RTS;", "IF EQ RTS (DB, LR);", "IF EQ RTS, R1 = R2 + R3;",
        "IF EQ RTI, ELSE R1 = PASS R2;", "IF NE JUMP (M8, I8);",
        "IF NE CALL (PC, 4) (DB), R1 = PASS R2;"}) {
    const auto parsed = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* root = parsed.valueAs<ast::Program>();
    const auto* flow =
        root && root->statements.size() == 1
            ? cursiv::ast_cast<ast::FlowControl>(root->statements[0]->atom)
            : nullptr;
    CHECK(flow && !flow->raw.empty());
  }
  // Table 1-11 reserves exact, case-insensitive words, not their prefixes.
  for (const std::string_view name : {"r1_name", "r1.local", "r1$foo",
                                      "R1_Name", "R1.Local", "R1$Foo", ".r1"}) {
    const std::string label = std::string(name) + "_label";
    const std::string source = ".VAR " + std::string(name) + " = 1;\n" + label +
                               ": .VAR sink = " + std::string(name) + ";\n";
    const auto parsed = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* root = parsed.valueAs<ast::Program>();
    const auto* first =
        root && root->statements.size() == 2 ? root->statements[0] : nullptr;
    const auto* second =
        root && root->statements.size() == 2 ? root->statements[1] : nullptr;
    const auto* declared =
        first ? cursiv::ast_cast<ast::Declaration>(first->atom) : nullptr;
    const auto* referred =
        second ? cursiv::ast_cast<ast::Declaration>(second->atom) : nullptr;
    const auto* value =
        declared && declared->values.size() == 1
            ? cursiv::ast_cast<ast::NumberLit>(declared->values[0])
            : nullptr;
    const auto* reference =
        referred && referred->values.size() == 1
            ? cursiv::ast_cast<ast::NameRef>(referred->values[0])
            : nullptr;
    CHECK(parsed.cst().text() == source && first && second &&
          first->parent == root && second->parent == root && declared &&
          declared->parent == first && declared->names.size() == 1 &&
          declared->names[0] == name && value && value->value == "1" &&
          value->parent == declared && second->labels.size() == 1 &&
          second->labels[0] == label && referred &&
          referred->parent == second && referred->names.size() == 1 &&
          referred->names[0] == "sink" && reference &&
          reference->name == name && reference->parent == referred);
  }
  for (const std::string_view word :
       {"r1", "R1", "mr0f", "MR1B", "MRF", "LCNTR", "MODE1", "FLAG0_IN", "abs",
        "ADDRESS", ".ALIGN", "__DATE__"}) {
    for (const std::string& source :
         {".VAR " + std::string(word) + " = 1;", std::string(word) + ": NOP;",
          ".VAR sink = " + std::string(word) + ";"}) {
      const auto invalid = parser->parse(source, cursiv::kNoCancel);
      CHECK(!invalid.accepted || invalid.cst().recovered() ||
            !invalid.diagnostics.empty());
    }
  }
  {
    const char* source = "r0 = -1 + r1;";
    const auto invalid = parser->parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
}
}  // namespace audit_regressions
