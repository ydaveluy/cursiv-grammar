#pragma once

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"

namespace port_audit {

template <class T>
const T* as(const cursiv::AstNode* node) {
  return cursiv::ast_cast<T>(node);
}

template <class Parser, class Check>
void inspect(const Parser& parser, const std::string& source, Check check) {
  const auto result = cursiv::test::expectCleanParse(parser, source);
  const auto* model = as<fortran::ast::Model>(result.value);

  REQUIRE(model);
  for (const auto* node : result.nodes()) CHECK(node == model || node->parent);
  CHECK(check(*model));
}

template <class Parser>
void run(const Parser& parser) {
  using namespace fortran::ast;
  inspect(
      parser, "PROGRAM MiXeD\ninte&\n&ger::a&\n&bc\nabc=1\nEND PROGRAM MiXeD\n",
      [](const Model& m) {
        const auto* p =
            m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
        const auto* d =
            p && p->body.size() == 2 ? as<TypeDecl>(p->body[0]) : nullptr;
        const auto* a =
            p && p->body.size() == 2 ? as<AssignStmt>(p->body[1]) : nullptr;
        return p && p->name == "MiXeD" && p->parent == &m && d &&
               d->type->keyword == "integer" && d->declarators.size() == 1 &&
               d->declarators[0]->name == "abc" &&
               d->declarators[0]->parent == d && d->type->parent == d && a &&
               as<NameRef>(a->target) &&
               as<NameRef>(a->target)->name == "abc" && a->target->parent == a;
      });
  inspect(parser, "program p\ninteger::x(*),y(10:*),z(2:3*4)\nend\n",
          [](const Model& m) {
            const auto* p =
                m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
            const auto* d =
                p && p->body.size() == 1 ? as<TypeDecl>(p->body[0]) : nullptr;
            if (!d || d->declarators.size() != 3) return false;
            const auto dim = [&](std::size_t i) {
              return d->declarators[i]->shape->dims[0];
            };
            return dim(0)->assumedSize && !dim(0)->upper &&
                   dim(1)->assumedSize && dim(1)->lower && !dim(1)->upper &&
                   !dim(2)->assumedSize && dim(2)->upper;
          });
  // Every spelling of the type gives one keyword: the words joined, without
  // the layout between them or inside them.
  inspect(parser,
          "program p\ndouble precision::x\ndoubleprecision::y\n"
          "dou&\n&ble pre&\n&cision::z\nend\n",
          [](const Model& m) {
            const auto* p =
                m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
            if (!p || p->body.size() != 3) return false;
            for (const auto* statement : p->body) {
              const auto* d = as<TypeDecl>(statement);
              if (!d || d->type->keyword != "doubleprecision") return false;
            }
            return true;
          });
  inspect(
      parser, "program p\ncomplex::x\nx=(1.0,-2.0)\nend\n", [](const Model& m) {
        const auto* p =
            m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
        const auto* a =
            p && p->body.size() == 2 ? as<AssignStmt>(p->body[1]) : nullptr;
        const auto* c = a ? as<ComplexLit>(a->value) : nullptr;
        const auto* sign = c ? as<UnaryExpr>(c->imag) : nullptr;
        return c && c->parent == a && as<RealLit>(c->real) &&
               as<RealLit>(c->real)->text == "1.0" && c->real->parent == c &&
               sign && sign->op == "-" && as<RealLit>(sign->operand) &&
               as<RealLit>(sign->operand)->text == "2.0" && sign->parent == c;
      });
  inspect(parser, "program p\ninteger::x(3)\nx=[integer::1,2,3]\nend\n",
          [](const Model& m) {
            const auto* p =
                m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
            const auto* a =
                p && p->body.size() == 2 ? as<AssignStmt>(p->body[1]) : nullptr;
            const auto* c = a ? as<ArrayCtor>(a->value) : nullptr;
            if (!c || c->items.size() != 3 || !c->type ||
                c->type->keyword != "integer" || c->type->parent != c ||
                c->parent != a)
              return false;
            for (int i = 0; i < 3; ++i) {
              if (!as<IntLit>(c->items[i]) || c->items[i]->parent != c ||
                  as<IntLit>(c->items[i])->text != std::to_string(i + 1))
                return false;
            }
            return true;
          });
  inspect(parser,
          "program "
          "p\nlogical::l\ncharacter(4)::x\nl=.TrUe._4\nx=1_'Ab''c'\nx='Ab&"
          "\n&Cd'\nend\n",
          [](const Model& m) {
            const auto* p =
                m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
            if (!p || p->body.size() != 5) return false;
            const auto* l = as<AssignStmt>(p->body[2]);
            const auto* a = as<AssignStmt>(p->body[3]);
            const auto* b = as<AssignStmt>(p->body[4]);
            return l && as<LogicalLit>(l->value) &&
                   as<LogicalLit>(l->value)->value &&
                   as<LogicalLit>(l->value)->kind == "4" && a &&
                   as<StringLit>(a->value) &&
                   as<StringLit>(a->value)->kind == "1" &&
                   as<StringLit>(a->value)->text == "'Ab''c'" && b &&
                   as<StringLit>(b->value) &&
                   as<StringLit>(b->value)->text == "'Ab&\n&Cd'";
          });
  inspect(parser,
          "program p\nuse,intrinsic::iso_fortran_env,only:int32\nuse "
          "iso_fortran_env,only:\nimplicit none(type,external)\nend\n",
          [](const Model& m) {
            const auto* p =
                m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
            if (!p || p->body.size() != 3) return false;
            const auto* u = as<UseDecl>(p->body[0]);
            const auto* empty = as<UseDecl>(p->body[1]);
            const auto* i = as<ImplicitDecl>(p->body[2]);
            return u && u->nature == "intrinsic" &&
                   u->moduleName == "iso_fortran_env" && u->onlyMode &&
                   u->items.size() == 1 && u->items[0]->use == "int32" &&
                   u->items[0]->parent == u && empty && empty->onlyMode &&
                   empty->items.empty() && i && i->none &&
                   i->noneOptions.size() == 2 && i->noneOptions[0] == "type" &&
                   i->noneOptions[1] == "external";
          });
  inspect(parser,
          "pure real function f(x) result(y)\nreal,intent(in)::x\ny=x\nend "
          "function f\nimpure elemental subroutine "
          "s(x)\nreal,intent(inout)::x\nx=x+1\nend subroutine s\n",
          [](const Model& m) {
            const auto* f =
                m.units.size() == 2 ? as<FunctionUnit>(m.units[0]) : nullptr;
            const auto* s =
                m.units.size() == 2 ? as<SubroutineUnit>(m.units[1]) : nullptr;
            return f && f->name == "f" && f->resultName == "y" &&
                   f->returnType && f->returnType->keyword == "real" &&
                   f->qualifiers.size() == 1 && f->qualifiers[0] == "pure" &&
                   s && s->qualifiers.size() == 2 &&
                   s->qualifiers[0] == "impure" &&
                   s->qualifiers[1] == "elemental";
          });
  inspect(parser, "program p\ninteger::x(3)\nx(1)=2\nend\n",
          [](const Model& m) {
            const auto* p =
                m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
            const auto* a =
                p && p->body.size() == 2 ? as<AssignStmt>(p->body[1]) : nullptr;
            return a && as<NameRef>(a->target) &&
                   as<NameRef>(a->target)->name == "x" &&
                   as<NameRef>(a->target)->args.size() == 1;
          });
  inspect(parser,
          "program p\nreal::x\nx=1.2&\n&5e&\n&+2\nx=2*&\n&*3\nx=2.0**-3\nend\n",
          [](const Model& m) {
            const auto* p =
                m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
            if (!p || p->body.size() != 4) return false;
            const auto* a = as<AssignStmt>(p->body[1]);
            const auto* b = as<AssignStmt>(p->body[2]);
            const auto* c = as<AssignStmt>(p->body[3]);
            const auto* power = c ? as<BinaryExpr>(c->value) : nullptr;
            return a && as<RealLit>(a->value) &&
                   as<RealLit>(a->value)->text == "1.25e+2" && b &&
                   as<BinaryExpr>(b->value) &&
                   as<BinaryExpr>(b->value)->op == "**" && power &&
                   power->op == "**" && as<UnaryExpr>(power->right) &&
                   as<UnaryExpr>(power->right)->op == "-" &&
                   power->right->parent == power;
          });
  inspect(parser,
          "program p\ninteger :: a(3), i\ncomplex :: z\n"
          "data (a(i),i=1,3) /3*-1/, z /(1.0,-2.0)/\nend\n",
          [](const Model& m) {
            const auto* p =
                m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
            const auto* d =
                p && p->body.size() == 3 ? as<DataDecl>(p->body[2]) : nullptr;
            if (!d || d->sets.size() != 2) return false;
            const auto* array = d->sets[0];
            const auto* scalar = d->sets[1];
            const auto* loop = array->objects.size() == 1
                                   ? as<ImpliedDo>(array->objects[0])
                                   : nullptr;
            const auto* repeat = array->values.size() == 1
                                     ? as<DataRepeat>(array->values[0])
                                     : nullptr;
            const auto* value = repeat ? as<UnaryExpr>(repeat->value) : nullptr;
            const auto* complex = scalar->values.size() == 1
                                      ? as<ComplexLit>(scalar->values[0])
                                      : nullptr;
            return loop && loop->var == "i" && loop->items.size() == 1 &&
                   as<NameRef>(loop->items[0]) && loop->start && loop->stop &&
                   !loop->step && loop->parent == array && repeat &&
                   as<IntLit>(repeat->count) &&
                   as<IntLit>(repeat->count)->text == "3" &&
                   repeat->count->parent == repeat && value &&
                   value->op == "-" && as<IntLit>(value->operand) &&
                   as<IntLit>(value->operand)->text == "1" && complex &&
                   as<RealLit>(complex->real) &&
                   as<RealLit>(complex->real)->text == "1.0" &&
                   as<UnaryExpr>(complex->imag);
          });
  inspect(parser,
          "subroutine s(x)\ninteger :: x\ninteger,pointer :: p => null()\n"
          "integer :: a = 1\nintent(in) :: x\nend\n",
          [](const Model& m) {
            const auto* s =
                m.units.size() == 1 ? as<SubroutineUnit>(m.units[0]) : nullptr;
            if (!s || s->body.size() != 4) return false;
            const auto* p = as<TypeDecl>(s->body[1]);
            const auto* a = as<TypeDecl>(s->body[2]);
            const auto* intent = as<AttrDecl>(s->body[3]);
            return p && p->declarators.size() == 1 &&
                   p->declarators[0]->pointerInit &&
                   as<NameRef>(p->declarators[0]->init) && a &&
                   a->declarators.size() == 1 &&
                   !a->declarators[0]->pointerInit &&
                   as<IntLit>(a->declarators[0]->init) && intent &&
                   intent->keyword == "intent" && intent->qualifier == "in" &&
                   intent->items.size() == 1 && intent->items[0] == "x";
          });
  // A statement may open on a name spelled like a keyword.
  inspect(
      parser,
      "program p\nif = 1\nif(1) = 2\nreal &\n %x = 3\ndata => q\n"
      "do: do\nexit do\nend do do\nif (a) call = 4\ncall f\n"
      "10 end = 5\nend\n",
      [](const Model& m) {
        const auto* p =
            m.units.size() == 1 ? as<MainProgramUnit>(m.units[0]) : nullptr;
        if (!p || p->body.size() != 8) return false;
        const auto* action = as<IfStmt>(p->body[5]);
        const auto* labelled = as<LabelledStmt>(p->body[7]);
        const auto* pointer = as<PointerAssignStmt>(p->body[3]);
        const auto* loop = as<DoStmt>(p->body[4]);
        const auto* call = as<CallStmt>(p->body[6]);
        if (!action || !labelled || !pointer || !loop || !call) return false;
        std::string targets;
        for (const auto* statement : {p->body[0], p->body[1], p->body[2],
                                      action->action, labelled->statement}) {
          const auto* assign = as<AssignStmt>(statement);
          const auto* target = assign ? as<NameRef>(assign->target) : nullptr;
          if (!target) return false;
          targets += target->name + (target->args.empty() ? "" : "()") +
                     (target->fields.empty() ? " " : "% ");
        }
        return targets == "if if() real% call end " &&
               as<NameRef>(pointer->target) &&
               as<NameRef>(pointer->target)->name == "data" &&
               loop->name == "do" && loop->endName == "do" &&
               call->name == "f" && labelled->label == "10";
      });
  for (const auto* source :
       {"program p\nx = a < b < c\nend\n", "program p\nx = a.eq.b.ne.c\nend\n",
        "program p\nx\nend\n", "program p\nouter: x = 1\nend\n"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace port_audit
