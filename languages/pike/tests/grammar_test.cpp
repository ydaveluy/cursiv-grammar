

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "enum_cases.hpp"
#include "pike/CoreServices.hpp"
#include "pike/ast.hpp"
#include "typedef_cases.hpp"
// The smoke test of the language: parse every corpus document, plus a
// fixture exercising constructs the corpus itself never uses, and read a
// few real field values back out of the tree.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

const pike::ast::Program* parse_clean(const auto& language,
                                      const std::string& text,
                                      const std::string& label) {
  static std::vector<cursiv::ParseResult> results;
  results.push_back(
      cursiv::test::expectCleanParse(*language.parser, text, label));
  const auto* const root = results.back().valueAs<pike::ast::Program>();
  CHECK(root != nullptr);
  return root;
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<pike::PikeCoreServices,
                                               pike::PikeSharedCoreServices,
                                               pike::install_core_module>();
  {
    cursiv::test::expectCleanParse(*language.language.parser, "int x = 0x4e;");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "int x = 1; // comment\n");
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<pike::PikeCoreServices,
                                               pike::PikeSharedCoreServices,
                                               pike::install_core_module>();

  pike_typedef::run(language.language);
  pike_enum::run(language.language);
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  for (const auto source :
       {"void f(){return;}", "string x=\"a\\\"b\" \"c\";",
        "float x=1e3; float y=.5;", "int x='a';", "int x='ab';",
        R"PK(int x='\x41';int y='\u0041';)PK",
        "void f(){import Stdio;constant x=1;}",
        "public final int f(){return 1;}", "class C {int x;}",
        "int|string x; function(int:int) f; int(0..255) n;",
        "void f(){int x,y;foreach(({1,2}),int v){x=v;}}",
        "void f(){foreach(([\"a\":1]);string k;int v){}}",
        "array x=({1,2});array y=x[..1];array z=x[0..];"}) {
    parse_clean(language.language, source, source);
  }

  for (const auto source :
       {"int if;", "int final;", "class C;", "int f(){return 1}",
        "void f(){array a;int x;foreach(a:x){}}"}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, R"PIKE(
public final int f(){int x,y;foreach(({1,2}),int v){x=v;}return x;}
function(int:int) g;
int|string u;
int(0..255) n;
class Box(int initial) {int value=initial;}
string text="a\"b" "c";
int codepoint='a';
array xs=({1,2});array ys=xs[..1];
)PIKE");
    bool modifiers = false, local = false, each = false, cls = false,
         type = false;
    bool range = false, strings = false, character = false, slice = false;
    for (const auto* node : r.nodes()) {
      if (const auto* n = cursiv::ast_cast<pike::ast::FunctionDefinition>(node))
        modifiers |= n->modifiers.size() == 2 &&
                     n->modifiers[0] == pike::ast::Modifier::Public &&
                     n->modifiers[1] == pike::ast::Modifier::Final;
      if (const auto* n = cursiv::ast_cast<pike::ast::LocalDeclaration>(node)) {
        if (const auto* v =
                cursiv::ast_cast<pike::ast::Variables>(n->declaration))
          local |= v->names.size() == 2;
      }
      if (const auto* n = cursiv::ast_cast<pike::ast::Foreach>(node))
        each |= cursiv::ast_cast<pike::ast::DeclLValue>(n->variable) != nullptr;
      if (const auto* n = cursiv::ast_cast<pike::ast::ClassDef>(node))
        cls |= n->name == "Box" && n->body &&
               n->body->definitions.size() == 1 && n->hasConstructorParams &&
               n->constructorParams.size() == 1 &&
               n->constructorParams[0]->name == "initial";
      if (const auto* n = cursiv::ast_cast<pike::ast::FunctionType>(node))
        type |= n->returnType && n->params.size() == 1;
      if (const auto* n = cursiv::ast_cast<pike::ast::SimpleType>(node))
        range |= n->hasRange && n->lower == "0" && n->upper == "255";
      if (const auto* n = cursiv::ast_cast<pike::ast::StringLit>(node))
        strings |= n->pieces.size() == 2;
      character |= cursiv::ast_cast<pike::ast::CharLit>(node) != nullptr;
      if (const auto* n = cursiv::ast_cast<pike::ast::IndexExpr>(node))
        slice |= n->range && !n->index && n->rangeEnd;
    }

    REQUIRE(modifiers);
    REQUIRE(local);
    REQUIRE(each);
    REQUIRE(cls);
    REQUIRE(type);
    REQUIRE(range);
    REQUIRE(strings);
    REQUIRE(character);
    CHECK(slice);
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "int f(int a,int b){if(a)if(b)return 1;else return 2;return 0;}");
    const auto* p = r.valueAs<pike::ast::Program>();
    const auto* fn =
        p && !p->definitions.empty()
            ? cursiv::ast_cast<pike::ast::FunctionDefinition>(p->definitions[0])
            : nullptr;
    const auto* outer =
        fn && fn->body && !fn->body->statements.empty()
            ? cursiv::ast_cast<pike::ast::If>(fn->body->statements[0])
            : nullptr;
    const auto* inner =
        outer ? cursiv::ast_cast<pike::ast::If>(outer->then) : nullptr;

    REQUIRE(outer);
    REQUIRE(!outer->else_);
    REQUIRE(inner);
    CHECK(inner->else_);
  }

  // Every document of the corpus, whatever its name: none of it may need
  // repair or leave a diagnostic behind.
  std::vector<std::string> texts;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file())
      texts.push_back(cursiv::test::readFile(entry.path().string()));
  REQUIRE(!texts.empty());
  for (const std::string& text : texts)
    parse_clean(language.language, text, "example");

  // example1.pike: `int main() { write(...); return 0; }` -- read the
  // function's name, its return type and the literal `return 0`'s value
  // back out, so a converter that silently mis-reads a NUMBER cannot pass.
  {
    const std::string text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "example1.pike").string());
    const pike::ast::Program* const program =
        parse_clean(language.language, text, "example1.pike");
    REQUIRE(program != nullptr);
    REQUIRE(program->definitions.size() == 1);
    const pike::ast::Definition* const def = program->definitions[0];
    REQUIRE(def->type == &cursiv::kAstTypeTag<pike::ast::FunctionDefinition>);
    const auto& fn = *static_cast<const pike::ast::FunctionDefinition*>(def);
    CHECK(fn.name == "main");
    REQUIRE(fn.returnType->type == &cursiv::kAstTypeTag<pike::ast::SimpleType>);
    CHECK(static_cast<const pike::ast::SimpleType*>(fn.returnType)->kind ==
          pike::ast::SimpleTypeKind::Int);
    // The return owns its semicolon, so no spurious EmptyStatement follows.
    REQUIRE(fn.body->statements.size() == 2);
    const pike::ast::Statement* const second = fn.body->statements[1];
    REQUIRE(second->type == &cursiv::kAstTypeTag<pike::ast::Return>);
    const auto& ret = *static_cast<const pike::ast::Return*>(second);
    REQUIRE(ret.value->type == &cursiv::kAstTypeTag<pike::ast::CommaExpr>);
    const auto& commaExpr =
        *static_cast<const pike::ast::CommaExpr*>(ret.value);
    REQUIRE(commaExpr.items.size() == 1);
    REQUIRE(commaExpr.items[0]->type ==
            &cursiv::kAstTypeTag<pike::ast::NumberLit>);
    CHECK(static_cast<const pike::ast::NumberLit*>(commaExpr.items[0])->value ==
          "0");
  }

  // example2.pike exercises the restored `if` condition:
  // confirm the condition and both branches came through.
  {
    const std::string text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "example2.pike").string());
    const pike::ast::Program* const program =
        parse_clean(language.language, text, "example2.pike");
    REQUIRE(program != nullptr);
    REQUIRE(!program->definitions.empty());
    const auto& fn = *static_cast<const pike::ast::FunctionDefinition*>(
        program->definitions[0]);
    REQUIRE(fn.args.size() == 2);
    CHECK(fn.args[0]->name == "argc");
    CHECK(fn.args[1]->name == "argv");
    REQUIRE(fn.args[1]->type->type ==
            &cursiv::kAstTypeTag<pike::ast::ArrayType>);
    REQUIRE(fn.body->statements.size() == 1);
    REQUIRE(fn.body->statements[0]->type ==
            &cursiv::kAstTypeTag<pike::ast::If>);
    const auto& ifStmt =
        *static_cast<const pike::ast::If*>(fn.body->statements[0]);
    REQUIRE(ifStmt.cond != nullptr);
    REQUIRE(ifStmt.then != nullptr);
    CHECK(ifStmt.else_ != nullptr);
  }

  // The fixture: constructs the corpus never exercises (imports,
  // inheritance, constants, a bare `class;`, catch/gauge/sscanf, lambdas,
  // literals, casts, the whole statement family). One field read back so a
  // silent misconstruction cannot pass.
  {
    const std::string text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_TEST_DIR) / "fixtures/kitchen_sink.pike")
            .string());
    const pike::ast::Program* const program =
        parse_clean(language.language, text, "kitchen_sink.pike");
    REQUIRE(program != nullptr);
    REQUIRE(!program->definitions.empty());
    REQUIRE(program->definitions[0]->type ==
            &cursiv::kAstTypeTag<pike::ast::Import>);
    const auto& import =
        *static_cast<const pike::ast::Import*>(program->definitions[0]);
    REQUIRE(import.path->parts.size() == 2);
    CHECK(import.path->parts[0] == "Some");
    CHECK(import.path->parts[1] == "Module");
  }

  // Pike's own precedence table, not the flat single step the
  // sixteen `expression4` operators would otherwise share: multiplicative
  // tighter than additive, additive tighter than shift, equality tighter
  // than bitwise `&`/`^`/`|`, `&&` tighter than `||`.
  {
    const auto binop = [&](const char* src, const char* label) {
      const pike::ast::Program* const program =
          parse_clean(language.language, src, label);
      if (program == nullptr || program->definitions.empty())
        return static_cast<pike::ast::BinaryExpr*>(nullptr);
      const auto& fn = *static_cast<const pike::ast::FunctionDefinition*>(
          program->definitions[0]);
      const pike::ast::Statement* ret = nullptr;
      for (pike::ast::Statement* const s : fn.body->statements)
        if (s->type == &cursiv::kAstTypeTag<pike::ast::Return>) ret = s;
      CHECK(ret != nullptr);
      if (ret == nullptr) return static_cast<pike::ast::BinaryExpr*>(nullptr);
      const auto& comma = *static_cast<const pike::ast::CommaExpr*>(
          static_cast<const pike::ast::Return*>(ret)->value);
      return static_cast<pike::ast::BinaryExpr*>(comma.items[0]);
    };
    pike::ast::BinaryExpr* const e1 = binop("int f(){return a+b*c;}", "a+b*c");
    REQUIRE(e1 != nullptr);
    CHECK(e1->op == pike::ast::BinOp::Add);
    CHECK(static_cast<pike::ast::BinaryExpr*>(e1->right)->op ==
          pike::ast::BinOp::Multiply);
    pike::ast::BinaryExpr* const e2 = binop("int f(){return a|b&c;}", "a|b&c");
    REQUIRE(e2 != nullptr);
    CHECK(e2->op == pike::ast::BinOp::BitOr);
    CHECK(static_cast<pike::ast::BinaryExpr*>(e2->right)->op ==
          pike::ast::BinOp::BitAnd);
    pike::ast::BinaryExpr* const e3 =
        binop("int f(){return a==b<c;}", "a==b<c");
    REQUIRE(e3 != nullptr);
    CHECK(e3->op == pike::ast::BinOp::Equal);
    CHECK(static_cast<pike::ast::BinaryExpr*>(e3->right)->op ==
          pike::ast::BinOp::Less);
    pike::ast::BinaryExpr* const e4 =
        binop("int f(){return a||b&&c;}", "a||b&&c");
    REQUIRE(e4 != nullptr);
    CHECK(e4->op == pike::ast::BinOp::Or);
    CHECK(static_cast<pike::ast::BinaryExpr*>(e4->right)->op ==
          pike::ast::BinOp::And);
  }

  // A statement that starts with a type and a name declares it; a condition
  // may declare its first name. A function ends with `;` or with its body.
  {
    namespace ast = pike::ast;
    const auto* const program = parse_clean(language.language, R"PIKE(
static int f(int a, string b,);
Foo g(mixed ... r) { return 1; }
void h() {
  Foo x = 1, y;
  x = y = 2, f();
  if (Foo z = g()) x;
  for (int i = 0, j = 1; i < 2; i++) ;
  foreach (a; int k; v) ;
}
)PIKE",
                                            "declarations");
    REQUIRE(program != nullptr);
    REQUIRE(program->definitions.size() == 3);
    const auto* f =
        cursiv::ast_cast<ast::FunctionDeclaration>(program->definitions[0]);
    REQUIRE(f && f->returnType);
    CHECK(f->modifiers.size() == 1 && f->name == "f" && f->args.size() == 2);
    const auto* g =
        cursiv::ast_cast<ast::FunctionDefinition>(program->definitions[1]);
    REQUIRE(g && g->returnType && g->body);
    CHECK(g->name == "g" && g->args.size() == 1);
    const auto* h =
        cursiv::ast_cast<ast::FunctionDefinition>(program->definitions[2]);
    REQUIRE(h && h->body && h->body->statements.size() == 5);
    const auto& all = h->body->statements;
    const auto* local = cursiv::ast_cast<ast::LocalDeclaration>(all[0]);
    REQUIRE(local);
    const auto* names = cursiv::ast_cast<ast::Variables>(local->declaration);
    CHECK(names && names->names.size() == 2);
    const auto assigned = [](const ast::Expr* expr, std::size_t items) {
      const auto* list = cursiv::ast_cast<ast::CommaExpr>(expr);
      return list && list->items.size() == items
                 ? cursiv::ast_cast<ast::Assignment>(list->items[0])
                 : nullptr;
    };
    const auto* plain = cursiv::ast_cast<ast::ExprStatement>(all[1]);
    const auto* first = plain ? assigned(plain->expr, 2) : nullptr;
    REQUIRE(first);
    CHECK(cursiv::ast_cast<ast::TargetLValue>(first->lvalue) &&
          cursiv::ast_cast<ast::Assignment>(first->right));
    const auto* test = cursiv::ast_cast<ast::If>(all[2]);
    const auto* second = test ? assigned(test->cond, 1) : nullptr;
    REQUIRE(second);
    const auto* z = cursiv::ast_cast<ast::DeclLValue>(second->lvalue);
    CHECK(z && z->name == "z");
    const auto* loop = cursiv::ast_cast<ast::For>(all[3]);
    const auto* third = loop ? assigned(loop->init, 2) : nullptr;
    REQUIRE(third);
    const auto* i = cursiv::ast_cast<ast::DeclLValue>(third->lvalue);
    CHECK(i && i->name == "i");
    const auto* each = cursiv::ast_cast<ast::Foreach>(all[4]);
    REQUIRE(each);
    CHECK(cursiv::ast_cast<ast::DeclLValue>(each->key) &&
          cursiv::ast_cast<ast::TargetLValue>(each->variable));
    for (const char* invalid :
         {"void f() { Foo x += 1; }", "void f() { int x = 1, g(); }",
          "void f() { g(int x = 1); }", "void f() { x = int y = 1; }",
          "void f() { g(,); }", "mixed a = ([,]);", "mixed a = (<,>);",
          "mixed a = ({,});", "void f(,,) {}", "class A(,,) {}",
          "function(int,...:int) f;", "function(int,) f;"}) {
      const auto bad =
          language.language.parser->parse(invalid, cursiv::kNoCancel);
      CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
    }
  }
}

}  // namespace

// A `#!` line, the backtick names and the array patterns of an assignment.
static void script_constructions() {
  namespace ast = pike::ast;
  const auto language = cursiv::createLanguage<pike::PikeCoreServices,
                                               pike::PikeSharedCoreServices,
                                               pike::install_core_module>();
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "#!/usr/bin/env pike\n"
      "int `_sizeof() { return 1; }\n"
      "void `->x=(int v) {} mixed ``+(mixed o) {} mixed `[..](int a) {}\n"
      "void f() { [a, int b, mixed... c] = x; foreach(y; ; [d, e]) {}\n"
      "  if (([a, ... b] = x)) y = ([ [a] = x : 1, 2 : 3 ]); }\n");

  const auto* const root = result.valueAs<ast::Program>();
  REQUIRE(root != nullptr);
  CHECK(root->hashbang == "#!/usr/bin/env pike");

  std::string names, rests;
  std::vector<std::size_t> patterns, mappings;
  for (const auto* node : result.nodes()) {
    if (const auto* fn = cursiv::ast_cast<ast::FunctionDefinition>(node))
      names += std::string(fn->name) + " ";
    if (const auto* pattern = cursiv::ast_cast<ast::ArrayLValue>(node))
      patterns.push_back(pattern->items.size());
    if (const auto* mapping = cursiv::ast_cast<ast::MappingLit>(node))
      mappings.push_back(mapping->entries.size());
    if (const auto* rest = cursiv::ast_cast<ast::RestLValue>(node)) {
      const auto* name = cursiv::ast_cast<ast::DeclLValue>(rest->target);
      rests += (name != nullptr ? std::string(name->name) : "-") + " ";
    }
  }
  CHECK(names == "`_sizeof `->x= ``+ `[..] f ");
  CHECK(rests == "c - ");
  CHECK((patterns == std::vector<std::size_t>{3, 2, 2, 1}));
  CHECK((mappings == std::vector<std::size_t>{2}));
}

// A list of parameters may end with a comma, or hold nothing else.
static void parameter_commas() {
  namespace ast = pike::ast;
  const auto language = cursiv::createLanguage<pike::PikeCoreServices,
                                               pike::PikeSharedCoreServices,
                                               pike::install_core_module>();
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "void f(,) {} void g(int a,); class A(,) {}\n"
      "mixed l = lambda(,) {}; mixed c = class (int a,) {};\n"
      "function(,:int) h; function(int, string,:int) i;\n");
  std::vector<std::size_t> sizes;
  for (const auto* node : result.nodes()) {
    if (const auto* fn = cursiv::ast_cast<ast::Function>(node))
      sizes.push_back(fn->args.size());
    if (const auto* def = cursiv::ast_cast<ast::ClassDef>(node))
      sizes.push_back(def->constructorParams.size());
    if (const auto* lambda = cursiv::ast_cast<ast::LambdaExpr>(node))
      sizes.push_back(lambda->args.size());
    if (const auto* expr = cursiv::ast_cast<ast::ClassExpr>(node))
      sizes.push_back(expr->constructorParams.size());
    if (const auto* type = cursiv::ast_cast<ast::FunctionType>(node))
      sizes.push_back(type->params.size());
  }
  CHECK((sizes == std::vector<std::size_t>{0, 1, 0, 0, 1, 0, 2}));
}

// A prototype, a lambda and a local function may leave a parameter unnamed.
static void unnamed_parameters() {
  namespace ast = pike::ast;
  const auto language = cursiv::createLanguage<pike::PikeCoreServices,
                                               pike::PikeSharedCoreServices,
                                               pike::install_core_module>();
  const auto check = [&](const char* text) {
    return cursiv::test::validationHelper(language.language, text,
                                          {.failOnParsingErrors = true})
        .diagnostics.size();
  };
  CHECK(check("void f(int); void g(int, string s, Foo ...);") == 0);
  CHECK(check("mixed l = lambda(int, string b) { return b; };") == 0);
  CHECK(check("void f() { int g(int, string b) { return 1; } }") == 0);
  CHECK(check("void f(int) {}") == 1);
  CHECK(check("void f(int, int b, string...) {}") == 2);
  CHECK(check("class A(int) {} mixed c = class (int) {};") == 2);
  CHECK(check("class A { void f(int) {} }") == 1);

  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser, "void f(int, Foo ... rest, Bar.Baz ...);");
  const auto* const root = result.valueAs<ast::Program>();
  REQUIRE(root != nullptr && root->definitions.size() == 1);
  const auto* const fn =
      cursiv::ast_cast<ast::FunctionDeclaration>(root->definitions[0]);
  REQUIRE(fn != nullptr && fn->args.size() == 3);
  CHECK(fn->args[0]->name.empty() && !fn->args[0]->variadic);
  CHECK(fn->args[1]->name == "rest" && fn->args[1]->variadic);
  CHECK(fn->args[2]->name.empty() && fn->args[2]->variadic);
}

// A function may stand among the statements of a block.
static void local_functions() {
  namespace ast = pike::ast;
  const auto language = cursiv::createLanguage<pike::PikeCoreServices,
                                               pike::PikeSharedCoreServices,
                                               pike::install_core_module>();
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "void f() {\n"
      "  int g(int a) { Foo h() { return 0; } return a; }\n"
      "  array(int) i(int ... a) { return a; };\n"
      "  Foo j(int);\n"
      "  Foo x = j(1);\n"
      "  if (x) int|string k(,) { return 1; }\n"
      "}\n");
  std::string names;
  for (const auto* node : result.nodes()) {
    if (const auto* local = cursiv::ast_cast<ast::LocalDeclaration>(node)) {
      if (const auto* fn = cursiv::ast_cast<ast::Function>(local->declaration))
        names += std::string(fn->name) +
                 (cursiv::ast_cast<ast::FunctionDefinition>(fn) ? "{} " : "; ");
    }
  }
  CHECK(names == "h{} g{} i{} j; k{} ");
  const auto* const root = result.valueAs<ast::Program>();
  REQUIRE(root != nullptr && root->definitions.size() == 1);
  const auto* const f =
      cursiv::ast_cast<ast::FunctionDefinition>(root->definitions[0]);
  REQUIRE(f != nullptr);
  // The `;` that Pike 8.0 wants after the body is a statement of its own.
  REQUIRE(f->body->statements.size() == 6);
  CHECK(cursiv::ast_cast<ast::EmptyStatement>(f->body->statements[2]));

  for (const char* invalid :
       {"void f() { static int g() { return 1; } }",
        "void f() { int x, g() { return 1; } }",
        "void f() { int g() { return 1; }, h() { return 1; } }",
        "void f() { int g(int a) }"}) {
    const auto bad =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
}

// A block after a call is one more argument, a function without parameters.
static void call_blocks() {
  namespace ast = pike::ast;
  const auto language = cursiv::createLanguage<pike::PikeCoreServices,
                                               pike::PikeSharedCoreServices,
                                               pike::install_core_module>();
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser,
                                     "mixed x = a() { };\n"
                                     "void f() {\n"
                                     "  b(1) { return 2; };\n"
                                     "  c(1,) { d(2) { }; }[0];\n"
                                     "  e(1) { }(2) { };\n"
                                     "  if (g(1)) { }\n"
                                     "  while (h(1) { return 1; }) { }\n"
                                     "  foreach (i(1) { }, mixed v) { }\n"
                                     "  do -j(1) { } + 2; while (0);\n"
                                     "}\n");
  std::string calls;
  for (const auto* node : result.nodes()) {
    const auto* const call = cursiv::ast_cast<ast::CallExpr>(node);
    if (call == nullptr) continue;
    const auto* const name =
        cursiv::ast_cast<ast::ConstantIdentifier>(call->callee);
    calls += name != nullptr ? std::string(name->parts[0]) : "()";
    calls += call->block != nullptr
                 ? std::to_string(call->block->statements.size()) + " "
                 : "- ";
  }
  CHECK(calls == "a0 b1 d0 c1 e0 ()0 g- h1 i0 j0 ");

  for (const char* invalid :
       {"void f() { g(1) { } }", "void f() { g(1) { } { }; }",
        "void f() { g { }; }", "void f() { g(1)->x { }; }",
        "void f() { catch(1) { }; }"}) {
    const auto bad =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
}

int main() {
  cursiv::test::countExpectations();
  unnamed_parameters();
  local_functions();
  call_blocks();
  parameter_commas();
  script_constructions();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("pike_grammar_test");
}
