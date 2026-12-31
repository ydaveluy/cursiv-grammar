#pragma once

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "vb6/ast.hpp"
namespace vb6_native_followup {
namespace ast = vb6::ast;
inline void run(const cursiv::Parser& parser) {
  const char* source =
      "Sub Test()\nOn Error GoTo Handler\n10 x = 12%\ny = 1!\nz = 1D-3\n"
      "ReDim a(1 To 4) As Long\nOpen \"sample\" As #fileHandle\nClose "
      "#fileHandle\nWidth #1, 10\n"
      "Debug.Print 1;2,3\nCall ReadExternal(obj.[Some Ident])\nResume "
      "10\nHandler:\nResume 0\nEnd Sub\n";
  const auto r = cursiv::test::expectCleanParse(parser, source);

  bool numericLabel = false, resumeZero = false, resumeLine = false,
       foreign = false, redim = false, integer = false, single = false,
       exponent = false, handle = false, semicolon = false, comma = false,
       defaultMode = false, width = false;
  for (const auto* node : r.nodes()) {
    if (const auto* n = cursiv::ast_cast<ast::LabelStmt>(node))
      numericLabel |= n->name == "10";
    if (const auto* n = cursiv::ast_cast<ast::ResumeStmt>(node)) {
      resumeZero |= n->label == "0";
      resumeLine |= n->label == "10";
    }
    if (const auto* n = cursiv::ast_cast<ast::MemberAccessExpr>(node))
      foreign |= n->name == "[Some Ident]";
    if (const auto* n = cursiv::ast_cast<ast::ReDimItem>(node))
      redim |= n->asType && n->asType->name == "Long" && n->bounds.size() == 1;
    if (const auto* n = cursiv::ast_cast<ast::IntLit>(node))
      integer |= n->text == "12%";
    if (const auto* n = cursiv::ast_cast<ast::FloatLit>(node)) {
      single |= n->text == "1!";
      exponent |= n->text == "1D-3";
    }
    if (const auto* n = cursiv::ast_cast<ast::FileNumberLit>(node))
      handle |= n->text == "#fileHandle";
    if (const auto* n = cursiv::ast_cast<ast::OpenStmt>(node))
      defaultMode |= !n->mode;
    if (const auto* n = cursiv::ast_cast<ast::WidthStmt>(node)) {
      const auto* file = cursiv::ast_cast<ast::FileNumberLit>(n->fileNumber);
      const auto* columns = cursiv::ast_cast<ast::IntLit>(n->width);
      width |= file && file->text == "#1" && columns && columns->text == "10";
    }
    if (const auto* n = cursiv::ast_cast<ast::Arg>(node)) {
      semicolon |= n->separatorBefore == ";";
      comma |= n->separatorBefore == ",";
    }
  }
  REQUIRE(numericLabel);
  REQUIRE(resumeZero);
  REQUIRE(resumeLine);
  REQUIRE(foreign);
  REQUIRE(redim);
  REQUIRE(integer);
  REQUIRE(single);
  REQUIRE(exponent);
  REQUIRE(handle);
  REQUIRE(semicolon);
  REQUIRE(comma);
  REQUIRE(defaultMode);
  REQUIRE(width);
  // A `!` is a type suffix unless a name is written against it.
  const char* bangs =
      "Sub Test()\nx! = 1\ny = f(x!, a! * 2) & x!\nIf x! Then y = x!.z\n"
      "For Each v! In c\nNext\ny = rs!field\ny = rs![a b]\nEnd Sub\n";
  const auto b = cursiv::test::expectCleanParse(parser, bangs);

  int suffixes = 0, entries = 0;
  for (const auto* node : b.nodes()) {
    if (const auto* n = cursiv::ast_cast<ast::NameExpr>(node))
      suffixes += n->typeChar == "!";
    if (const auto* n = cursiv::ast_cast<ast::DictionaryAccessExpr>(node))
      entries += n->name == "field" || n->name == "[a b]";
  }
  CHECK(suffixes == 7);
  CHECK(entries == 2);
  cursiv::test::expectCleanParse(
      parser,
      "Sub Test()\n#If DEBUG Then\nx=1\n#Else\nx=2\n#End If\nEnd Sub\n");
}
}  // namespace vb6_native_followup
