#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "swift/ast.hpp"
#include "swift/generated/Swift/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void trailing_closure_boundaries(const cursiv::Parser& parser) {
  namespace ast = swift::ast;

  struct Statements {
    const char *text, *nextName;
  };
  for (const Statements c : {
           Statements{"let sortedNumbers = numbers.sorted { $0 > $1 }\n"
                      "print(sortedNumbers)\n",
                      "print"},
           Statements{"numbers.sorted { $0 > $1 }\nprint(sortedNumbers)\n",
                      "print"},
           Statements{"foo {}\nbar()\n", "bar"},
           Statements{"foo { foo() }\nbar()\n", "bar"},
           Statements{
               "printTwoStrings { (_ x: String, _ y: String) in print(x, y) }\n"
               "print(1)\n",
               "print"},
           Statements{"numbers.map({ (number: Int) -> Int in return number })\n"
                      "print(1)\n",
                      "print"},
           Statements{"numbers.map({ number in 3 * number })\nprint(1)\n",
                      "print"},
       }) {
    const auto r = cursiv::test::expectCleanParse(parser, c.text);
    auto* file = as<ast::File>(r.value);
    CHECK(file && file->statements.size() == 2);
    if (!file || file->statements.size() != 2) continue;
    auto* second = as<ast::ExprStmt>(file->statements[1]);
    auto* call = second ? as<ast::CallExpr>(second->value) : nullptr;
    auto* name = call ? as<ast::Ident>(call->callee) : nullptr;
    CHECK(name && name->name == c.nextName &&
          call->labeledTrailingClosures.empty());
  }
  struct Label {
    const char *text, *name;
  };
  for (const Label c : {
           Label{"foo {} label: {}\n", "label"},
           Label{"foo {} label : {}\n", "label"},
           Label{"foo {} label\n: {}\n", "label"},
           Label{"foo {}\nlabel: {}\n", "label"},
           Label{"foo {} label /* reason */ : {}\n", "label"},
           Label{"foo {} label :\n{}\n", "label"},
           Label{"foo {} label : /* reason */ {}\n", "label"},
           Label{"foo {} `class` : {}\n", "class"},
       }) {
    const auto r = cursiv::test::expectCleanParse(parser, c.text);
    auto* file = as<ast::File>(r.value);
    auto* statement = file && file->statements.size() == 1
                          ? as<ast::ExprStmt>(file->statements[0])
                          : nullptr;
    auto* call = statement ? as<ast::CallExpr>(statement->value) : nullptr;
    auto* label = call && call->labeledTrailingClosures.size() == 1
                      ? call->labeledTrailingClosures[0]
                      : nullptr;
    CHECK(call && call->trailingClosure && label && label->label == c.name &&
          label->parent == call && label->closure &&
          label->closure->parent == label);
  }
  struct LabeledLoop {
    const char* text;
    bool isWhile;
  };
  for (const LabeledLoop c : {
           LabeledLoop{"f {}\nloop: while true {}\n", true},
           LabeledLoop{"f() {}\nloop: while true {}\n", true},
           LabeledLoop{"f {}\nloop: for x in items {}\n", false},
           LabeledLoop{"f() {}\nloop: for x in items {}\n", false},
       }) {
    const auto r = cursiv::test::expectCleanParse(parser, c.text);
    auto* file = as<ast::File>(r.value);
    auto* first = file && file->statements.size() == 2
                      ? as<ast::ExprStmt>(file->statements[0])
                      : nullptr;
    auto* call = first ? as<ast::CallExpr>(first->value) : nullptr;
    auto* label = file && file->statements.size() == 2
                      ? as<ast::LabeledStmt>(file->statements[1])
                      : nullptr;
    CHECK(call && call->trailingClosure &&
          call->labeledTrailingClosures.empty() && label &&
          label->label == "loop" && label->parent == file && label->body &&
          label->body->parent == label);
    auto* whileLoop = label ? as<ast::WhileStmt>(label->body) : nullptr;
    auto* forLoop = label ? as<ast::ForInStmt>(label->body) : nullptr;
    if (c.isWhile) {
      auto* condition = whileLoop && whileLoop->conditions.size() == 1
                            ? whileLoop->conditions[0]
                            : nullptr;
      auto* value = condition ? as<ast::BoolLit>(condition->expr) : nullptr;
      CHECK(value && value->value && whileLoop->body &&
            whileLoop->body->statements.empty());
    } else {
      auto* pattern =
          forLoop ? as<ast::IdentifierPattern>(forLoop->pattern) : nullptr;
      auto* collection =
          forLoop ? as<ast::Ident>(forLoop->collection) : nullptr;
      CHECK(pattern && pattern->name == "x" && collection &&
            collection->name == "items" && forLoop->body &&
            forLoop->body->statements.empty());
    }
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(parser, "foo {} struct: {} in: {}\n");
    auto* file = as<ast::File>(r.value);
    auto* statement = file && file->statements.size() == 1
                          ? as<ast::ExprStmt>(file->statements[0])
                          : nullptr;
    auto* call = statement ? as<ast::CallExpr>(statement->value) : nullptr;
    CHECK(call && call->labeledTrailingClosures.size() == 2 &&
          call->labeledTrailingClosures[0]->label == "struct" &&
          call->labeledTrailingClosures[1]->label == "in");
  }
}

// Constructs that open on the same words, one line for each reading.
inline void shared_openings(const cursiv::Parser& parser) {
  namespace ast = swift::ast;

  const auto labels = cursiv::test::expectCleanParse(
      parser,
      "f(a:if:)\nf(a: 1, if: 2)\nx.g(_:)\nx.g(_: 1)\nx.init(a:)\n"
      "x.init(a: 1)\n");
  auto* file = as<ast::File>(labels.value);
  REQUIRE(file && file->statements.size() == 6);
  auto value = [&](std::size_t i) -> ast::Expr* {
    auto* statement = as<ast::ExprStmt>(file->statements[i]);
    return statement ? statement->value : nullptr;
  };
  auto* name = as<ast::Ident>(value(0));
  CHECK(name && name->argumentLabels.size() == 2 &&
        name->argumentLabels[0] == "a" && name->argumentLabels[1] == "if");
  auto* call = as<ast::CallExpr>(value(1));
  CHECK(call && as<ast::Ident>(call->callee) && call->args.size() == 2 &&
        call->args[1]->label == "if" && as<ast::IntLit>(call->args[1]->value));
  auto* member = as<ast::MemberExpr>(value(2));
  CHECK(member && member->argumentLabels.size() == 1 &&
        member->argumentLabels[0] == "_");
  call = as<ast::CallExpr>(value(3));
  CHECK(call && as<ast::MemberExpr>(call->callee) && call->args.size() == 1);
  auto* init = as<ast::InitExpr>(value(4));
  CHECK(init && init->argumentLabels.size() == 1);
  call = as<ast::CallExpr>(value(5));
  CHECK(call && as<ast::InitExpr>(call->callee) && call->args.size() == 1);

  const auto variables = cursiv::test::expectCleanParse(
      parser,
      "var a: Int = f { 1 }\nvar b = f { 1 } { didSet {} }\n"
      "var c = 1, d: Int = f { 1 }\nvar (e, _) = f { 1 }\n"
      "let g: Int = f { 1 }\nvar h: T?? { get }\n");
  file = as<ast::File>(variables.value);
  REQUIRE(file && file->statements.size() == 6);
  const struct {
    std::size_t bindings;
    bool closure;
    const char* accessor;
  } expected[] = {{1, false, ""},
                  {1, true, "didSet"},
                  {2, true, nullptr},
                  {1, true, nullptr},
                  {1, true, nullptr},
                  {1, false, "get"}};
  for (std::size_t i = 0; i < 6; ++i) {
    auto* variable = as<ast::VariableDecl>(file->statements[i]);
    REQUIRE(variable && variable->bindings.size() == expected[i].bindings);
    CHECK(variable->isConstant == (i == 4));
    auto* closure = as<ast::CallExpr>(variable->bindings.back()->initializer);
    CHECK((closure && closure->trailingClosure) == expected[i].closure);
    REQUIRE(variable->accessors.size() == (expected[i].accessor ? 1u : 0u));
    CHECK(!expected[i].accessor ||
          variable->accessors[0]->kind == expected[i].accessor);
  }
}

inline void run() {
  auto parser = swift::generated::Swift::createParser();
  trailing_closure_boundaries(*parser);
  shared_openings(*parser);

  namespace ast = swift::ast;

  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "let f = { [weak self, unowned(unsafe) owner] in self?.foo() }\n");

    auto* d = as<ast::File>(r.value);
    auto* v = d && !d->statements.empty()
                  ? as<ast::VariableDecl>(d->statements[0])
                  : nullptr;
    auto* c = v && !v->bindings.empty()
                  ? as<ast::ClosureExpr>(v->bindings[0]->initializer)
                  : nullptr;
    CHECK(c && c->captures.size() == 2 && c->captures[0]->specifier == "weak" &&
          c->captures[1]->specifier == "unowned(unsafe)");
  }
  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "let a = try? f()\nlet b = try! f()\nlet s = "
        "#\"hello\"#\nfunc f(_ x: inout Int) {}\n");

    auto* d = as<ast::File>(r.value);
    if (d && d->statements.size() == 4) {
      auto* va = as<ast::VariableDecl>(d->statements[0]);
      auto* vb = as<ast::VariableDecl>(d->statements[1]);
      auto* vs = as<ast::VariableDecl>(d->statements[2]);
      auto* fn = as<ast::FunctionDecl>(d->statements[3]);
      CHECK(va && as<ast::TryExpr>(va->bindings[0]->initializer) &&
            as<ast::TryExpr>(va->bindings[0]->initializer)->kind == "try?");
      CHECK(vb && as<ast::TryExpr>(vb->bindings[0]->initializer) &&
            as<ast::TryExpr>(vb->bindings[0]->initializer)->kind == "try!");
      CHECK(vs && as<ast::RawStringLit>(vs->bindings[0]->initializer) &&
            as<ast::RawStringLit>(vs->bindings[0]->initializer)->text ==
                "#\"hello\"#");
      CHECK(fn && fn->params.size() == 1 && fn->params[0]->inoutFlag);
    } else
      CHECK(!"four declarations");
  }
  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "#if swift(>=5.3)\nlet x = 1\n#endif\n#sourceLocation(file: "
        "\"x.swift\", line: 1)\n");

    auto* d = as<ast::File>(r.value);
    auto* c = d && !d->statements.empty()
                  ? as<ast::IfConfigStmt>(d->statements[0])
                  : nullptr;
    auto* cond = c && !c->branches.empty()
                     ? as<ast::PlatformCondition>(c->branches[0]->condition)
                     : nullptr;
    CHECK(cond && cond->argument == ">=5.3" &&
          c->branches[0]->body.size() == 1);
    auto* line = d && d->statements.size() == 2
                     ? as<ast::LineControlStmt>(d->statements[1])
                     : nullptr;
    CHECK(line && line->fileName == "x.swift" && line->line == "1");
  }
  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "struct S { var x: Int { mutating get { return 1 } "
        "nonmutating set {} } }\n");

    auto* d = as<ast::File>(r.value);
    auto* s = d && !d->statements.empty()
                  ? as<ast::StructDecl>(d->statements[0])
                  : nullptr;
    auto* v = s && !s->members.empty() ? as<ast::VariableDecl>(s->members[0])
                                       : nullptr;
    CHECK(v && v->accessors.size() == 2 &&
          v->accessors[0]->mutability == "mutating" &&
          v->accessors[1]->mutability == "nonmutating");
  }

  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "let literal = 42\nlet plain = f()\nlet chain = try? f() + try! g()\n"
        "let grouped = (1 + 2) * 3\nlet cast = x as? Int\n"
        "let test = x is Int\nlet choice = flag ? 1 : try? f()\n");

    auto* d = as<ast::File>(r.value);
    auto init = [&](std::size_t i) -> ast::Expr* {
      auto* v = d && i < d->statements.size()
                    ? as<ast::VariableDecl>(d->statements[i])
                    : nullptr;
      return v && v->bindings.size() == 1 ? v->bindings[0]->initializer
                                          : nullptr;
    };
    CHECK(d && d->statements.size() == 7 && as<ast::IntLit>(init(0)) &&
          as<ast::CallExpr>(init(1)));
    auto* chain = as<ast::BinaryChainExpr>(init(2));
    auto* first = chain ? as<ast::TryExpr>(chain->first) : nullptr;
    auto* plus = chain && chain->items.size() == 1
                     ? as<ast::BinaryOp>(chain->items[0])
                     : nullptr;
    CHECK(first && first->kind == "try?" && plus && plus->op == "+" &&
          as<ast::TryExpr>(plus->operand) &&
          as<ast::TryExpr>(plus->operand)->kind == "try!" &&
          as<ast::CallExpr>(as<ast::TryExpr>(plus->operand)->operand));
    auto* grouped = as<ast::BinaryChainExpr>(init(3));
    auto* inner = grouped ? as<ast::BinaryChainExpr>(grouped->first) : nullptr;
    auto* times = grouped && grouped->items.size() == 1
                      ? as<ast::BinaryOp>(grouped->items[0])
                      : nullptr;
    CHECK(inner && inner->items.size() == 1 && times && times->op == "*");
    auto* cast = as<ast::BinaryChainExpr>(init(4));
    auto* asOp = cast && cast->items.size() == 1
                     ? as<ast::AsCastOp>(cast->items[0])
                     : nullptr;
    CHECK(asOp && asOp->marker && *asOp->marker == "?" && asOp->type);
    auto* test = as<ast::BinaryChainExpr>(init(5));
    auto* isOp = test && test->items.size() == 1
                     ? as<ast::IsCastOp>(test->items[0])
                     : nullptr;
    CHECK(isOp && isOp->type);
    auto* choice = as<ast::BinaryChainExpr>(init(6));
    auto* ternary = choice && choice->items.size() == 1
                        ? as<ast::TernaryOp>(choice->items[0])
                        : nullptr;
    CHECK(ternary && ternary->thenExpr && as<ast::TryExpr>(ternary->operand) &&
          as<ast::TryExpr>(ternary->operand)->kind == "try?");
  }
  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "struct S { var x: Int { @foo mutating get { return 1 } "
        "@bar nonmutating set(value) {} }\n"
        "var y: Int { willSet(next) {} didSet(old) {} } }\n"
        "protocol P { var value: Int { get set } }\n");

    auto* d = as<ast::File>(r.value);
    auto* s = d && !d->statements.empty()
                  ? as<ast::StructDecl>(d->statements[0])
                  : nullptr;
    auto* x = s && s->members.size() == 2 ? as<ast::VariableDecl>(s->members[0])
                                          : nullptr;
    auto* y = s && s->members.size() == 2 ? as<ast::VariableDecl>(s->members[1])
                                          : nullptr;
    auto* get = x && x->accessors.size() == 2 ? x->accessors[0] : nullptr;
    auto* set = x && x->accessors.size() == 2 ? x->accessors[1] : nullptr;
    CHECK(get && get->kind == "get" && get->mutability == "mutating" &&
          get->attributes.size() == 1 && get->hasBody &&
          get->body.size() == 1 && set && set->kind == "set" &&
          set->mutability == "nonmutating" && set->attributes.size() == 1 &&
          set->parameterName && *set->parameterName == "value" &&
          set->hasBody && set->body.empty());
    auto* will = y && y->accessors.size() == 2 ? y->accessors[0] : nullptr;
    auto* did = y && y->accessors.size() == 2 ? y->accessors[1] : nullptr;
    CHECK(will && will->kind == "willSet" && will->parameterName &&
          *will->parameterName == "next" && will->hasBody && did &&
          did->kind == "didSet" && did->parameterName &&
          *did->parameterName == "old" && did->hasBody);
    auto* p = d && d->statements.size() == 2
                  ? as<ast::ProtocolDecl>(d->statements[1])
                  : nullptr;
    auto* v = p && p->members.size() == 1 ? as<ast::VariableDecl>(p->members[0])
                                          : nullptr;
    CHECK(v && v->accessors.size() == 2 && !v->accessors[0]->hasBody &&
          !v->accessors[1]->hasBody);
  }

  {
    auto r =
        cursiv::test::expectCleanParse(*parser,
                                       "let normal = \"a\\(1)b\"\n"
                                       "let multi = \"\"\"\na\\(2)b\n\"\"\"\n"
                                       "let raw = #\"\"\"\nhello\n\"\"\"#\n"
                                       "let blanks = \"  // a\"\n");

    auto* d = as<ast::File>(r.value);
    auto init = [&](std::size_t i) -> ast::Expr* {
      auto* v = d && i < d->statements.size()
                    ? as<ast::VariableDecl>(d->statements[i])
                    : nullptr;
      return v && v->bindings.size() == 1 ? v->bindings[0]->initializer
                                          : nullptr;
    };
    auto* normal = as<ast::StringLit>(init(0));
    auto* multi = as<ast::StringLit>(init(1));
    auto hasInterpolation = [](ast::StringLit* str) {
      if (!str) return false;
      for (auto* part : str->parts)
        if (part->interpolation) return true;
      return false;
    };
    CHECK(normal && !normal->isMultiline && hasInterpolation(normal) && multi &&
          multi->isMultiline && hasInterpolation(multi));
    auto* raw = as<ast::RawStringLit>(init(2));
    CHECK(raw && raw->text == "#\"\"\"\nhello\n\"\"\"#");
    auto* blanks = as<ast::StringLit>(init(3));
    CHECK(blanks && blanks->parts.size() == 1 &&
          blanks->parts[0]->text == "  // a");
  }
  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "#if os(Linux) && swift(>=5.3)\nlet a = 1\n"
        "#else\nlet a = 2\n#endif\n");

    auto* d = as<ast::File>(r.value);
    auto* config = d && d->statements.size() == 1
                       ? as<ast::IfConfigStmt>(d->statements[0])
                       : nullptr;
    auto* chain = config && config->branches.size() == 2
                      ? as<ast::BinaryChainExpr>(config->branches[0]->condition)
                      : nullptr;
    auto* first = chain ? as<ast::PlatformCondition>(chain->first) : nullptr;
    auto* op = chain && chain->items.size() == 1
                   ? as<ast::BinaryOp>(chain->items[0])
                   : nullptr;
    auto* second = op ? as<ast::PlatformCondition>(op->operand) : nullptr;
    CHECK(first && first->kind == "os" && first->argument == "Linux" && op &&
          op->op == "&&" && second && second->kind == "swift" &&
          second->argument == ">=5.3" &&
          config->branches[0]->body.size() == 1 &&
          config->branches[1]->body.size() == 1);
  }

  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "func f<T, U>() where T == U, T: P {}\n"
        "typealias F = (@foo T, @foo label: T, @foo inout T, "
        "@foo label: inout T) -> U\n");

    auto* d = as<ast::File>(r.value);
    auto* f = d && d->statements.size() == 2
                  ? as<ast::FunctionDecl>(d->statements[0])
                  : nullptr;
    auto* same = f && f->whereClause.size() == 2
                     ? as<ast::SameTypeReq>(f->whereClause[0])
                     : nullptr;
    auto* conform = f && f->whereClause.size() == 2
                        ? as<ast::ConformanceReq>(f->whereClause[1])
                        : nullptr;
    auto named = [](ast::TypeRef* type, const char* name) {
      auto* n = as<ast::NamedType>(type);
      return n && n->name == name;
    };
    CHECK(same && named(same->left, "T") && named(same->right, "U") &&
          conform && named(conform->type, "T") &&
          named(conform->constraint, "P") && same->left->parent == same &&
          same->right->parent == same && conform->type->parent == conform &&
          conform->constraint->parent == conform);
    auto* alias = d && d->statements.size() == 2
                      ? as<ast::TypealiasDecl>(d->statements[1])
                      : nullptr;
    auto* type = alias ? as<ast::FunctionType>(alias->target) : nullptr;
    CHECK(type && type->params.size() == 4 && named(type->result, "U"));
    if (type && type->params.size() == 4) {
      for (std::size_t i = 0; i < 4; ++i) {
        auto* param = type->params[i];
        CHECK(param && param->attributes.size() == 1 &&
              named(param->type, "T") &&
              param->attributes[0]->parent == param &&
              param->type->parent == param && param->inoutFlag == (i >= 2) &&
              bool(param->label) == (i % 2 == 1) &&
              (!(i % 2) || *param->label == "label"));
      }
    }
  }

  {
    auto r =
        cursiv::test::expectCleanParse(*parser,
                                       "#sourceLocation(file: \"\", line: 1)\n"
                                       "#sourceLocation()\n");

    auto* d = as<ast::File>(r.value);
    auto* empty = d && d->statements.size() == 2
                      ? as<ast::LineControlStmt>(d->statements[0])
                      : nullptr;
    auto* reset = d && d->statements.size() == 2
                      ? as<ast::LineControlStmt>(d->statements[1])
                      : nullptr;
    CHECK(empty && empty->fileName && empty->fileName->empty() &&
          empty->line == "1" && reset && !reset->fileName && !reset->line);
  }

  {
    // A keyword guard belongs only at the start of an expression statement:
    // contextual words, escaped names, keyword members and labels stay usable.
    for (auto text :
         {"self.foo()\n", "Self.foo()\n", "open()\n", "final()\n",
          "mutating()\n", "classify()\n", "privateThing()\n", "`class`()\n",
          "value.class()\n", ".class\n", "f(class: value)\n"}) {
      auto r = cursiv::test::expectCleanParse(*parser, text, text);
      auto* d = as<ast::File>(r.value);
      auto* expr = d && d->statements.size() == 1
                       ? as<ast::ExprStmt>(d->statements[0])
                       : nullptr;
      CHECK(expr && expr->value);
    }
  }

  {
    const std::string cases[] = {"#\"a\"b\"#",
                                 "##\"a\"#b\"##",
                                 "#\"\"#",
                                 "##\"\"##",
                                 "#\"\"literal\"#",
                                 "#\"\"\"\na\"b\n\"\"\"#",
                                 "##\"\"\"\na\"\"\"#b\n\"\"\"##",
                                 "#\"" + std::string(8192, '#') + "\"#",
                                 "#\"" + std::string(100000, 'x') + "\"#"};
    for (const auto& raw : cases) {
      const auto source = "let s = " + raw + "\n";
      auto r = cursiv::test::expectCleanParse(*parser, source);
      auto* d = as<ast::File>(r.value);
      auto* v = d && d->statements.size() == 1
                    ? as<ast::VariableDecl>(d->statements[0])
                    : nullptr;
      auto* s = v && v->bindings.size() == 1
                    ? as<ast::RawStringLit>(v->bindings[0]->initializer)
                    : nullptr;
      CHECK(s && s->text == raw);
    }
    auto r = cursiv::test::expectCleanParse(
        *parser, "let a = #\"first\"#\nlet b = #\"second\"#\n");
    auto* d = as<ast::File>(r.value);
    auto* a = d && d->statements.size() == 2
                  ? as<ast::VariableDecl>(d->statements[0])
                  : nullptr;
    auto* b = d && d->statements.size() == 2
                  ? as<ast::VariableDecl>(d->statements[1])
                  : nullptr;
    auto* first = a && a->bindings.size() == 1
                      ? as<ast::RawStringLit>(a->bindings[0]->initializer)
                      : nullptr;
    auto* second = b && b->bindings.size() == 1
                       ? as<ast::RawStringLit>(b->bindings[0]->initializer)
                       : nullptr;
    CHECK(first && second && first->text == "#\"first\"#" &&
          second->text == "#\"second\"#");
  }

  {
    for (auto raw : {"#\"a\"b\"#", "##\"a\"#b\"##"}) {
      const auto source = "@attr(" + std::string(raw) + ") func f() {}\n";
      auto r = cursiv::test::expectCleanParse(*parser, source);
      auto* d = as<ast::File>(r.value);
      auto* f = d && d->statements.size() == 1
                    ? as<ast::FunctionDecl>(d->statements[0])
                    : nullptr;
      auto* args =
          f && f->attributes.size() == 1 ? f->attributes[0]->rawArgs : nullptr;
      CHECK(args && args->children.size() == 1 &&
            r.cst().text(args->children[0]->cstNodeId) == raw);
    }
  }

  {
    auto r = cursiv::test::expectCleanParse(
        *parser,
        "do {} catch {}\n"
        "f(catch: 1, in: 2, where: 3, default: 4, as: 5, operator: 6)\n");
    auto* d = as<ast::File>(r.value);
    auto* stmt = d && d->statements.size() == 2
                     ? as<ast::DoStmt>(d->statements[0])
                     : nullptr;
    auto* expr = d && d->statements.size() == 2
                     ? as<ast::ExprStmt>(d->statements[1])
                     : nullptr;
    auto* call = expr ? as<ast::CallExpr>(expr->value) : nullptr;
    CHECK(stmt && stmt->catches.size() == 1 && call && call->args.size() == 6);
    const char* labels[] = {"catch",   "in", "where",
                            "default", "as", "operator"};
    if (call && call->args.size() == 6) {
      for (std::size_t i = 0; i < 6; ++i) {
        CHECK(call->args[i]->label == labels[i] &&
              as<ast::IntLit>(call->args[i]->value));
      }
    }
  }

  {
    const char* inputs[] = {"@first @second let x = 1\n",
                            "@first @second func f() {}\n",
                            "@first @second enum E {}\n",
                            "@first @second struct S {}\n",
                            "@first @second class C {}\n",
                            "@first @second protocol P {}\n",
                            "@first @second extension C {}\n",
                            "@first @second typealias T = Int\n",
                            "@first @second import Foundation\n"};
    const cursiv::AstTypeTag* types[] = {
        &cursiv::kAstTypeTag<ast::VariableDecl>,
        &cursiv::kAstTypeTag<ast::FunctionDecl>,
        &cursiv::kAstTypeTag<ast::EnumDecl>,
        &cursiv::kAstTypeTag<ast::StructDecl>,
        &cursiv::kAstTypeTag<ast::ClassDecl>,
        &cursiv::kAstTypeTag<ast::ProtocolDecl>,
        &cursiv::kAstTypeTag<ast::ExtensionDecl>,
        &cursiv::kAstTypeTag<ast::TypealiasDecl>,
        &cursiv::kAstTypeTag<ast::ImportDecl>};
    for (std::size_t i = 0; i < 9; ++i) {
      auto r = cursiv::test::expectCleanParse(*parser, inputs[i]);
      auto* f = as<ast::File>(r.value);
      auto* stmt = f && f->statements.size() == 1 ? f->statements[0] : nullptr;
      auto* d = stmt && stmt->type == types[i] ? static_cast<ast::Decl*>(stmt)
                                               : nullptr;
      CHECK(d && d->attributes.size() == 2);
      if (d && d->attributes.size() == 2) {
        CHECK(d->attributes[0]->nameParts.size() == 1 &&
              d->attributes[0]->nameParts[0] == "first" &&
              d->attributes[1]->nameParts.size() == 1 &&
              d->attributes[1]->nameParts[0] == "second" &&
              d->attributes[0]->parent == d && d->attributes[1]->parent == d);
      }
    }
    auto r = cursiv::test::expectCleanParse(*parser,
                                            "@outer enum E { @item case a }\n");
    auto* f = as<ast::File>(r.value);
    auto* e = f && f->statements.size() == 1
                  ? as<ast::EnumDecl>(f->statements[0])
                  : nullptr;
    auto* c = e && e->members.size() == 1 ? as<ast::EnumCaseDecl>(e->members[0])
                                          : nullptr;
    CHECK(e && c && e->attributes.size() == 1 && c->attributes.size() == 1 &&
          e->attributes[0]->nameParts[0] == "outer" &&
          c->attributes[0]->nameParts[0] == "item" &&
          c->attributes[0]->parent == c && c->parent == e);
  }

  {
    const char* conditions[][2] = {
        {"swift(>= 5.3)", ">= 5.3"},
        {"canImport(Café.Module, _version: 1.2.3)",
         "Café.Module, _version: 1.2.3"},
        {"compiler(<= -1..2)", "<= -1..2"},
        {"canImport(Foundation\n, _version: \n1.2.3)",
         "Foundation\n, _version: \n1.2.3"},
        {"canImport(Foo /* reason */ Bar)", "Foo /* reason */ Bar"},
        {"canImport(Foo Bar)", "Foo Bar"}};
    for (const auto& row : conditions) {
      const auto source = "#if " + std::string(row[0]) + "\n#endif\n";
      auto r = cursiv::test::expectCleanParse(*parser, source);
      auto* f = as<ast::File>(r.value);
      auto* stmt = f && f->statements.size() == 1
                       ? as<ast::IfConfigStmt>(f->statements[0])
                       : nullptr;
      auto* c = stmt && stmt->branches.size() == 1
                    ? as<ast::PlatformCondition>(stmt->branches[0]->condition)
                    : nullptr;
      CHECK(c && c->argument == row[1]);
    }
  }

  {
    const char* inputs[] = {
        "@tag private(set) final var x: Int = 1\n",
        "@tag public final func f() {}\n", "@tag public required init() {}\n",
        "@tag public final subscript(i: Int) -> Int { get { return 1 } }\n"};
    const cursiv::AstTypeTag* types[] = {
        &cursiv::kAstTypeTag<ast::VariableDecl>,
        &cursiv::kAstTypeTag<ast::FunctionDecl>,
        &cursiv::kAstTypeTag<ast::InitializerDecl>,
        &cursiv::kAstTypeTag<ast::SubscriptDecl>};
    const char* first[] = {"private", "public", "public", "public"};
    const char* second[] = {"final", "final", "required", "final"};
    for (std::size_t i = 0; i < 4; ++i) {
      auto r = cursiv::test::expectCleanParse(*parser, inputs[i]);
      auto* f = as<ast::File>(r.value);
      auto* stmt = f && f->statements.size() == 1 ? f->statements[0] : nullptr;
      auto* d = stmt && stmt->type == types[i] ? static_cast<ast::Decl*>(stmt)
                                               : nullptr;
      CHECK(d && d->attributes.size() == 1 &&
            d->attributes[0]->nameParts.size() == 1 &&
            d->attributes[0]->nameParts[0] == "tag" &&
            d->attributes[0]->parent == d && d->modifiers.size() == 2);
      if (d && d->modifiers.size() == 2) {
        CHECK(d->modifiers[0]->keyword == first[i] &&
              d->modifiers[1]->keyword == second[i] &&
              d->modifiers[0]->parent == d && d->modifiers[1]->parent == d);
        CHECK(i != 0 || d->modifiers[0]->qualifier == "set");
      }
    }
  }

  {
    const char* inputs[] = {"final class C {}\n", "public final class C {}\n",
                            "final public class C {}\n"};
    for (std::size_t i = 0; i < 3; ++i) {
      auto r = cursiv::test::expectCleanParse(*parser, inputs[i]);
      auto* f = as<ast::File>(r.value);
      auto* c = f && f->statements.size() == 1
                    ? as<ast::ClassDecl>(f->statements[0])
                    : nullptr;
      CHECK(c && c->modifiers.size() == (i == 0 ? 1u : 2u) &&
            c->modifiers[i == 1 ? 1 : 0]->keyword == "final" &&
            (i == 0 || c->modifiers[i == 1 ? 0 : 1]->keyword == "public"));
    }
  }
}
}  // namespace audit_regressions
