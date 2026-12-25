#pragma once
#include <algorithm>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace abb_tests {
template <class Language>
bool parents(const Language& language, const cursiv::ParseResult& result) {
  if (!result.value || result.value->parent) return false;
  bool valid = true;
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) -> void {
    if (!seen.insert(&node).second) {
      valid = false;
      return;
    }
    language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          valid &= child.parent == &node &&
                   result.cst().contains(node.cstNodeId, child.cstNodeId);
          self(self, child);
        });
  };
  visit(visit, *result.value);
  return valid && seen.size() == result.nodes().size();
}

template <class Language>
void nativeRegressions(const Language& language) {
  namespace ast = abb::ast;
  const std::string source = R"RAPID(MODULE Native(SYSMODULE,NOSTEPIN)
RECORD Pair
  num a;
  string b;
ENDRECORD
VAR string msg:="hello world";
VAR num raw:=1e400;
FUNC num f(VAR num x,\bool y)
  RETURN x;
ENDFUNC
PROC p()
  VAR num temp:=1;
  IF temp THEN
    temp:=2;
  ELSEIF temp THEN
    WHILE temp DO Stop; ENDWHILE
  ELSE
    RETURN;
  ENDIF
  MoveL pose,v100,z10,tool0\WObj:=wobj0;
  TPWrite msg;
ENDPROC
ENDMODULE)RAPID";
  const auto result = cursiv::test::expectCleanParse(*language.parser, source);

  REQUIRE(parents(language, result));
  const auto* module = cursiv::ast_cast<ast::Module>(result.value);
  REQUIRE(module);
  REQUIRE(module->options.size() == 2);
  CHECK(module->options[0] == "SYSMODULE");
  CHECK(module->options[1] == "NOSTEPIN");
  REQUIRE(module->records.size() == 1);
  REQUIRE(module->declarations.size() == 2);
  REQUIRE(module->functions.size() == 1);
  REQUIRE(module->procedures.size() == 1);
  const auto* record = module->records[0];
  CHECK(record->name == "Pair");
  REQUIRE(record->fields.size() == 2);
  CHECK(record->fields[0]->type == "num");
  CHECK(record->fields[0]->name == "a");
  CHECK(record->fields[1]->type == "string");
  CHECK(record->fields[1]->name == "b");
  const auto& message = module->declarations[0]->value;
  const auto* text = cursiv::ast_cast<ast::StringLiteral>(message);
  const auto& raw = module->declarations[1]->value;
  const auto* number = cursiv::ast_cast<ast::FloatLiteral>(raw);
  REQUIRE(text);
  CHECK(text->value == "hello world");
  REQUIRE(number);
  CHECK(number->text == "1e400");
  const auto* function = module->functions[0];
  CHECK(function->name == "f");
  CHECK(function->returnType == "num");
  REQUIRE(function->parameters.size() == 2);
  REQUIRE(function->statements.size() == 1);
  CHECK(function->parameters[0]->mode == "VAR");
  CHECK(function->parameters[0]->type == "num");
  CHECK(function->parameters[0]->name == "x");
  REQUIRE(!function->parameters[0]->isOptional);
  CHECK(function->parameters[1]->type == "bool");
  CHECK(function->parameters[1]->name == "y");
  REQUIRE(function->parameters[1]->isOptional);
  const auto* ret = cursiv::ast_cast<ast::Return>(function->statements[0]);
  const auto* ref =
      ret ? cursiv::ast_cast<ast::Reference>(ret->value) : nullptr;
  REQUIRE(ref);
  CHECK(ref->name == "x");
  const auto* procedure = module->procedures[0];
  REQUIRE(procedure->locals.size() == 1);
  CHECK(procedure->locals[0]->name == "temp");
  REQUIRE(procedure->statements.size() == 3);
  const auto* ifStmt = cursiv::ast_cast<ast::If>(procedure->statements[0]);
  REQUIRE(ifStmt);
  REQUIRE(ifStmt->branches.size() == 2);
  REQUIRE(ifStmt->hasElse);
  REQUIRE(ifStmt->elseStatements.size() == 1);
  REQUIRE(ifStmt->branches[0]->statements.size() == 1);
  REQUIRE(ifStmt->branches[1]->statements.size() == 1);
  const auto* assignment =
      cursiv::ast_cast<ast::Assignment>(ifStmt->branches[0]->statements[0]);
  const auto* assigned =
      assignment ? cursiv::ast_cast<ast::Integer>(assignment->value) : nullptr;
  const auto* target =
      assignment ? cursiv::ast_cast<ast::Reference>(assignment->target)
                 : nullptr;
  REQUIRE(target);
  CHECK(target->name == "temp");
  REQUIRE(assigned);
  CHECK(assigned->text == "2");
  const auto* loop =
      cursiv::ast_cast<ast::While>(ifStmt->branches[1]->statements[0]);
  const auto* stop = loop && loop->statements.size() == 1
                         ? cursiv::ast_cast<ast::Call>(loop->statements[0])
                         : nullptr;
  const auto* emptyReturn =
      cursiv::ast_cast<ast::Return>(ifStmt->elseStatements[0]);
  REQUIRE(stop);
  CHECK(stop->name == "Stop");
  CHECK(stop->arguments.empty());
  REQUIRE(emptyReturn);
  REQUIRE(!emptyReturn->value);
  const auto* move = cursiv::ast_cast<ast::Call>(procedure->statements[1]);
  REQUIRE(move);
  CHECK(move->name == "MoveL");
  REQUIRE(move->arguments.size() == 5);
  const auto* binding =
      cursiv::ast_cast<ast::BindingArgument>(move->arguments[4]);
  const auto* workObject =
      binding ? cursiv::ast_cast<ast::Reference>(binding->value) : nullptr;
  REQUIRE(binding);
  CHECK(binding->name == "WObj");
  REQUIRE(binding->isOptional);
  REQUIRE(!binding->isConditional);
  REQUIRE(workObject);
  CHECK(workObject->name == "wobj0");
  const auto* write = cursiv::ast_cast<ast::Call>(procedure->statements[2]);
  const auto* messageRef =
      write && write->arguments.size() == 1
          ? cursiv::ast_cast<ast::Reference>(write->arguments[0])
          : nullptr;
  REQUIRE(messageRef);
  CHECK(messageRef->name == "msg");
  CHECK(cursiv::test::validationHelper(language, source).diagnostics.empty());
  const auto hasCode = [&](std::string_view input, std::string_view code) {
    const std::string owned(input);
    cursiv::test::expectCleanParse(*language.parser, owned);
    CHECK(std::ranges::any_of(
        cursiv::test::validationHelper(language, owned).diagnostics,
        [&](const auto& diagnostic) {
          return diagnostic.code && diagnostic.code->isString() &&
                 diagnostic.code->string() == code;
        }));
  };
  // Mutually exclusive optional parameters, and no comma before an optional
  // one.
  {
    const std::string text =
        "MODULE M PROC p(\\switch on|switch off,num a\\num b) ENDPROC "
        "ENDMODULE";
    const auto parsed = cursiv::test::expectCleanParse(*language.parser, text);
    const auto* module = cursiv::ast_cast<ast::Module>(parsed.value);
    REQUIRE(module && module->procedures.size() == 1);
    const auto& list = module->procedures[0]->parameters;
    REQUIRE(list.size() == 4);
    CHECK(list[0]->isOptional && list[0]->name == "on" &&
          !list[0]->excludesPrevious);
    CHECK(list[1]->isOptional && list[1]->excludesPrevious &&
          list[1]->type == "switch" && list[1]->name == "off");
    CHECK(!list[2]->isOptional && list[3]->isOptional && list[3]->name == "b");
  }
  hasCode("MODULE M(UNKNOWN) ENDMODULE", "abb.module-options");
  hasCode("MODULE M() ENDMODULE", "abb.module-options");
  hasCode("MODULE M PROC p ENDPROC ENDMODULE", "abb.procedure-parameters");
  hasCode("MODULE M PROC p(x) ENDPROC ENDMODULE", "abb.parameter-type");
}
}  // namespace abb_tests
