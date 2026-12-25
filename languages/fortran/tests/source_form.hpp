#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "fortran/ast.hpp"
#include "source_form_cases.hpp"

namespace fortran_source {
namespace ast = fortran::ast;

inline void parents(const auto& language, const cursiv::ParseResult& result) {
  REQUIRE(result.value);
  CHECK(!result.value->parent);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) -> void {
    const bool first = seen.insert(&node).second;
    CHECK(first);
    if (!first) return;
    language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          CHECK(child.parent == &node);
          CHECK(result.cst().contains(node.cstNodeId, child.cstNodeId));
          self(self, child);
        });
  };
  visit(visit, *result.value);
  CHECK(seen.size() == result.nodes().size());
}

inline void run(const auto& language) {
  for (const auto& test : cases) {
    const std::string source(test.source);
    if (test.diagnostic == "parse") {
      const auto refused = language.parser->parse(source, cursiv::kNoCancel);
      CHECK(!refused.accepted || refused.cst().recovered() ||
            !refused.diagnostics.empty());
      continue;
    }
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, source, test.id);
    parents(language, result);
    const auto diagnostics =
        cursiv::test::validationHelper(language, source).diagnostics;
    if (test.diagnostic.empty()) {
      CHECK(diagnostics.empty());
    } else {
      bool found = false;
      for (const auto& diagnostic : diagnostics)
        found |= diagnostic.code && diagnostic.code->isString() &&
                 diagnostic.code->string() == test.diagnostic;
      CHECK(found);
    }
  }

  const std::string source = R"f(module MiXeD
type :: T
integer x
end type t
interface Gen
subroutine Proto(x)
integer x
end subroutine proto
end interface gen
contains
real function F(x) result(y)
real x
y=x
end function f
subroutine S
end subroutine s
end module mixed
block data B
integer i
common /c/i
data i/1/
end block data b
program Main
integer i,x
outer: do i=1,2
test: if(i>0) then
x=1
else if(i==0) then test
x=2
else TEST
x=3
end if Test
pick: select case(i)
case(1) pick
x=4
case default PICK
x=5
end select Pick
end do OUTER
if(.true.) x=5
do 010 i=1,2
x=x+1
10 continue
end program main
)f";
  const auto result =
      cursiv::test::expectCleanParse(*language.parser, source, source);
  parents(language, result);
  CHECK(cursiv::test::validationHelper(language, source).diagnostics.empty());
  const auto* model = cursiv::ast_cast<ast::Model>(result.value);
  REQUIRE(model);
  REQUIRE(model->units.size() == 3);
  const auto* module = cursiv::ast_cast<ast::ModuleUnit>(model->units[0]);
  const auto* block = cursiv::ast_cast<ast::BlockDataUnit>(model->units[1]);
  const auto* main = cursiv::ast_cast<ast::MainProgramUnit>(model->units[2]);
  REQUIRE(module);
  CHECK(module->name == "MiXeD");
  CHECK(module->endName == "mixed");
  REQUIRE(module->endHasKind);
  REQUIRE(module->body.size() == 2);
  REQUIRE(module->subprograms.size() == 2);
  REQUIRE(block);
  CHECK(block->name == "B");
  CHECK(block->endName == "b");
  REQUIRE(block->endHasKind);
  REQUIRE(main);
  CHECK(main->name == "Main");
  CHECK(main->endName == "main");
  REQUIRE(main->endHasKind);
  REQUIRE(main->body.size() == 4);
  const auto* type = cursiv::ast_cast<ast::DerivedTypeDecl>(module->body[0]);
  const auto* interface = cursiv::ast_cast<ast::InterfaceDecl>(module->body[1]);
  const auto* prototype =
      interface && interface->procedures.size() == 1
          ? cursiv::ast_cast<ast::SubroutineUnit>(interface->procedures[0])
          : nullptr;
  const auto* function =
      cursiv::ast_cast<ast::FunctionUnit>(module->subprograms[0]);
  const auto* subroutine =
      cursiv::ast_cast<ast::SubroutineUnit>(module->subprograms[1]);
  REQUIRE(type);
  CHECK(type->name == "T");
  CHECK(type->endName == "t");
  REQUIRE(interface);
  CHECK(interface->name == "Gen");
  CHECK(interface->endName == "gen");
  REQUIRE(prototype);
  CHECK(prototype->name == "Proto");
  CHECK(prototype->endName == "proto");
  REQUIRE(function);
  CHECK(function->name == "F");
  CHECK(function->endName == "f");
  REQUIRE(subroutine);
  CHECK(subroutine->name == "S");
  CHECK(subroutine->endName == "s");
  const auto* loop = cursiv::ast_cast<ast::DoStmt>(main->body[1]);
  const auto* branch = loop && loop->body.size() == 2
                           ? cursiv::ast_cast<ast::BlockIfStmt>(loop->body[0])
                           : nullptr;
  const auto* select =
      loop && loop->body.size() == 2
          ? cursiv::ast_cast<ast::SelectCaseStmt>(loop->body[1])
          : nullptr;
  const auto* logicalIf = cursiv::ast_cast<ast::IfStmt>(main->body[2]);
  const auto* labelled = cursiv::ast_cast<ast::DoStmt>(main->body[3]);
  REQUIRE(loop);
  CHECK(loop->name == "outer");
  CHECK(loop->endName == "OUTER");
  REQUIRE(branch);
  CHECK(branch->name == "test");
  CHECK(branch->endName == "Test");
  REQUIRE(branch->hasElse);
  CHECK(branch->elseName == "TEST");
  REQUIRE(branch->elseIfs.size() == 1);
  CHECK(branch->elseIfs[0]->name == "test");
  REQUIRE(branch->thenBody.size() == 1);
  REQUIRE(branch->elseBody.size() == 1);
  REQUIRE(branch->elseIfs[0]->body.size() == 1);
  REQUIRE(select);
  CHECK(select->name == "pick");
  CHECK(select->endName == "Pick");
  REQUIRE(select->cases.size() == 2);
  CHECK(select->cases[0]->name == "pick");
  CHECK(select->cases[1]->name == "PICK");
  REQUIRE(select->cases[0]->body.size() == 1);
  REQUIRE(select->cases[1]->body.size() == 1);
  REQUIRE(logicalIf);
  REQUIRE(cursiv::ast_cast<ast::AssignStmt>(logicalIf->action));
  REQUIRE(labelled);
  CHECK(labelled->endLabel == "010");
  CHECK(labelled->terminalLabel == "10");
  REQUIRE(labelled->endsWithContinue);
  REQUIRE(labelled->body.size() == 1);

  // Neither END IF's name nor a unit's name may eat a statement on the
  // following physical line. One external subroutine precedes the main.
  const std::string following =
      "subroutine s\nif(.true.)then\nend if\ncontinue\nend "
      "subroutine\nstop\nend\n";
  const auto retained =
      cursiv::test::expectCleanParse(*language.parser, following, following);
  parents(language, retained);
  const auto* retainedModel = cursiv::ast_cast<ast::Model>(retained.value);
  const auto* first =
      retainedModel && retainedModel->units.size() == 2
          ? cursiv::ast_cast<ast::SubroutineUnit>(retainedModel->units[0])
          : nullptr;
  const auto* second =
      retainedModel && retainedModel->units.size() == 2
          ? cursiv::ast_cast<ast::MainProgramUnit>(retainedModel->units[1])
          : nullptr;
  REQUIRE(first);
  REQUIRE(second);
  CHECK(first->endName.empty());
  CHECK(second->endName.empty());
  REQUIRE(first->endHasKind);
  REQUIRE(!second->endHasKind);
  REQUIRE(first->body.size() == 2);
  REQUIRE(cursiv::ast_cast<ast::ContinueStmt>(first->body[1]));
  REQUIRE(second->body.size() == 1);
  CHECK(cursiv::ast_cast<ast::StopStmt>(second->body[0]));
}
}  // namespace fortran_source
