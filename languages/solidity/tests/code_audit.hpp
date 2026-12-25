#pragma once

#include <functional>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/workspace/Document.hpp"
#include "solidity/CoreServices.hpp"
#include "solidity/generated/Solidity/Module.hpp"

namespace code_audit {
namespace ast = solidity::ast;
inline void run() {
  const auto parser = solidity::generated::Solidity::createParser();
  auto reflection = solidity::generated::Solidity::createAstReflection();

  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "contract C { ufixed8x1 a; fixed8x0 b; ufixed128x0 c; uint7 d; bytes33 "
        "e; }");
    const auto* unit = result.valueAs<ast::SourceUnit>();
    const auto* contract =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<ast::ContractDefinition>(unit->items[0])
            : nullptr;
    CHECK(contract && contract->body.size() == 5);
    const std::string_view expected[] = {"ufixed8x1", "fixed8x0", "ufixed128x0",
                                         "uint7", "bytes33"};
    if (contract && contract->body.size() == 5) {
      for (unsigned i = 0; i < 5; ++i) {
        const auto* variable =
            cursiv::ast_cast<ast::StateVariableDeclaration>(contract->body[i]);
        const auto* type =
            variable ? cursiv::ast_cast<ast::ElementaryType>(variable->type)
                     : nullptr;
        const auto* named =
            variable ? cursiv::ast_cast<ast::NamedType>(variable->type)
                     : nullptr;
        CHECK(variable && variable->parent == contract &&
              (i < 3 ? type && type->parent == variable &&
                           type->text == expected[i]
                     : named && named->parent == variable &&
                           named->path == expected[i]));
      }
    }
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "contract B {} contract C layout at 1 + 2 * 3 is B {} contract D is B "
        "layout at 42 {}");
    const auto* unit = result.valueAs<ast::SourceUnit>();
    CHECK(unit && unit->items.size() == 3);
    if (unit && unit->items.size() == 3) {
      for (unsigned i = 1; i < 3; ++i) {
        const auto* contract =
            cursiv::ast_cast<ast::ContractDefinition>(unit->items[i]);
        CHECK(contract && contract->baseContracts.size() == 1 &&
              contract->baseContracts[0]->name == "B" &&
              contract->storageLayouts.size() == 1);
        if (!contract || contract->storageLayouts.size() != 1) continue;
        const auto* layout = contract->storageLayouts[0];
        CHECK(layout && layout->parent == contract && layout->baseSlot &&
              layout->baseSlot->parent == layout);
        if (i == 1 && layout) {
          const auto* add = cursiv::ast_cast<ast::BinaryExpr>(layout->baseSlot);
          const auto* multiply =
              add ? cursiv::ast_cast<ast::BinaryExpr>(add->right) : nullptr;
          const auto* one =
              add ? cursiv::ast_cast<ast::NumberLit>(add->left) : nullptr;
          CHECK(add && add->op == "+" && multiply && multiply->op == "*" &&
                one && one->text == "1" && multiply->parent == add);
        }
      }
    }
  }
  {
    const std::string source =
        "contract C { uint constant A = 1e+2; uint constant B = .2E+3; string "
        "constant S = \"a\\\r\nb\"; }";
    const auto result = cursiv::test::expectCleanParse(*parser, source);
    const auto* unit = result.valueAs<ast::SourceUnit>();
    const auto* contract =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<ast::ContractDefinition>(unit->items[0])
            : nullptr;
    CHECK(contract && contract->body.size() == 3);
    if (contract && contract->body.size() == 3) {
      for (unsigned i = 0; i < 2; ++i) {
        const auto* variable =
            cursiv::ast_cast<ast::StateVariableDeclaration>(contract->body[i]);
        const auto* number =
            variable ? cursiv::ast_cast<ast::NumberLit>(variable->initialValue)
                     : nullptr;
        CHECK(number && number->text == (i == 0 ? "1e+2" : ".2E+3") &&
              number->parent == variable);
      }
      const auto* variable =
          cursiv::ast_cast<ast::StateVariableDeclaration>(contract->body[2]);
      const auto* string =
          variable ? cursiv::ast_cast<ast::StringLit>(variable->initialValue)
                   : nullptr;
      CHECK(string && string->pieces.size() == 1 &&
            string->pieces[0] == "\"a\\\r\nb\"");
    }
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "contract C { function f(bytes calldata a) external { a[:]; a[1:]; "
        "a[:2]; a[1:2]; } }");
    const auto* unit = result.valueAs<ast::SourceUnit>();
    const auto* contract =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<ast::ContractDefinition>(unit->items[0])
            : nullptr;
    const auto* function =
        contract && contract->body.size() == 1
            ? cursiv::ast_cast<ast::FunctionDefinition>(contract->body[0])
            : nullptr;
    const auto* block =
        function ? cursiv::ast_cast<ast::Block>(function->body) : nullptr;
    CHECK(block && block->statements.size() == 4);
    if (block && block->statements.size() == 4) {
      for (unsigned i = 0; i < 4; ++i) {
        const auto* statement =
            cursiv::ast_cast<ast::ExpressionStatement>(block->statements[i]);
        const auto* range =
            statement ? cursiv::ast_cast<ast::IndexRangeExpr>(statement->value)
                      : nullptr;
        CHECK(range && range->start && range->end &&
              range->start->parent == range && range->end->parent == range);
        if (!range) continue;
        CHECK((cursiv::ast_cast<ast::EmptyExpr>(range->start) != nullptr) ==
              (i % 2 == 0));
        CHECK((cursiv::ast_cast<ast::EmptyExpr>(range->end) != nullptr) ==
              (i < 2));
      }
    }
  }
  {
    const std::string source =
        "contract C { function f() public pure { assembly 'evmasm' { let x := "
        "1 } assembly \"\\x65vmasm\" (\"memory-safe\") { pop(1) } } }";
    const auto result = cursiv::test::expectCleanParse(*parser, source);
    const auto* unit = result.valueAs<ast::SourceUnit>();
    const auto* contract =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<ast::ContractDefinition>(unit->items[0])
            : nullptr;
    const auto* function =
        contract && contract->body.size() == 1
            ? cursiv::ast_cast<ast::FunctionDefinition>(contract->body[0])
            : nullptr;
    const auto* block =
        function ? cursiv::ast_cast<ast::Block>(function->body) : nullptr;
    CHECK(block && block->statements.size() == 2);
    if (block && block->statements.size() == 2) {
      const auto* a = cursiv::ast_cast<ast::AssemblyStmt>(block->statements[0]);
      const auto* b = cursiv::ast_cast<ast::AssemblyStmt>(block->statements[1]);
      CHECK(a && a->dialect == "'evmasm'" && a->parent == block);
      CHECK(b && b->dialect == "\"\\x65vmasm\"" && b->flags.size() == 1 &&
            b->flags[0] == "\"memory-safe\"");
    }
  }
  {
    auto language = cursiv::createLanguage<solidity::SolidityCoreServices,
                                           solidity::SoliditySharedCoreServices,
                                           solidity::install_core_module>();
    const std::string source =
        "uint constant M; type T is T; contract C layout at 1 layout at 2 { "
        "address view a; "
        "uint constant c = 1__2; function f() public { []; assembly \"other\" "
        "{} } }";
    cursiv::Document document(
        cursiv::TextDocument::create("memory:solidity", "solidity", 0, source));
    document.parseResult = cursiv::test::expectCleanParse(*parser, source);
    unsigned errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, document, source);
    std::function<void(const cursiv::AstNode&)> visit =
        [&](const cursiv::AstNode& node) {
          if (const auto* n =
                  cursiv::ast_cast<ast::ConstantVariableDeclaration>(&node))
            language.language.validator->checkConstant(*n, accept);
          if (const auto* n = cursiv::ast_cast<ast::AssemblyStmt>(&node))
            language.language.validator->checkAssembly(*n, accept);
          if (const auto* n = cursiv::ast_cast<ast::ElementaryType>(&node))
            language.language.validator->checkType(*n, accept);
          if (const auto* n =
                  cursiv::ast_cast<ast::UserDefinedValueTypeDefinition>(&node))
            language.language.validator->checkValueType(*n, accept);
          if (const auto* n = cursiv::ast_cast<ast::InlineArrayExpr>(&node))
            language.language.validator->checkArray(*n, accept);
          if (const auto* n = cursiv::ast_cast<ast::NumberLit>(&node))
            language.language.validator->checkNumber(*n, accept);
          if (const auto* n = cursiv::ast_cast<ast::ContractDefinition>(&node))
            language.language.validator->checkContract(*n, accept);
          reflection->visitProperties(
              node, [&](std::string_view, std::uint32_t,
                        cursiv::AstNode& child) { visit(child); });
        };
    if (document.parseResult.value) visit(*document.parseResult.value);
    CHECK(errors == 7);
  }
}
}  // namespace code_audit
