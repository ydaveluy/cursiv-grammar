#pragma once
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "rexx/ast.hpp"

inline void rexx_native_regressions(const auto& language) {
  namespace ast = rexx::ast;

  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "drop x\nfoo\noptions\n'start':\nsay 1.2.3\nsay 1e2\nsay ''x\nsay ''b\n");

  const auto* root = result.template valueAs<ast::Block>();
  CHECK(root && root->body.size() == 8);
  if (root && root->body.size() == 8) {
    const auto* drop = cursiv::ast_cast<ast::DropStmt>(root->body[0]);
    const auto* command = cursiv::ast_cast<ast::CommandStmt>(root->body[1]);
    const auto* options = cursiv::ast_cast<ast::OptionsStmt>(root->body[2]);
    const auto* label = cursiv::ast_cast<ast::Label>(root->body[3]);
    const auto* symbolSay = cursiv::ast_cast<ast::SayStmt>(root->body[4]);
    const auto* symbol =
        symbolSay ? cursiv::ast_cast<ast::NameRef>(symbolSay->value) : nullptr;
    const auto* numberSay = cursiv::ast_cast<ast::SayStmt>(root->body[5]);
    const auto* number =
        numberSay ? cursiv::ast_cast<ast::NumberLit>(numberSay->value)
                  : nullptr;
    const auto* hexSay = cursiv::ast_cast<ast::SayStmt>(root->body[6]);
    const auto* binarySay = cursiv::ast_cast<ast::SayStmt>(root->body[7]);
    CHECK(drop && drop->vars.size() == 1 && drop->vars[0]->name == "x" &&
          command && options && !options->value && label &&
          label->name == "start");
    CHECK(symbol && symbol->name == "1.2.3" && number &&
          number->text == "1e2" && hexSay &&
          cursiv::ast_cast<ast::HexLit>(hexSay->value) && binarySay &&
          cursiv::ast_cast<ast::BinaryLit>(binarySay->value));
  }
  for (const char* source :
       {"say length ('x')\n", "say length/* c */('x')\n",
        "say length/*outer /* inner */ tail*/('x')\n",
        "say length/* c *//**/('x')\n", "say 'length'/*c*/('x')\n"}) {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* block = parsed.template valueAs<ast::Block>();
    const auto* say = block && block->body.size() == 1
                          ? cursiv::ast_cast<ast::SayStmt>(block->body[0])
                          : nullptr;
    const bool commentCall =
        std::string_view(source).find("/*") != std::string_view::npos;
    const auto* call = say ? cursiv::ast_cast<ast::Call>(say->value) : nullptr;
    const auto* concat =
        say ? cursiv::ast_cast<ast::Concat>(say->value) : nullptr;
    CHECK(commentCall
              ? (call && call->name == "length" && call->args.size() == 1)
              : (concat && concat->blank &&
                 cursiv::ast_cast<ast::ParenExpr>(concat->right)));
  }
  for (const char* source :
       {"say 'a'/*c*/'b'\n", "say 'a' /*c*/'b'\n", "say 'a'/*c*/ 'b'\n"}) {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* block = parsed.template valueAs<ast::Block>();
    const auto* say = block && block->body.size() == 1
                          ? cursiv::ast_cast<ast::SayStmt>(block->body[0])
                          : nullptr;
    const auto* concat =
        say ? cursiv::ast_cast<ast::Concat>(say->value) : nullptr;
    CHECK(concat && concat->blank == (std::string_view(source).find(" ", 4) !=
                                      std::string_view::npos));
  }
  for (const char* source :
       {"say 1 ^= 2\n", "say ~0\n", "say '1'xylophone\n"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  // `x` and `b` belong to a string only next to its quote and as a whole
  // symbol.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "say \"it''s \"\"it\"\"\"\nsay '1f'x\nsay '01'b\nsay '1f'xy\n"
        "say '1f' x\n");
    const auto* block = parsed.template valueAs<ast::Block>();
    REQUIRE(block);
    REQUIRE(block->body.size() == 5);
    const ast::Expr* said[5] = {};
    for (std::size_t i = 0; i != 5; ++i) {
      const auto* say = cursiv::ast_cast<ast::SayStmt>(block->body[i]);
      REQUIRE(say);
      said[i] = say->value;
    }
    const auto* text = cursiv::ast_cast<ast::StringLit>(said[0]);
    const auto* hex = cursiv::ast_cast<ast::HexLit>(said[1]);
    const auto* binary = cursiv::ast_cast<ast::BinaryLit>(said[2]);
    const auto* abuttal = cursiv::ast_cast<ast::Concat>(said[3]);
    const auto* blank = cursiv::ast_cast<ast::Concat>(said[4]);
    CHECK(text && text->value == "it''s \"it\"");
    CHECK(hex && hex->text == "'1f'x" && binary && binary->text == "'01'b");
    CHECK(abuttal && !abuttal->blank &&
          cursiv::ast_cast<ast::StringLit>(abuttal->left));
    CHECK(blank && blank->blank &&
          cursiv::ast_cast<ast::StringLit>(blank->left));
  }
  // ELSE goes with the IF before it, unless it opens an assignment or a label.
  // A symbol and a lone `=` always assign. A keyword inside a clause is a
  // symbol.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "if a then b\nelse(c)\nif a then b = 1\n\nelse d = 2\n"
        "if a then b\nelse = 3\nif a then b\nelse: x == 4\n"
        "do i = 5\nend\ndo i == 5\nend\n"
        "if a then b else c\nx = say 4\nx = ; x = 5");
    const auto* block = parsed.template valueAs<ast::Block>();
    REQUIRE(block);
    REQUIRE(block->body.size() == 13);
    const ast::IfStmt* tests[5] = {};
    for (std::size_t i = 0; i != 5; ++i) {
      constexpr std::size_t at[] = {0, 1, 2, 4, 9};
      tests[i] = cursiv::ast_cast<ast::IfStmt>(block->body[at[i]]);
      REQUIRE(tests[i]);
    }
    const auto* command =
        cursiv::ast_cast<ast::CommandStmt>(tests[0]->elseBranch);
    const auto* branch =
        cursiv::ast_cast<ast::Assignment>(tests[1]->elseBranch);
    const auto* assigned = cursiv::ast_cast<ast::Assignment>(block->body[3]);
    const auto* label = cursiv::ast_cast<ast::Label>(block->body[5]);
    const auto* compared = cursiv::ast_cast<ast::CommandStmt>(block->body[6]);
    const auto* counted = cursiv::ast_cast<ast::DoStmt>(block->body[7]);
    const auto* repeated = cursiv::ast_cast<ast::DoStmt>(block->body[8]);
    CHECK(command && cursiv::ast_cast<ast::ParenExpr>(command->value));
    CHECK(branch && branch->target == "d");
    CHECK(!tests[2]->elseBranch && assigned && assigned->target == "else");
    CHECK(!tests[3]->elseBranch && label && label->name == "else");
    const auto* equal =
        compared ? cursiv::ast_cast<ast::BinExpr>(compared->value) : nullptr;
    CHECK(equal && equal->op == ast::Op::SEq);
    CHECK(counted && counted->counter && !counted->repeatExpr);
    CHECK(repeated && !repeated->counter && repeated->repeatExpr);
    const auto* words =
        cursiv::ast_cast<ast::CommandStmt>(tests[4]->thenBranch);
    CHECK(!tests[4]->elseBranch && words &&
          cursiv::ast_cast<ast::Concat>(words->value));
    const ast::Expr* values[3] = {};
    for (std::size_t i = 0; i != 3; ++i) {
      const auto* set = cursiv::ast_cast<ast::Assignment>(block->body[10 + i]);
      REQUIRE(set);
      values[i] = set->value;
    }
    const auto* said = cursiv::ast_cast<ast::Concat>(values[0]);
    const auto* symbol =
        said ? cursiv::ast_cast<ast::NameRef>(said->left) : nullptr;
    CHECK(symbol && symbol->name == "say");
    CHECK(!values[1] && cursiv::ast_cast<ast::NumberLit>(values[2]));
  }
  // Past the first `=`, `=` compares. A quoted label may follow a value.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "x = a = b\nx = 1 'lab': (a) = b\n");
    const auto* block = parsed.template valueAs<ast::Block>();
    REQUIRE(block);
    REQUIRE(block->body.size() == 4);
    const auto* first = cursiv::ast_cast<ast::Assignment>(block->body[0]);
    const auto* second = cursiv::ast_cast<ast::Assignment>(block->body[1]);
    const auto* label = cursiv::ast_cast<ast::Label>(block->body[2]);
    const auto* command = cursiv::ast_cast<ast::CommandStmt>(block->body[3]);
    CHECK(first && cursiv::ast_cast<ast::BinExpr>(first->value));
    CHECK(second && cursiv::ast_cast<ast::NumberLit>(second->value));
    CHECK(label && label->name == "lab");
    CHECK(command && cursiv::ast_cast<ast::BinExpr>(command->value));
  }
  // An include that the clause goes on behind is a comment.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "x = /* %include f */ 's'\nx = /* %include f */ do\n"
        "x = /* %include f */\nx = a /* %include f */ b\n"
        "say /* %include f */ 3 /* %include f */ /* c */\n"
        "/* %include f */ nop /* %include f */");
    const auto* block = parsed.template valueAs<ast::Block>();
    REQUIRE(block);
    REQUIRE(block->body.size() == 10);
    const auto* text = cursiv::ast_cast<ast::Assignment>(block->body[0]);
    const auto* symbol = cursiv::ast_cast<ast::Assignment>(block->body[1]);
    const auto* empty = cursiv::ast_cast<ast::Assignment>(block->body[2]);
    CHECK(text && cursiv::ast_cast<ast::StringLit>(text->value));
    CHECK(symbol && cursiv::ast_cast<ast::NameRef>(symbol->value));
    CHECK(empty && !empty->value &&
          cursiv::ast_cast<ast::IncludeStmt>(block->body[3]));
    const auto* words = cursiv::ast_cast<ast::Assignment>(block->body[4]);
    const auto* say = cursiv::ast_cast<ast::SayStmt>(block->body[5]);
    CHECK(words && cursiv::ast_cast<ast::Concat>(words->value));
    CHECK(say && cursiv::ast_cast<ast::NumberLit>(say->value));
    for (const std::size_t i : {6, 7, 9})
      CHECK(cursiv::ast_cast<ast::IncludeStmt>(block->body[i]));
  }
  // A keyword before `:` or a lone `=` is a name. Labels may stand between the
  // clauses of a SELECT.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "do\na end\nend: b\nend = 1\nend\n"
        "select\none: when a then b end\nwhen:\nwhen c then d\n"
        "two: otherwise e\nend: f\nend\n"
        "select\nwhen a then b\nend:\nend\narg = 3\npull = 4\n");
    const auto* block = parsed.template valueAs<ast::Block>();
    REQUIRE(block);
    REQUIRE(block->body.size() == 5);
    const auto* loop = cursiv::ast_cast<ast::DoStmt>(block->body[0]);
    const auto* select = cursiv::ast_cast<ast::SelectStmt>(block->body[1]);
    const auto* last = cursiv::ast_cast<ast::SelectStmt>(block->body[2]);
    REQUIRE(loop && select && last);
    REQUIRE(loop->body && loop->body->body.size() == 4);
    const auto* label = cursiv::ast_cast<ast::Label>(loop->body->body[1]);
    const auto* set = cursiv::ast_cast<ast::Assignment>(loop->body->body[3]);
    CHECK(label && label->name == "end" && set && set->target == "end");
    REQUIRE(select->whens.size() == 2 && select->labels.size() == 3);
    CHECK(select->labels[0]->name == "one" &&
          select->labels[1]->name == "when" &&
          select->labels[2]->name == "two");
    CHECK(select->otherwiseBody && select->otherwiseBody->body.size() == 3);
    CHECK(last->whens.size() == 1 && last->labels.size() == 1);
    for (const std::size_t i : {3, 4})
      CHECK(cursiv::ast_cast<ast::Assignment>(block->body[i]));
  }
  cursiv::test::expectCleanParse(*language.language.parser,
                                 "if a then b\nelse lab: c\n");
  cursiv::test::expectCleanParse(*language.language.parser,
                                 "do i = to(3) to total\nend i\n");
  cursiv::test::expectCleanParse(*language.language.parser, "x = to 3\n");
  const char* invalid[] = {
      "if a then b\nelse\n",
      "if a then b\nelse == 3\n",
      "if a then nop else nop\n",
      "nop say 1\n",
      "do\nnop end\n",
      "do i = to 3\nend\n",
      "do i = by 3\nend\n",
      "do i = for 3\nend\n",
      "do i = while 3\nend\n",
      "do i = until 3\nend\n",
      "select\nwhen a then nop when b then c\nend\n",
      "binary_bad1 = '0 1 0 1'b\n",
      "binary_bad2 = \"1 0 1 0\"B\n",
      "binary_bad3 = \"10 10\"b\n",
      "binary_bad4 = '10 10'B\n",
      "binary_bad5 = \"0 101\"b\n",
      "binary_bad6 = '0 101'B\n",
      "binary_bad7 = '1 1'b\n",
      "binary_bad8 = '1 11'b\n",
      "binary_bad9 = '11 11'b\n",
      "binary_bad10 = '1111 1'b\n",
      "binary_bad11 = '111 111'b\n",
      "binary_bad12 = '1111 111'b\n",
      "binary_bad13 = '11 1111 11'b\n",
      "binary_bad14 = '11 1111 111'b\n",
      "binary_bad15 = '1 1111 1111 1'b\n",
      "hex_bad1  = ' de af'x\n",
      "hex_bad2  = \"de af \"X\n",
      "hex_bad3  = \"d e af\"x\n",
      "hex_bad4  = 'de a f'X\n",
      "hex_bad5  = \"hi mom!\"x\t/* Not a hex string - invalid characters */\n",
      "say 'C1\"x\n",
      "say ' C1 'x\n"};
  for (const char* source : invalid) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  int index = 0;
  for (const char* source :
       {"1.2.3 = 4\n", "do i = 1 to 2\nend j\n", "do\nend i\n"}) {
    auto doc = language.shared->documentFactory->fromString(
        source, "file:///native-rexx/" + std::to_string(index++) + ".rex",
        cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
}
