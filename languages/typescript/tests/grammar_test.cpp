#include "arrow_cases.hpp"
#include "assertion_precedence.hpp"
#include "audit_regressions.hpp"
#include "identifier_cases.hpp"
#include "keyword_cases.hpp"
#include "lexical_cases.hpp"
#include "native_followup.hpp"
#include "resource_cases.hpp"
#include "template_converter_cases.hpp"
#include "yield_cases.hpp"
#include "yield_context_cases.hpp"
// The smoke test of the language: parse every file under example/, the way a
// workspace would build one.

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "typescript/CoreServices.hpp"
#include "typescript/ast.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.path().extension() == ".ts") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<typescript::TypeScriptCoreServices,
                             typescript::TypeScriptSharedCoreServices,
                             typescript::install_core_module>();
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "type Flags<const in out const T> = T; "
        "class C { declare static declare x: number; }");
    const typescript::ast::TypeParam* param = nullptr;
    const typescript::ast::ClassMember* member = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* n = cursiv::ast_cast<typescript::ast::TypeParam>(node))
        param = n;
      if (const auto* n = cursiv::ast_cast<typescript::ast::ClassMember>(node))
        member = n;
    }

    REQUIRE(param);
    REQUIRE(param->isConst());
    REQUIRE(param->isIn());
    REQUIRE(param->isOut());
    REQUIRE(param->modifiers.size() == 4);
    CHECK(param->modifiers[3] == typescript::ast::Modifier::isConst);
    REQUIRE(member);
    REQUIRE(member->isDeclare());
    REQUIRE(member->isStatic());
    REQUIRE(member->modifiers.size() == 3);
    CHECK(member->modifiers[2] == typescript::ast::Modifier::isDeclare);
  }

  typescript_native_followup::run(*language.language.parser);
  typescript_resources::run(language.language);
  typescript_lexical_cases(*language.language.parser);
  typescript_template_converter_cases::run(*language.language.parser);
  assertion_precedence::run(language.language);
  typescript_yield_cases::run(language.language);
  typescript_yield_context_cases::run(language.language);
  typescript_arrow_cases::run(language.language);
  typescript_keyword_cases::run(language.language);
  typescript_identifier_cases::run(language.language);

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<typescript::ast::Program>();
    CHECK(root != nullptr);
  }

  {
    const auto value_of =
        [&](const std::string& stmt) -> const typescript::ast::Expr* {
      static std::vector<std::unique_ptr<std::string>> kept;
      static std::vector<cursiv::ParseResult> results;
      kept.push_back(std::make_unique<std::string>(stmt));
      results.push_back(cursiv::test::expectCleanParse(
          *language.language.parser, *kept.back(), stmt));
      const auto& result = results.back();
      const auto* const program = as<typescript::ast::Program>(result.value);
      if (program == nullptr || program->body.empty()) return nullptr;
      const auto* const varDecl =
          as<typescript::ast::VarDecl>(program->body[0]);
      if (varDecl == nullptr || varDecl->declarations.empty()) return nullptr;
      return varDecl->declarations[0]->init;
    };
    const auto binary =
        [](const typescript::ast::Expr* e,
           const char* op) -> const typescript::ast::BinaryExpr* {
      const auto* const b = as<typescript::ast::BinaryExpr>(e);
      return b != nullptr && b->op == op ? b : nullptr;
    };

    // `a || b ?? c` -- `??` is looser than `||`: `(a || b) ?? c`.
    // (Real TypeScript refuses `a || b ?? c` unparenthesized; parens keep
    // the probe itself valid while still separating the two tiers.)
    {
      const auto* const nc = binary(value_of("let x = (a || b) ?? c;"), "??");
      REQUIRE(nc != nullptr);
      CHECK(binary(nc->left, "||") != nullptr);
    }
    // `a + b as number` is `(a + b) as number`: `as` looser than `+`.
    {
      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, "let x = a + b as number;");

      const auto* const program = as<typescript::ast::Program>(result.value);
      const auto* const varDecl =
          program != nullptr && !program->body.empty()
              ? as<typescript::ast::VarDecl>(program->body[0])
              : nullptr;
      const auto* const asExpr =
          varDecl != nullptr && !varDecl->declarations.empty()
              ? as<typescript::ast::AsExpr>(varDecl->declarations[0]->init)
              : nullptr;
      REQUIRE(asExpr != nullptr);
      CHECK(binary(asExpr->expression, "+") != nullptr);
    }
    // `cond ? a : b as T` is `cond ? a : (b as T)`: `as` tighter than `?:`.
    {
      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, "let x = cond ? a : b as T;");

      const auto* const program = as<typescript::ast::Program>(result.value);
      const auto* const varDecl =
          program != nullptr && !program->body.empty()
              ? as<typescript::ast::VarDecl>(program->body[0])
              : nullptr;
      const auto* const cond =
          varDecl != nullptr && !varDecl->declarations.empty()
              ? as<typescript::ast::ConditionalExpr>(
                    varDecl->declarations[0]->init)
              : nullptr;
      REQUIRE(cond != nullptr);
      CHECK(as<typescript::ast::AsExpr>(cond->alternate) != nullptr);
    }
  }

  // Members, modifiers and type forms that once failed or read as something
  // else: each snippet parses clean to the tree its comment states.
  {
    namespace ast = typescript::ast;
    static std::vector<std::unique_ptr<std::string>> kept;
    static std::vector<cursiv::ParseResult> results;
    const auto program_of = [&](const char* text) -> const ast::Program* {
      kept.push_back(std::make_unique<std::string>(text));
      results.push_back(cursiv::test::expectCleanParse(
          *language.language.parser, *kept.back(), text));
      return as<ast::Program>(results.back().value);
    };
    const auto first_member = [&](const char* text) -> const ast::ClassMember* {
      const auto* const program = program_of(text);
      const auto* const cls = program != nullptr && program->body.size() == 1
                                  ? as<ast::ClassDecl>(program->body[0])
                                  : nullptr;
      return cls != nullptr && cls->members.size() == 1 ? cls->members[0]
                                                        : nullptr;
    };
    const auto first_type_member =
        [&](const char* text) -> const ast::TypeMember* {
      const auto* const program = program_of(text);
      const auto* const decl = program != nullptr && program->body.size() == 1
                                   ? as<ast::InterfaceDecl>(program->body[0])
                                   : nullptr;
      return decl != nullptr && decl->members.size() == 1 ? decl->members[0]
                                                          : nullptr;
    };
    const auto alias_type = [&](const char* text) -> const ast::Type* {
      const auto* const program = program_of(text);
      const auto* const alias = program != nullptr && program->body.size() == 1
                                    ? as<ast::TypeAliasDecl>(program->body[0])
                                    : nullptr;
      return alias != nullptr ? alias->type : nullptr;
    };

    // A modifier word before a name: one member, not a field named after the
    // modifier followed by another.
    const auto* m = first_member("class A { readonly type: string; }");
    REQUIRE(m != nullptr);
    REQUIRE(m->isReadonly);
    m = first_member("class A { static async *g() {} }");
    REQUIRE(m != nullptr);
    REQUIRE(m->isStatic());
    REQUIRE(m->isAsync);
    REQUIRE(m->isGenerator);
    m = first_member("class A { declare x: number; }");
    REQUIRE(m != nullptr);
    REQUIRE(m->isDeclare());
    m = first_member("class A { x!: number; }");
    REQUIRE(m != nullptr);
    REQUIRE(m->definite);
    m = first_member("class A { x?(): void; }");
    REQUIRE(m != nullptr);
    REQUIRE(m->isMethod);
    REQUIRE(m->optional);
    m = first_member("class A { constructor(public readonly x: number) {} }");
    REQUIRE(m != nullptr);
    REQUIRE(m->params.size() == 1);
    REQUIRE(m->params[0]->isReadonly);
    CHECK(m->params[0]->accessibility == "public");
    m = first_member("abstract class A { abstract if(): void; }");
    REQUIRE(m != nullptr);
    REQUIRE(m->abstractDecl != nullptr);
    CHECK(m->abstractDecl->name == "if");
    m = first_member("abstract class A { abstract get x(): number; }");
    REQUIRE(m != nullptr);
    REQUIRE(m->abstractDecl != nullptr);
    REQUIRE(m->abstractDecl->isGetter);
    m = first_member("abstract class A { abstract readonly x: number; }");
    REQUIRE(m != nullptr);
    REQUIRE(m->abstractDecl != nullptr);
    REQUIRE(m->abstractDecl->declaration != nullptr);
    REQUIRE(m->abstractDecl->declaration->isReadonly);

    const auto* t = first_type_member("interface I { get x(): number; }");
    REQUIRE(t != nullptr);
    REQUIRE(t->isGetter);
    t = first_type_member("interface I { readonly [k: string]: number; }");
    REQUIRE(t != nullptr);
    REQUIRE(t->isIndex);
    REQUIRE(t->readonly_);

    // `[K in T]` is a mapped type whatever `T` is, and keeps its modifiers.
    const auto* mapped = as<ast::MappedType>(
        alias_type("type M = { -readonly [K in Keys]-?: V };"));
    REQUIRE(mapped != nullptr);
    CHECK(mapped->readonlyMod == "-readonly");
    CHECK(mapped->optionalMod == "-?");
    CHECK(mapped->name == "K");
    mapped = as<ast::MappedType>(
        alias_type("type M = { [K in keyof T as Foo<K>]: T[K] };"));
    REQUIRE(mapped != nullptr);
    REQUIRE(mapped->nameType != nullptr);
    const auto* readonly_type =
        as<ast::ReadonlyType>(alias_type("type R = readonly string[];"));
    REQUIRE(readonly_type != nullptr);
    REQUIRE(as<ast::IndexedType>(readonly_type->operand) != nullptr);

    const auto imports = [&](const char* text) -> const ast::ImportStmt* {
      const auto* const program = program_of(text);
      return program != nullptr && program->body.size() == 1
                 ? as<ast::ImportStmt>(program->body[0])
                 : nullptr;
    };
    const auto* imp = imports("import type { x as y } from \"m\";");
    REQUIRE(imp != nullptr);
    REQUIRE(imp->isTypeOnly);
    REQUIRE(imp->specifiers.size() == 1);
    imp = imports("import type from \"m\";");
    REQUIRE(imp != nullptr);
    REQUIRE(!imp->isTypeOnly);
    REQUIRE(imp->specifiers.size() == 1);
    CHECK(imp->specifiers[0]->local == "type");
    const auto* const program = program_of("export type { T };");
    const auto* const exp = program != nullptr && program->body.size() == 1
                                ? as<ast::ExportStmt>(program->body[0])
                                : nullptr;
    REQUIRE(exp != nullptr);
    CHECK(exp->isTypeOnly);
  }

  // Additional constructs beyond the source grammar: each snippet
  // parses clean to the tree its failure message states.
  {
    namespace ast = typescript::ast;
    static std::vector<std::unique_ptr<std::string>> kept;
    static std::vector<cursiv::ParseResult> results;
    const auto program_of = [&](const char* text) -> const ast::Program* {
      kept.push_back(std::make_unique<std::string>(text));
      results.push_back(cursiv::test::expectCleanParse(
          *language.language.parser, *kept.back(), text));
      return as<ast::Program>(results.back().value);
    };
    const auto stmt_of = [&](const char* text) -> const ast::Stmt* {
      const auto* const program = program_of(text);
      return program != nullptr && program->body.size() == 1 ? program->body[0]
                                                             : nullptr;
    };
    const auto init_of = [&](const char* text) -> const ast::Expr* {
      const auto* const decl = as<ast::VarDecl>(stmt_of(text));
      return decl != nullptr && decl->declarations.size() == 1
                 ? decl->declarations[0]->init
                 : nullptr;
    };
    const auto alias_of = [&](const char* text) -> const ast::Type* {
      const auto* const alias = as<ast::TypeAliasDecl>(stmt_of(text));
      return alias != nullptr ? alias->type : nullptr;
    };
    const auto return_of = [&](const char* text) -> const ast::Type* {
      const auto* const fn = as<ast::FunctionDecl>(stmt_of(text));
      return fn != nullptr ? fn->returnType : nullptr;
    };

    // Conditional types nest on the false branch; `infer` takes a constraint.
    const auto* cond = as<ast::ConditionalType>(alias_of(
        "type A<T> = T extends string ? 1 : T extends number ? 2 : 3;"));
    REQUIRE(cond != nullptr);
    REQUIRE(as<ast::TypeRef>(cond->checkType) != nullptr);
    REQUIRE(as<ast::PredefinedType>(cond->extendsType) != nullptr);
    REQUIRE(as<ast::ConditionalType>(cond->falseType) != nullptr);
    cond = as<ast::ConditionalType>(alias_of(
        "type A<T> = T extends [infer H extends string] ? H : never;"));
    const auto* const tuple =
        cond != nullptr ? as<ast::TupleType>(cond->extendsType) : nullptr;
    const auto* const infer = tuple != nullptr && tuple->elements.size() == 1
                                  ? as<ast::InferType>(tuple->elements[0])
                                  : nullptr;
    REQUIRE(infer != nullptr);
    REQUIRE(infer->typeParam != nullptr);
    REQUIRE(infer->typeParam->constraint != nullptr);

    const auto* const tpl =
        as<ast::TemplateLiteralType>(alias_of("type A = `a${T}b${U}c`;"));
    REQUIRE(tpl != nullptr);
    REQUIRE(tpl->quasis.size() == 3);
    REQUIRE(tpl->types.size() == 2);
    CHECK(tpl->quasis[1] == "b");

    const auto* const labeled = as<ast::TupleType>(
        alias_of("type A = [a: string, b?: number, ...rest: T[]];"));
    const auto* const member =
        labeled != nullptr && labeled->elements.size() == 3
            ? as<ast::NamedTupleMember>(labeled->elements[2])
            : nullptr;
    REQUIRE(member != nullptr);
    REQUIRE(member->rest);
    CHECK(member->name == "rest");
    REQUIRE(as<ast::NamedTupleMember>(labeled->elements[1]) != nullptr);
    REQUIRE(as<ast::NamedTupleMember>(labeled->elements[1])->optional);
    const auto* const bare =
        as<ast::TupleType>(alias_of("type A = [string?, ...T[]];"));
    REQUIRE(bare != nullptr);
    REQUIRE(bare->elements.size() == 2);
    REQUIRE(as<ast::OptionalType>(bare->elements[0]) != nullptr);
    REQUIRE(as<ast::RestType>(bare->elements[1]) != nullptr);

    // A predicate takes a whole type; `asserts` may have no `is`.
    const auto* pred = as<ast::TypePredicateType>(
        return_of("function f(x): x is string | number {}"));
    REQUIRE(pred != nullptr);
    REQUIRE(!pred->asserts);
    REQUIRE(as<ast::TypeBinExpr>(pred->type) != nullptr);
    pred = as<ast::TypePredicateType>(return_of("function f(x): asserts x {}"));
    REQUIRE(pred != nullptr);
    REQUIRE(pred->asserts);
    REQUIRE(pred->type == nullptr);
    pred = as<ast::TypePredicateType>(
        return_of("function f(this: A): asserts this is B {}"));
    REQUIRE(pred != nullptr);
    REQUIRE(pred->asserts);
    REQUIRE(as<ast::ThisType>(pred->param) != nullptr);
    REQUIRE(as<ast::ThisType>(return_of("function f(): this {}")) != nullptr);

    const auto* const ctor =
        as<ast::ConstructorType>(alias_of("type A = abstract new () => T;"));
    REQUIRE(ctor != nullptr);
    REQUIRE(ctor->isAbstract);
    const auto* const imported =
        as<ast::ImportType>(alias_of("type A = typeof import(\"m\").B.C<D>;"));
    REQUIRE(imported != nullptr);
    REQUIRE(imported->isTypeOf);
    CHECK(imported->qualifier == "B.C");
    REQUIRE(imported->typeArgs.size() == 1);
    const auto* const negative =
        as<ast::PredefinedType>(alias_of("type A = -1;"));
    REQUIRE(negative != nullptr);
    CHECK(negative->name == "-1");

    // `as` and `satisfies` stand on the relational level.
    const auto* const eq = as<ast::BinaryExpr>(init_of("let x = a == b as T;"));
    REQUIRE(eq != nullptr);
    CHECK(eq->op == "==");
    REQUIRE(as<ast::AsExpr>(eq->right) != nullptr);
    // The type after `as` goes on where the text does.
    for (const char* text : {"let x = a as B | C;", "let x = a as string & C;",
                             "let x = a as (B) | C;", "let x = a as B[] | C;",
                             "let x = a satisfies {} | C;"}) {
      const auto* const value = init_of(text);
      const auto* const assertion = as<ast::AsExpr>(value);
      const auto* const satisfied = as<ast::SatisfiesExpr>(value);
      CHECK((assertion && as<ast::TypeBinExpr>(assertion->target)) ||
            (satisfied && as<ast::TypeBinExpr>(satisfied->target)));
    }
    {
      const auto result = cursiv::test::expectCleanParse(
          *language.language.parser, "x = a as B<C, D>\ny = c;");
      const auto* const program = as<ast::Program>(result.value);
      CHECK(program && program->body.size() == 2);
    }
    const auto* const land =
        as<ast::BinaryExpr>(init_of("let x = a && b satisfies T;"));
    REQUIRE(land != nullptr);
    REQUIRE(as<ast::SatisfiesExpr>(land->right) != nullptr);
    const auto* const plus =
        as<ast::SatisfiesExpr>(init_of("let x = a + b satisfies T;"));
    REQUIRE(plus != nullptr);
    REQUIRE(as<ast::BinaryExpr>(plus->expression) != nullptr);

    const auto* meta = as<ast::MetaProperty>(init_of("let x = new.target;"));
    REQUIRE(meta != nullptr);
    CHECK(meta->meta == "new");
    CHECK(meta->property == "target");
    const auto* const url =
        as<ast::MemberExpr>(init_of("let x = import.meta.url;"));
    meta = url != nullptr ? as<ast::MetaProperty>(url->object) : nullptr;
    REQUIRE(meta != nullptr);
    CHECK(meta->meta == "import");
    CHECK(meta->property == "meta");
    REQUIRE(as<ast::ImportCallExpr>(init_of("let x = import(\"m\");")) !=
            nullptr);

    // A generic arrow is not a cast of an arrow; a cast takes a unary operand.
    const auto* const arrow =
        as<ast::ArrowFunctionExpr>(init_of("let f = <T>(x: T) => x;"));
    REQUIRE(arrow != nullptr);
    REQUIRE(arrow->typeParams.size() == 1);
    const auto* const sum = as<ast::BinaryExpr>(init_of("let x = <T>y + z;"));
    REQUIRE(sum != nullptr);
    REQUIRE(as<ast::TypeAssertionExpr>(sum->left) != nullptr);

    // Ambient and module declarations.
    const auto* mod =
        as<ast::NamespaceDecl>(stmt_of("declare module \"m\" { }"));
    REQUIRE(mod != nullptr);
    REQUIRE(mod->isDeclare);
    CHECK(mod->kind == "module");
    CHECK(mod->name == "\"m\"");
    mod = as<ast::NamespaceDecl>(stmt_of("declare global { interface W { } }"));
    REQUIRE(mod != nullptr);
    CHECK(mod->kind == "global");
    REQUIRE(mod->body.size() == 1);
    mod = as<ast::NamespaceDecl>(stmt_of("module M.N { }"));
    REQUIRE(mod != nullptr);
    REQUIRE(!mod->isDeclare);
    CHECK(mod->name == "M.N");
    const auto* const fn =
        as<ast::FunctionDecl>(stmt_of("declare function f(): T;"));
    REQUIRE(fn != nullptr);
    REQUIRE(fn->isDeclare);
    REQUIRE(fn->body == nullptr);
    const auto* const cls =
        as<ast::ClassDecl>(stmt_of("declare abstract class C { }"));
    REQUIRE(cls != nullptr);
    REQUIRE(cls->isDeclare);
    REQUIRE(cls->isAbstract);
    const auto* const decl =
        as<ast::VarDecl>(stmt_of("declare const x: number;"));
    REQUIRE(decl != nullptr);
    REQUIRE(decl->isDeclare);

    const auto* req =
        as<ast::ImportEqualsDecl>(stmt_of("import x = require(\"m\");"));
    REQUIRE(req != nullptr);
    CHECK(req->name == "x");
    CHECK(req->source == "\"m\"");
    const auto* const alias =
        as<ast::ImportEqualsDecl>(stmt_of("import x = N.M;"));
    REQUIRE(alias != nullptr);
    CHECK(alias->entity == "N.M");
    const auto* const equals = as<ast::ExportStmt>(stmt_of("export = x;"));
    REQUIRE(equals != nullptr);
    REQUIRE(equals->isEquals);
    REQUIRE(equals->defaultExpr != nullptr);
    const auto* const ns =
        as<ast::NamespaceExportDecl>(stmt_of("export as namespace N;"));
    REQUIRE(ns != nullptr);
    CHECK(ns->name == "N");
    const auto* const decorated =
        as<ast::ExportStmt>(stmt_of("@dec export class A {}"));
    REQUIRE(decorated != nullptr);
    REQUIRE(decorated->decorators.size() == 1);
    REQUIRE(as<ast::ClassDecl>(decorated->declaration) != nullptr);
    for (const auto* text :
         {"@a export @b class C {}", "@a export default @b class {}"}) {
      const auto result =
          cursiv::test::validationHelper(language.language, text);
      CHECK(result.document->parseResult.accepted
            && !result.document->parseResult.cst().recovered());
      CHECK(result.diagnostics.size() == 1);
      if (result.diagnostics.size() == 1) {
        const auto& diagnostic = result.diagnostics.front();
        CHECK(diagnostic.code
              && *diagnostic.code == "typescript.decorator-position");
        CHECK(diagnostic.range.begin == std::string_view(text).find("@b"));
      }
    }

    for (const auto* text :
         {"export class C {}", "export abstract class C {}", "export let x;",
          "export default abstract class {}", "@dec export default class {}",
          "export default @dec class {}",
          "export default @dec class C extends Base {}"})
      CHECK(cursiv::test::validationHelper(language.language, text)
                .diagnostics.empty());
    const auto* after = as<ast::ExportStmt>(
        stmt_of("export default @factory.dec(1) @other abstract class<T> {}"));
    REQUIRE(after && after->isDefault && after->decorators.empty());
    const auto* defaultClass = as<ast::ClassDecl>(after->declaration);
    REQUIRE(defaultClass && defaultClass->name.empty()
            && defaultClass->isAbstract);
    REQUIRE(defaultClass->decorators.size() == 2
            && defaultClass->typeParams.size() == 1);
    CHECK(as<ast::CallExpr>(defaultClass->decorators[0]) != nullptr);
    CHECK(as<ast::Ident>(defaultClass->decorators[1]) != nullptr);

    // A `type` before a specifier is a modifier or the name, by what follows.
    const auto specifiers = [&](const char* text) -> const ast::ImportStmt* {
      return as<ast::ImportStmt>(stmt_of(text));
    };
    const auto* imp = specifiers("import { type X, y } from \"m\";");
    REQUIRE(imp != nullptr);
    REQUIRE(imp->specifiers.size() == 2);
    REQUIRE(imp->specifiers[0]->isTypeOnly);
    REQUIRE(!imp->specifiers[1]->isTypeOnly);
    imp = specifiers("import { type as as } from \"m\";");
    REQUIRE(imp != nullptr);
    REQUIRE(imp->specifiers.size() == 1);
    REQUIRE(!imp->specifiers[0]->isTypeOnly);
    CHECK(imp->specifiers[0]->imported == "type");
    CHECK(imp->specifiers[0]->local == "as");
    imp = specifiers("import { type as } from \"m\";");
    REQUIRE(imp != nullptr);
    REQUIRE(imp->specifiers.size() == 1);
    REQUIRE(imp->specifiers[0]->isTypeOnly);
    CHECK(imp->specifiers[0]->imported == "as");
    const auto* const out = as<ast::ExportStmt>(stmt_of("export { type X };"));
    REQUIRE(out != nullptr);
    REQUIRE(out->specifiers.size() == 1);
    REQUIRE(out->specifiers[0]->isTypeOnly);

    // Members and signatures.
    const auto class_member = [&](const char* text) -> const ast::ClassMember* {
      const auto* const c = as<ast::ClassDecl>(stmt_of(text));
      return c != nullptr && c->members.size() == 1 ? c->members[0] : nullptr;
    };
    const auto* cm = class_member("abstract class A { abstract x?: T; }");
    REQUIRE(cm != nullptr);
    REQUIRE(cm->abstractDecl != nullptr);
    REQUIRE(cm->abstractDecl->declaration != nullptr);
    REQUIRE(cm->abstractDecl->declaration->declarations[0]->optional);
    cm = class_member("class A { static declare y: number; }");
    REQUIRE(cm != nullptr);
    REQUIRE(cm->isStatic());
    REQUIRE(cm->isDeclare());
    cm = class_member("class A { protected override m(): void {} }");
    REQUIRE(cm != nullptr);
    REQUIRE(cm->isOverride());
    CHECK(cm->accessibility == "protected");
    cm = class_member("class A { [key: string]: number; }");
    REQUIRE(cm != nullptr);
    REQUIRE(cm->isIndex);
    CHECK(cm->indexName == "key");
    cm = class_member("declare class A { get x(): number; }");
    REQUIRE(cm != nullptr);
    REQUIRE(cm->isGetter);
    REQUIRE(cm->body == nullptr);

    const auto* const iface = as<ast::InterfaceDecl>(
        stmt_of("interface I { [type: string]: T; <U>(x: U): U }"));
    REQUIRE(iface != nullptr);
    REQUIRE(iface->members.size() == 2);
    REQUIRE(iface->members[0]->isIndex);
    CHECK(iface->members[0]->indexName == "type");
    REQUIRE(iface->members[1]->isCall);
    REQUIRE(iface->members[1]->typeParams.size() == 1);
    const auto* const lines = as<ast::InterfaceDecl>(stmt_of(
        "interface I {\n a: string\n m(): void\n readonly b?: number\n}"));
    REQUIRE(lines != nullptr);
    REQUIRE(lines->members.size() == 3);

    const auto* const obj =
        as<ast::ObjectLit>(init_of("let o = { m<T>(x: T): T { return x; } };"));
    const auto* const prop = obj != nullptr && obj->properties.size() == 1
                                 ? obj->properties[0]
                                 : nullptr;
    const auto* const method =
        prop != nullptr ? as<ast::FunctionExpr>(prop->value) : nullptr;
    REQUIRE(method != nullptr);
    REQUIRE(prop->isMethod);
    REQUIRE(method->typeParams.size() == 1);
    REQUIRE(method->returnType != nullptr);
    CHECK(results.back().cst().text(method->cstNodeId) ==
          "<T>(x: T): T { return x; }");

    const auto* const plain_obj =
        as<ast::ObjectLit>(init_of("let o = { m(x) { return x; } };"));
    const auto* const plain_method =
        plain_obj != nullptr && plain_obj->properties.size() == 1
            ? as<ast::FunctionExpr>(plain_obj->properties[0]->value)
            : nullptr;
    REQUIRE(plain_method != nullptr);
    REQUIRE(plain_obj->properties[0]->isMethod);
    CHECK(results.back().cst().text(plain_method->cstNodeId) ==
          "(x) { return x; }");

    const auto* const lines_of_calls = as<ast::InterfaceDecl>(
        stmt_of("interface I {\n (a: object): Node\n <T>(a: T): Node[]\n}"));
    REQUIRE(lines_of_calls != nullptr);
    REQUIRE(lines_of_calls->members.size() == 2);
    REQUIRE(lines_of_calls->members[0]->isCall);
    REQUIRE(lines_of_calls->members[1]->isCall);

    // An `extends` that is no type reference is an expression.
    const auto* heritage =
        as<ast::ClassDecl>(stmt_of("class A extends mixin(B, C) {}"));
    REQUIRE(heritage != nullptr);
    REQUIRE(heritage->superClass == nullptr);
    REQUIRE(as<ast::CallExpr>(heritage->superExpr) != nullptr);
    heritage = as<ast::ClassDecl>(stmt_of("class A extends B.C<D> {}"));
    REQUIRE(heritage != nullptr);
    REQUIRE(heritage->superExpr == nullptr);
    REQUIRE(as<ast::TypeRef>(heritage->superClass) != nullptr);

    const auto* const definite = as<ast::VarDecl>(stmt_of("let x!: number;"));
    REQUIRE(definite != nullptr);
    REQUIRE(definite->declarations[0]->definite);
    const auto* const overload =
        as<ast::ExportStmt>(stmt_of("export default function (): T;"));
    REQUIRE(overload != nullptr);
    REQUIRE(overload->isDefault);
    REQUIRE(as<ast::FunctionDecl>(overload->declaration) != nullptr);
    CHECK(as<ast::VarDecl>(stmt_of("let\nx = 1;")) != nullptr);
    CHECK(as<ast::ExprStmt>(stmt_of("let.x;")) != nullptr);
    const auto* const label =
        as<ast::LabeledStmt>(stmt_of("type: for (;;) { break type; }"));
    REQUIRE(label != nullptr);
    CHECK(label->label == "type");

    const auto* const shebang = program_of("#!/usr/bin/env node\nlet x;");
    REQUIRE(shebang != nullptr);
    CHECK(shebang->prologue == "#!/usr/bin/env node");
    REQUIRE(shebang->body.size() == 1);

    const auto* const two = program_of("function f() {} function g() {}");
    REQUIRE(two != nullptr);
    REQUIRE(two->body.size() == 2);

    // Contextual words are names outside their own constructs.
    const auto* const named =
        as<ast::ExprStmt>(stmt_of("declare = readonly + is;"));
    REQUIRE(named != nullptr);
    REQUIRE(as<ast::AssignExpr>(named->expression) != nullptr);
    CHECK(as<ast::ExprStmt>(stmt_of("module.exports = 1;")) != nullptr);
    CHECK(as<ast::ExprStmt>(stmt_of("abstract.run();")) != nullptr);
    CHECK(as<ast::ClassDecl>(stmt_of("abstract class A {}")) != nullptr);

    // Any word is a key; a property with no `:` is a name, with `!` and a
    // default in a pattern.
    const auto* const assigned = as<ast::ExprStmt>(
        stmt_of("({type, class: c, 'd': e, [f]: g, h! = 1, ...i} = {#j: 2});"));
    REQUIRE(assigned != nullptr);
    const auto* const pattern = as<ast::AssignExpr>(assigned->expression);
    REQUIRE(pattern != nullptr);
    const auto* const object = as<ast::ObjectLit>(pattern->target);
    REQUIRE(object != nullptr);
    REQUIRE(object->properties.size() == 6);
    const auto* const alone = as<ast::Ident>(object->properties[0]->value);
    CHECK(object->properties[0]->key == nullptr && alone != nullptr &&
          alone->name == "type");
    const auto* const word = as<ast::Ident>(object->properties[1]->key);
    CHECK(word != nullptr && word->name == "class");
    CHECK(as<ast::StringLit>(object->properties[2]->key) != nullptr);
    CHECK(object->properties[3]->computed);
    const auto* const defaulted =
        as<ast::AssignExpr>(object->properties[4]->value);
    REQUIRE(defaulted != nullptr);
    CHECK(as<ast::NonNullExpr>(defaulted->target) != nullptr);
    CHECK(as<ast::Spread>(object->properties[5]->value) != nullptr);

    // `number` is a type of its own, and a name before a dot, in a heritage
    // clause and as the parameter of a predicate.
    CHECK(as<ast::PredefinedType>(alias_of("type T = number;")) != nullptr);
    const auto* const unique =
        as<ast::PredefinedType>(alias_of("type T = unique symbol;"));
    CHECK(unique != nullptr && unique->unique && unique->name == "symbol");
    const auto* const dotted =
        as<ast::TypeRef>(alias_of("type T = number.x<void>;"));
    REQUIRE(dotted != nullptr);
    CHECK(dotted->name == "number.x" && dotted->typeArgs.size() == 1);
    heritage = as<ast::ClassDecl>(
        stmt_of("class A extends string<T> implements X.Y<Z>, number {}"));
    REQUIRE(heritage != nullptr);
    REQUIRE(as<ast::TypeRef>(heritage->superClass) != nullptr);
    REQUIRE(heritage->implementsClause.size() == 2);
    const auto* const primitive =
        as<ast::TypeRef>(heritage->implementsClause[1]);
    CHECK(primitive != nullptr && primitive->name == "number");
    const auto* const guard = as<ast::FunctionDecl>(
        stmt_of("function f(object): object is T { return true; }"));
    REQUIRE(guard != nullptr);
    const auto* const predicate = as<ast::TypePredicateType>(guard->returnType);
    REQUIRE(predicate != nullptr);
    CHECK(as<ast::TypeRef>(predicate->param) != nullptr);

    const auto* const contract =
        as<ast::ExportStmt>(stmt_of("export default interface I {}"));
    REQUIRE(contract && contract->isDefault);
    CHECK(as<ast::InterfaceDecl>(contract->declaration) != nullptr);
    const auto* const assertion =
        as<ast::ExportStmt>(stmt_of("export default let as T;"));
    REQUIRE(assertion && assertion->isDefault);
    CHECK(as<ast::AsExpr>(assertion->defaultExpr) != nullptr);
    const auto* const unnamed =
        as<ast::ExportStmt>(stmt_of("export default class {}"));
    REQUIRE(unnamed != nullptr);
    CHECK(as<ast::ClassDecl>(unnamed->declaration) != nullptr);
    const auto* const value =
        as<ast::ExportStmt>(stmt_of("export default (class {});"));
    REQUIRE(value != nullptr);
    CHECK(as<ast::ClassExpr>(value->defaultExpr) != nullptr);

    // A `{` behind `=>` opens a block. A line break ends a statement before
    // `(`, unless a chain goes on.
    const auto* const ended = program_of(
        "const f = () => { g() }\n(h)();\nx => { let: y }\n(z);\n"
        "a as T\n(b);\nlet c: T\n(d);\ndebugger\n(e);\ni\n(j)\n(k);");
    REQUIRE(ended != nullptr);
    REQUIRE(ended->body.size() == 11);
    const auto expression = [&](std::size_t i) -> const ast::Expr* {
      const auto* const statement = as<ast::ExprStmt>(ended->body[i]);
      return statement != nullptr ? statement->expression : nullptr;
    };
    const auto* const variable = as<ast::VarDecl>(ended->body[0]);
    REQUIRE(variable != nullptr);
    const auto* const called =
        as<ast::ArrowFunctionExpr>(variable->declarations[0]->init);
    REQUIRE(called != nullptr);
    REQUIRE(called->exprBody == nullptr);
    REQUIRE(called->block != nullptr);
    CHECK(called->block->body.size() == 1);
    CHECK(as<ast::CallExpr>(expression(1)) != nullptr);
    const auto* const labelled = as<ast::ArrowFunctionExpr>(expression(2));
    REQUIRE(labelled != nullptr);
    REQUIRE(labelled->block != nullptr);
    CHECK(as<ast::LabeledStmt>(labelled->block->body[0]) != nullptr);
    CHECK(as<ast::AsExpr>(expression(4)) != nullptr);
    CHECK(as<ast::VarDecl>(ended->body[6]) != nullptr);
    CHECK(as<ast::DebuggerStmt>(ended->body[8]) != nullptr);
    const auto* const calls = as<ast::CallExpr>(expression(10));
    REQUIRE(calls != nullptr);
    CHECK(as<ast::CallExpr>(calls->callee) != nullptr);

    for (const char* const refused :
         {"({a.b});", "({f()});", "({1});", "({#a});",
          "let as string;", "let satisfies T;", "let\nf();",
          "export default const x = 1;", "export default let x = 1;",
          "export default var x;", "export default type X = number;",
          "export default enum E {}", "export default namespace N {}",
          "export default import x = require('x');", "export default interface;",
          "export default declare interface I {}",
          "export class {}", "export abstract class {}", "export let;",
          "export @dec class {}", "export default @dec function f() {}",
          "export default @dec interface I {}", "export default @dec class {}.x;",
          "export default async function() {}();",
          "export default class {}.b;", "export default function () {}();",
          "abstract class {}", "() => { a: 1, b: 2 };", "() => {}.a;",
          "async\n(a) => 1;"})
      CHECK(!language.language.parser->parse(refused, cursiv::kNoCancel)
                 .diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("typescript_grammar_test");
}
