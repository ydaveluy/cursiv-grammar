#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "nasm/ast.hpp"

namespace nasm_lexical {
namespace ast = nasm::ast;

inline void parents(const auto& services, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    const bool unseen = seen.insert(&node).second;
    CHECK(unseen);
    if (!unseen) return;
    services.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          CHECK(child.parent == &node);
          CHECK(parsed.cst().contains(node.cstNodeId, child.cstNodeId));
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(seen.size() == parsed.nodes().size());
}
inline void run(const auto& services) {
  const std::string source =
      "bits 64\n$eax equ 7\n$face equ 8\n$rax: dd $eax,$face,$0face\n"
      "mov eax,$eax\ndq $rax,$$,$\n";
  const auto parsed = cursiv::test::expectCleanParse(*services.parser, source);

  parents(services, parsed);
  const auto* root = cursiv::ast_cast<ast::Program>(parsed.value);
  REQUIRE(root);
  REQUIRE(root->lines.size() == 6);
  const auto* eax = cursiv::ast_cast<ast::EquDecl>(root->lines[1]->stmt);
  const auto* face = cursiv::ast_cast<ast::EquDecl>(root->lines[2]->stmt);
  const auto* data = cursiv::ast_cast<ast::DataDecl>(root->lines[3]->stmt);
  const auto* instruction =
      cursiv::ast_cast<ast::Instruction>(root->lines[4]->stmt);
  const auto* last = cursiv::ast_cast<ast::DataDecl>(root->lines[5]->stmt);
  REQUIRE(eax);
  CHECK(eax->label == "eax");
  REQUIRE(face);
  CHECK(face->label == "face");
  CHECK(root->lines[3]->label == "rax");
  REQUIRE(data);
  REQUIRE(data->values.size() == 3);
  REQUIRE(instruction);
  REQUIRE(instruction->operands.size() == 2);
  REQUIRE(last);
  REQUIRE(last->values.size() == 3);
  const auto* a = cursiv::ast_cast<ast::NameRef>(data->values[0]->atom);
  const auto* b = cursiv::ast_cast<ast::NameRef>(data->values[1]->atom);
  const auto* hex = cursiv::ast_cast<ast::IntegerLit>(data->values[2]->atom);
  const auto* reg =
      cursiv::ast_cast<ast::RegisterRef>(instruction->operands[0]->value);
  const auto* symbol =
      cursiv::ast_cast<ast::NameRef>(instruction->operands[1]->value);
  const auto* rax = cursiv::ast_cast<ast::NameRef>(last->values[0]->atom);
  const auto* section =
      cursiv::ast_cast<ast::DollarExpr>(last->values[1]->atom);
  const auto* here = cursiv::ast_cast<ast::DollarExpr>(last->values[2]->atom);
  REQUIRE(a);
  CHECK(a->name == "eax");
  REQUIRE(b);
  CHECK(b->name == "face");
  REQUIRE(hex);
  CHECK(hex->text == "$0face");
  REQUIRE(reg);
  CHECK(reg->name == "eax");
  REQUIRE(symbol);
  CHECK(symbol->name == "eax");
  REQUIRE(rax);
  CHECK(rax->name == "rax");
  REQUIRE(section);
  REQUIRE(section->section);
  REQUIRE(here);
  REQUIRE(!here->section);

  for (const char* literal :
       {"200t", "200T", "0t200", "0T200", "0c8x", "0C8X", "$0c8"}) {
    const std::string text = std::string("dd ") + literal + "\n";
    const auto result = cursiv::test::expectCleanParse(*services.parser, text);
    unsigned exact = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<ast::IntegerLit>(node)) {
        CHECK(value->text == literal);
        ++exact;
      }
    }

    CHECK(exact == 1);
    parents(services, result);
  }
  for (const char* literal :
       {"1e2", "1E-2", "1_000e+2", "$0f.fp2", "1e+", "1e-", "1e", "1e_", "1e+_",
        "1e-_", "0x1p+", "0x1p-", "0x1p_"}) {
    const std::string text = std::string("dq ") + literal + "\n";
    const auto result = cursiv::test::expectCleanParse(*services.parser, text);
    unsigned exact = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<ast::FloatLit>(node)) {
        CHECK(value->text == literal);
        ++exact;
      }
    }

    CHECK(exact == 1);
    parents(services, result);
  }
  for (const char* text : {"dd $1g\n", "dd 0t2a\n", "dq 1e+z\n", "dq 1e-z\n",
                           "dq 0x1p+z\n", "dq 0x1p\n"}) {
    const auto result = services.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace nasm_lexical
