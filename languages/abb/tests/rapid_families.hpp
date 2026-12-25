#pragma once

#include <string>
#include <string_view>

#include "abb/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"

namespace abb_tests {

template <class Language>
void rapidFamilies(const Language& language) {
  namespace ast = abb::ast;

  const auto clean = [&](const cursiv::ParseResult& result) {
    CHECK(result.accepted && !result.cst().recovered() &&
          result.diagnostics.empty() && parents(language, result));
  };
  const auto binary = [](const ast::Expr* expr, std::string_view op) {
    const auto* node = cursiv::ast_cast<ast::Binary>(expr);
    return node && node->op == op ? node : nullptr;
  };
  const auto integer = [](const ast::Expr* expr, std::string_view text) {
    const auto* node = cursiv::ast_cast<ast::Integer>(expr);
    return node && node->text == text;
  };
  struct OpCase {
    const char* source;
    const char* op;
    bool boolean;
  };
  for (const auto& test : {OpCase{"1+2*3", "+", false},
                           {"-a*b+c", "+", false},
                           {"NOT p AND q OR r XOR p", "XOR", true},
                           {"1 DIV 2 MOD 3 * 4 / 5", "/", false},
                           {"(1+2)*3", "*", false},
                           {"a < b", "<", true},
                           {"a <= b", "<=", true},
                           {"a = b", "=", true},
                           {"a <> b", "<>", true},
                           {"a >= b", ">=", true},
                           {"a > b", ">", true},
                           {"NOT (p OR q)", "NOT", true},
                           {"a-(b-c)", "-", false},
                           {"not p and q or r xor p", "xor", true},
                           {"1 dIv 2 mOd 3", "mOd", false}}) {
    const std::string source =
        std::string("MODULE O VAR num a:=1; VAR num b:=2; VAR num c:=3; ") +
        "VAR bool p:=TRUE; VAR bool q:=FALSE; VAR bool r:=TRUE; VAR " +
        (test.boolean ? "bool" : "num") + " result:=" + test.source +
        "; ENDMODULE";
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    clean(result);
    const auto* module = cursiv::ast_cast<ast::Module>(result.value);
    REQUIRE(module);
    REQUIRE(module->declarations.size() == 7);
    for (std::size_t i = 0; i < 3; ++i) {
      const auto* literal = cursiv::ast_cast<ast::BoolLiteral>(
          module->declarations[3 + i]->value);
      REQUIRE(literal);
      CHECK(literal->value == (i != 1));
    }
    const auto* value = module->declarations[6]->value;
    const auto* root = binary(value, test.op);
    if (std::string_view(test.op) == "NOT") {
      const auto* unary = cursiv::ast_cast<ast::Unary>(value);
      REQUIRE(unary);
      CHECK(unary->op == "NOT");
      REQUIRE(binary(unary->operand, "OR"));
    } else {
      REQUIRE(root);
      REQUIRE(root->left);
      REQUIRE(root->right);
    }
    REQUIRE(std::string_view(test.source) != "1+2*3" ||
            (integer(root->left, "1") && binary(root->right, "*")));
    if (std::string_view(test.source) == "-a*b+c") {
      const auto* sign = cursiv::ast_cast<ast::Unary>(root->left);
      REQUIRE(sign);
      CHECK(sign->op == "-");
      REQUIRE(binary(sign->operand, "*"));
    }
    if (std::string_view(test.source) == "NOT p AND q OR r XOR p") {
      const auto* disjunction = binary(root->left, "OR");
      const auto* negation =
          disjunction ? cursiv::ast_cast<ast::Unary>(disjunction->left)
                      : nullptr;
      REQUIRE(negation);
      CHECK(negation->op == "NOT");
      REQUIRE(binary(negation->operand, "AND"));
    }
    if (std::string_view(test.source) == "1 DIV 2 MOD 3 * 4 / 5") {
      const auto* mul = binary(root->left, "*");
      const auto* mod = mul ? binary(mul->left, "MOD") : nullptr;
      REQUIRE(mod);
      REQUIRE(binary(mod->left, "DIV"));
      REQUIRE(integer(root->right, "5"));
    }
    REQUIRE(std::string_view(test.source) != "(1+2)*3" ||
            binary(root->left, "+"));
    CHECK(std::string_view(test.source) != "a-(b-c)" ||
          binary(root->right, "-"));
  }

  const std::string source = R"RAPID(MODULE Coverage
VAR num a{3}:=[1,2,3];
VAR pos home:=[1,2,3];
VAR intnum hp;
LOCAL PROC p(num n)
  CONNECT hp WITH handler;
  FOR i FROM 3 TO 1 STEP -1 DO
    a{i}:=a{i}+2;
    TEST i
    CASE 1,2: CONTINUE;
    CASE 3: BREAK;
    DEFAULT: EXIT;
    ENDTEST
  ENDFOR
  FOR j FROM 1 TO n DO ENDFOR
  TEST n DEFAULT: ENDTEST
  TEST n ENDTEST
  done:
  GOTO done;
BACKWARD
ERROR(56,ERR_DIVZERO)
  IF ERRNO=56 THEN RETRY; ELSE TRYNEXT; ENDIF
  RAISE;
UNDO
  TPWrite "cancel";
ENDPROC
LOCAL FUNC num calc(VAR num data{*},num k)
  RETURN sqrt(data{k}*data{k})+home.x;
ERROR
  RETURN 0;
UNDO
ENDFUNC
LOCAL TRAP handler
  VAR num seen:=0;
  WHILE seen<1 DO seen:=seen+1; ENDWHILE
  RETURN;
ERROR(56)
  RAISE;
UNDO
ENDTRAP
ENDMODULE)RAPID";
  const auto result = language.parser->parse(source, cursiv::kNoCancel);
  clean(result);
  const auto* module = cursiv::ast_cast<ast::Module>(result.value);
  REQUIRE(module);
  REQUIRE(module->procedures.size() == 1);
  REQUIRE(module->functions.size() == 1);
  REQUIRE(module->traps.size() == 1);
  REQUIRE(module->procedures[0]->local);
  REQUIRE(module->functions[0]->local);
  REQUIRE(module->traps[0]->local);
  const auto* proc = module->procedures[0];
  REQUIRE(proc->statements.size() == 7);
  REQUIRE(proc->backward);
  CHECK(proc->backward->statements.empty());
  REQUIRE(proc->error);
  REQUIRE(proc->undo);
  REQUIRE(proc->error->numbers.size() == 2);
  REQUIRE(proc->error->statements.size() == 2);
  REQUIRE(proc->undo->statements.size() == 1);
  const auto* connect = cursiv::ast_cast<ast::Connect>(proc->statements[0]);
  const auto* target =
      connect ? cursiv::ast_cast<ast::Reference>(connect->target) : nullptr;
  const auto* loop = cursiv::ast_cast<ast::For>(proc->statements[1]);
  const auto* step = loop ? cursiv::ast_cast<ast::Unary>(loop->step) : nullptr;
  REQUIRE(target);
  CHECK(target->name == "hp");
  CHECK(connect->trap == "handler");
  REQUIRE(loop);
  CHECK(loop->variable == "i");
  REQUIRE(integer(loop->from, "3"));
  REQUIRE(integer(loop->to, "1"));
  REQUIRE(step);
  CHECK(step->op == "-");
  REQUIRE(integer(step->operand, "1"));
  REQUIRE(loop->statements.size() == 2);
  const auto* assignment =
      cursiv::ast_cast<ast::Assignment>(loop->statements[0]);
  const auto* element =
      assignment ? cursiv::ast_cast<ast::Index>(assignment->target) : nullptr;
  const auto* array =
      element ? cursiv::ast_cast<ast::Reference>(element->target) : nullptr;
  const auto* index =
      element && element->indexes.size() == 1
          ? cursiv::ast_cast<ast::Reference>(element->indexes[0])
          : nullptr;
  const auto* sum = assignment ? binary(assignment->value, "+") : nullptr;
  REQUIRE(array);
  CHECK(array->name == "a");
  REQUIRE(index);
  REQUIRE(index->name == "i");
  REQUIRE(sum);
  REQUIRE(cursiv::ast_cast<ast::Index>(sum->left));
  REQUIRE(integer(sum->right, "2"));
  const auto* test = cursiv::ast_cast<ast::Test>(loop->statements[1]);
  REQUIRE(test);
  REQUIRE(test->cases.size() == 2);
  REQUIRE(test->hasDefault);
  REQUIRE(test->cases[0]->values.size() == 2);
  REQUIRE(test->cases[1]->values.size() == 1);
  REQUIRE(test->cases[0]->statements.size() == 1);
  REQUIRE(test->cases[1]->statements.size() == 1);
  REQUIRE(test->defaultStatements.size() == 1);
  REQUIRE(cursiv::ast_cast<ast::Continue>(test->cases[0]->statements[0]));
  REQUIRE(cursiv::ast_cast<ast::Break>(test->cases[1]->statements[0]));
  REQUIRE(cursiv::ast_cast<ast::Exit>(test->defaultStatements[0]));
  const auto* defaultStep = cursiv::ast_cast<ast::For>(proc->statements[2]);
  const auto* emptyDefault = cursiv::ast_cast<ast::Test>(proc->statements[3]);
  const auto* noDefault = cursiv::ast_cast<ast::Test>(proc->statements[4]);
  const auto* label = cursiv::ast_cast<ast::Label>(proc->statements[5]);
  const auto* jump = cursiv::ast_cast<ast::Goto>(proc->statements[6]);
  REQUIRE(defaultStep);
  CHECK(defaultStep->variable == "j");
  REQUIRE(!defaultStep->step);
  CHECK(defaultStep->statements.empty());
  REQUIRE(emptyDefault);
  REQUIRE(emptyDefault->hasDefault);
  CHECK(emptyDefault->defaultStatements.empty());
  REQUIRE(noDefault);
  REQUIRE(!noDefault->hasDefault);
  REQUIRE(label);
  CHECK(label->name == "done");
  REQUIRE(jump);
  CHECK(jump->name == "done");
  const auto* errorIf = cursiv::ast_cast<ast::If>(proc->error->statements[0]);
  REQUIRE(integer(proc->error->numbers[0], "56"));
  REQUIRE(errorIf);
  REQUIRE(errorIf->branches.size() == 1);
  REQUIRE(errorIf->branches[0]->statements.size() == 1);
  REQUIRE(errorIf->elseStatements.size() == 1);
  REQUIRE(cursiv::ast_cast<ast::Retry>(errorIf->branches[0]->statements[0]));
  REQUIRE(cursiv::ast_cast<ast::TryNext>(errorIf->elseStatements[0]));
  REQUIRE(cursiv::ast_cast<ast::Raise>(proc->error->statements[1]));
  const auto* fn = module->functions[0];
  const auto* ret = fn->statements.size() == 1
                        ? cursiv::ast_cast<ast::Return>(fn->statements[0])
                        : nullptr;
  const auto* returned = ret ? binary(ret->value, "+") : nullptr;
  const auto* call =
      returned ? cursiv::ast_cast<ast::FunctionCall>(returned->left) : nullptr;
  const auto* component =
      returned ? cursiv::ast_cast<ast::Component>(returned->right) : nullptr;
  REQUIRE(call);
  CHECK(call->name == "sqrt");
  REQUIRE(call->arguments.size() == 1);
  REQUIRE(component);
  CHECK(component->name == "x");
  REQUIRE(!fn->backward);
  REQUIRE(fn->error);
  CHECK(fn->error->numbers.empty());
  REQUIRE(fn->undo);
  CHECK(fn->undo->statements.empty());
  const auto* trap = module->traps[0];
  CHECK(trap->name == "handler");
  REQUIRE(!trap->parenthesized);
  CHECK(trap->parameters.empty());
  REQUIRE(trap->locals.size() == 1);
  REQUIRE(trap->statements.size() == 2);
  REQUIRE(!trap->backward);
  REQUIRE(trap->error);
  REQUIRE(trap->error->numbers.size() == 1);
  REQUIRE(trap->undo);
  CHECK(trap->undo->statements.empty());
  CHECK(cursiv::test::validationHelper(language, source).diagnostics.empty());
  CHECK(
      cursiv::test::validationHelper(
          language, "MODULE M PROC p() RAISE 1; ERROR RETRY; ENDPROC ENDMODULE")
          .diagnostics.empty());

  {
    const std::string_view calls =
        "MODULE A VAR num a; FUNC num g(num first,\\num Opt) "
        "RETURN first; ENDFUNC PROC p(\\num supplied) "
        "a:=g(first:=1\\Opt?supplied); ENDPROC ENDMODULE";
    const auto parsed = language.parser->parse(calls, cursiv::kNoCancel);
    clean(parsed);
    const auto* unit = cursiv::ast_cast<ast::Module>(parsed.value);
    const auto* p =
        unit && unit->procedures.size() == 1 ? unit->procedures[0] : nullptr;
    const auto* assign =
        p && p->statements.size() == 1
            ? cursiv::ast_cast<ast::Assignment>(p->statements[0])
            : nullptr;
    const auto* g =
        assign ? cursiv::ast_cast<ast::FunctionCall>(assign->value) : nullptr;
    const auto* named =
        g && g->arguments.size() == 2
            ? cursiv::ast_cast<ast::BindingArgument>(g->arguments[0])
            : nullptr;
    const auto* propagated =
        g && g->arguments.size() == 2
            ? cursiv::ast_cast<ast::BindingArgument>(g->arguments[1])
            : nullptr;
    const auto* parameter =
        propagated ? cursiv::ast_cast<ast::Reference>(propagated->value)
                   : nullptr;
    REQUIRE(named);
    CHECK(named->name == "first");
    REQUIRE(!named->isOptional);
    REQUIRE(!named->isConditional);
    REQUIRE(integer(named->value, "1"));
    REQUIRE(propagated);
    CHECK(propagated->name == "Opt");
    REQUIRE(propagated->isOptional);
    REQUIRE(propagated->isConditional);
    REQUIRE(parameter);
    CHECK(parameter->name == "supplied");
  }

  for (const std::string_view body : {"FOR i 1 TO 2 DO ENDFOR",
                                      "FOR i FROM 1 2 DO ENDFOR",
                                      "FOR i FROM 1 TO 2 ENDFOR",
                                      "FOR i FROM 1 TO 2 STEP DO ENDFOR",
                                      "FOR i FROM 1 TO 2 DO ENDWHILE",
                                      "FOR FROM 1 TO 2 DO ENDFOR",
                                      "TEST 1 CASE : ENDTEST",
                                      "TEST 1 CASE 1 ENDTEST",
                                      "TEST 1 DEFAULT ENDTEST",
                                      "TEST 1 DEFAULT: CASE 1: ENDTEST",
                                      "TEST 1 DEFAULT: DEFAULT: ENDTEST",
                                      "UNDO ERROR",
                                      "ERROR ERROR",
                                      "ERROR()",
                                      "ERROR(56,)",
                                      "ERROR(1+2)",
                                      "ERROR(a{1})",
                                      "ERROR VAR num x;",
                                      "a:=a+-b;",
                                      "a:=a*-2;",
                                      "a:=--1;",
                                      "a:=p OR NOT q;",
                                      "a:=1AND p;",
                                      "a:=1.0MOD 2;",
                                      "a:=NOT NOT p;",
                                      "a:=1<2<3;",
                                      "a:=f(1 2);",
                                      "a:=f(\\Arg?1);",
                                      "a:=a{};",
                                      "a:=[];"}) {
    const std::string negative =
        "MODULE N PROC p() " + std::string(body) + " ENDPROC ENDMODULE";
    const auto parsed = language.parser->parse(negative, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const std::string_view negative :
       {"MODULE N TRAP h() ENDTRAP ENDMODULE",
        "MODULE N TRAP h BACKWARD ENDTRAP ENDMODULE",
        "MODULE N FUNC num f() BACKWARD ENDFUNC ENDMODULE",
        "MODULE N PROC p() TRAP h ENDTRAP ENDPROC ENDMODULE"}) {
    const auto parsed = language.parser->parse(negative, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  struct BadContext {
    const char* source;
    const char* code;
  };
  for (const auto& test :
       {BadContext{"MODULE M PROC p() BREAK; ENDPROC ENDMODULE",
                   "abb.loop-control"},
        {"MODULE M PROC p() CONTINUE; ENDPROC ENDMODULE", "abb.loop-control"},
        {"MODULE M PROC p() RETRY; ENDPROC ENDMODULE", "abb.error-control"},
        {"MODULE M PROC p() TRYNEXT; ENDPROC ENDMODULE", "abb.error-control"},
        {"MODULE M PROC p() RAISE; ENDPROC ENDMODULE", "abb.raise-context"},
        {"MODULE M PROC p() ERROR RAISE 1; ENDPROC ENDMODULE",
         "abb.raise-context"},
        {"MODULE M PROC p() RETURN 1; ENDPROC ENDMODULE", "abb.return-value"},
        {"MODULE M TRAP h RETURN 1; ENDTRAP ENDMODULE", "abb.return-value"},
        {"MODULE M FUNC num f() RETURN; ENDFUNC ENDMODULE",
         "abb.return-value"}}) {
    const auto parsed = language.parser->parse(test.source, cursiv::kNoCancel);
    clean(parsed);
    bool found = false;
    for (const auto& diagnostic :
         cursiv::test::validationHelper(language, std::string(test.source))
             .diagnostics)
      found |= diagnostic.code && diagnostic.code->isString() &&
               diagnostic.code->string() == test.code;
    CHECK(found);
  }
}

}  // namespace abb_tests
