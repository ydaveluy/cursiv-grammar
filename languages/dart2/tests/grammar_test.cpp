

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "dart2/CoreServices.hpp"
#include "dart2/ast.hpp"
#include "modern_cases.hpp"
#include "uri_adjacency_cases.hpp"
// Dart2 end to end: every document under example/ and tests/ parses clean
// (no repair, no diagnostics) into a CompilationUnit.

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "dart2/generated/Dart2/Module.hpp"

namespace {

namespace ast = dart2::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      dart2::generated::Dart2::createParser();
  return *p;
}

void corpus() {
  std::vector<std::filesystem::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".dart")
        files.push_back(entry.path());
  CHECK(!files.empty());

  for (const std::filesystem::path& file : files) {
    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult r = cursiv::test::expectCleanParse(
        engine(), text, file.filename().string());

    ast::CompilationUnit* const unit = r.valueAs<ast::CompilationUnit>();
    CHECK(unit != nullptr);
  }
}

// Each declaration carries the annotations written before it, wherever it
// stands: at the top level, in a class, in a mixin, in an extension.
template <class List>
std::string names(const List& list) {
  std::string out;
  for (const ast::Metadata* const m : list) {
    if (!out.empty()) out += ',';
    out += std::string(m->name);
  }
  return out;
}

void metadata() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(),
      "@a1 class A {\n  @m1 int x = 0;\n  @m2 @m3 void f() {}\n}\n"
      "@b1 @b2 mixin M {\n  @mm1 void g() {}\n  void h() {}\n}\n"
      "@c1 extension E on int {\n  @em1 int get k => 1;\n}\n"
      "@d1 enum En { v }\n"
      "@e1 void top() {}\n"
      "@f1 int y = 0;\n");

  ast::CompilationUnit* const unit = r.valueAs<ast::CompilationUnit>();
  CHECK(unit != nullptr);
  CHECK(unit->declarations.size() == 6);
  CHECK(names(unit->declarations[0]->annotations) == "a1");
  CHECK(names(unit->declarations[1]->annotations) == "b1,b2");
  CHECK(names(unit->declarations[2]->annotations) == "c1");
  CHECK(names(unit->declarations[3]->annotations) == "d1");
  CHECK(names(unit->declarations[4]->annotations) == "e1");
  CHECK(names(unit->declarations[5]->annotations) == "f1");

  const auto* const cls =
      cursiv::ast_cast<ast::ClassDecl>(unit->declarations[0]);
  CHECK(cls != nullptr && cls->members.size() == 2);
  CHECK(names(cls->members[0]->annotations) == "m1");
  CHECK(names(cls->members[1]->annotations) == "m2,m3");
  const auto* const mix =
      cursiv::ast_cast<ast::MixinDecl>(unit->declarations[1]);
  CHECK(mix != nullptr && mix->members.size() == 2);
  CHECK(names(mix->members[0]->annotations) == "mm1");
  CHECK(mix->members[1]->annotations.empty());
  const auto* const ext =
      cursiv::ast_cast<ast::ExtensionDecl>(unit->declarations[2]);
  CHECK(ext != nullptr && ext->members.size() == 1);
  CHECK(names(ext->members[0]->annotations) == "em1");
}

// A local declaration ends on its own `;` (`localVariableDeclaration`), and
// a document holding one declaration is a library.
void local_declarations() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), "void f() {\n  const int limit = 80;\n}\n");

  ast::CompilationUnit* const unit = r.valueAs<ast::CompilationUnit>();
  CHECK(unit != nullptr && unit->declarations.size() == 1);
  const auto* const fn =
      cursiv::ast_cast<ast::TopLevelFunction>(unit->declarations[0]);
  const auto* const body =
      fn != nullptr ? cursiv::ast_cast<ast::BlockStmt>(fn->body) : nullptr;
  CHECK(body != nullptr && body->statements.size() == 1);
  const auto* const decl =
      cursiv::ast_cast<ast::VarDeclStmt>(body->statements[0]);
  CHECK(decl != nullptr && decl->spec->isConst && decl->spec->type != nullptr);
  CHECK(decl->spec->vars.size() == 1 && decl->spec->vars[0]->name == "limit");

  CHECK(!engine()
             .parse("void f() { int x int y; }\n", cursiv::kNoCancel)
             .diagnostics.empty());

  const cursiv::ParseResult top =
      engine().parse("List<int> l;\n", cursiv::kNoCancel);
  ast::CompilationUnit* const lib = top.valueAs<ast::CompilationUnit>();
  CHECK(lib != nullptr && lib->declarations.size() == 1 &&
        lib->stmtEntry == nullptr);
}

// A `=>` body is a whole expression (`functionExpressionBody`): the `is`
// after it belongs to the body, not to an operand around the function.
void arrow_body() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), "void f() {\n  var g = (x) => x is E && y;\n}\n");

  ast::CompilationUnit* const unit = r.valueAs<ast::CompilationUnit>();
  CHECK(unit != nullptr && unit->declarations.size() == 1);
  const auto* const fn =
      unit != nullptr
          ? cursiv::ast_cast<ast::TopLevelFunction>(unit->declarations[0])
          : nullptr;
  const auto* const body =
      fn != nullptr ? cursiv::ast_cast<ast::BlockStmt>(fn->body) : nullptr;
  CHECK(body != nullptr && body->statements.size() == 1);
  const auto* const decl =
      body != nullptr ? cursiv::ast_cast<ast::VarDeclStmt>(body->statements[0])
                      : nullptr;
  CHECK(decl != nullptr && decl->spec->vars.size() == 1);
  const auto* const g =
      decl != nullptr
          ? cursiv::ast_cast<ast::FunctionExpr>(decl->spec->vars[0]->init)
          : nullptr;
  const auto* const both =
      g != nullptr ? cursiv::ast_cast<ast::BinaryExpr>(g->bodyExpr) : nullptr;
  CHECK(both != nullptr &&
        cursiv::ast_cast<ast::IsTest>(both->left) != nullptr);
}

void shift_beside_comparison() {
  // Only an adjacent `>>` shifts; a lone `>` after a looser operand compares.
  for (const char* op : {"> c", ">= c", ">> c", ">>> c"}) {
    for (const char* loose : {"a ^ b ", "a | b ", "a & b ", "super ^ this "}) {
      const std::string source = std::string("var x = ") + loose + op + ";";
      cursiv::test::expectCleanParse(engine(), source);
    }
  }
  const auto result = engine().parse("var x = a ^ b > c;", cursiv::kNoCancel);
  bool comparison = false;
  for (const auto* node : result.nodes()) {
    if (const auto* binary = cursiv::ast_cast<ast::BinaryExpr>(node))
      comparison |=
          binary->op == ">" && cursiv::ast_cast<ast::BinaryExpr>(binary->left);
  }
  CHECK(comparison);
  const auto spaced = engine().parse("var x = a > > c;", cursiv::kNoCancel);
  CHECK(!spaced.accepted || spaced.cst().recovered() ||
        !spaced.diagnostics.empty());
}

void native_assignment_and_arguments() {
  const std::string source = R"dart(
    void main() {
      @deprecated int local() => 1;
      use(named: 1, 2, last: 3, 4);
      var x = target..a = 1..b = 2;
      holder = target..a = 1;
      @deprecated var fallback = condition ? throw error : 0;
    }
  )dart";
  const auto result = cursiv::test::expectCleanParse(engine(), source);

  const auto* unit = result.valueAs<ast::CompilationUnit>();
  const auto* function =
      unit && unit->declarations.size() == 1
          ? cursiv::ast_cast<ast::TopLevelFunction>(unit->declarations[0])
          : nullptr;
  const auto* body =
      function ? cursiv::ast_cast<ast::BlockStmt>(function->body) : nullptr;
  REQUIRE(body && body->statements.size() == 5);
  const auto* local =
      cursiv::ast_cast<ast::FunctionDeclStmt>(body->statements[0]);
  CHECK(local && local->function && local->function->bodyExpr &&
        local->annotations.size() == 1 &&
        local->annotations[0]->name == "deprecated");
  const auto* callStatement =
      cursiv::ast_cast<ast::ExprStmt>(body->statements[1]);
  const auto* call = callStatement
                         ? cursiv::ast_cast<ast::CallExpr>(callStatement->value)
                         : nullptr;
  CHECK(call && call->args && call->args->items.size() == 4);
  if (call && call->args && call->args->items.size() == 4) {
    CHECK(call->args->items[0]->name == "named");
    CHECK(call->args->items[1]->name.empty());
    CHECK(call->args->items[2]->name == "last");
    CHECK(call->args->items[3]->name.empty());
  }
  const auto* variable =
      cursiv::ast_cast<ast::VarDeclStmt>(body->statements[2]);
  const auto* cascade =
      variable && variable->spec->vars.size() == 1
          ? cursiv::ast_cast<ast::CascadeExpr>(variable->spec->vars[0]->init)
          : nullptr;
  CHECK(cascade && cascade->sections.size() == 2);
  if (cascade && cascade->sections.size() == 2) {
    CHECK(cascade->sections[0]->assignment &&
          cursiv::ast_cast<ast::NumberLit>(
              cascade->sections[0]->assignment->value));
    CHECK(cascade->sections[1]->assignment &&
          cursiv::ast_cast<ast::NumberLit>(
              cascade->sections[1]->assignment->value));
  }
  const auto* assignmentStatement =
      cursiv::ast_cast<ast::ExprStmt>(body->statements[3]);
  const auto* assignment =
      assignmentStatement
          ? cursiv::ast_cast<ast::AssignExpr>(assignmentStatement->value)
          : nullptr;
  CHECK(assignment && cursiv::ast_cast<ast::CascadeExpr>(assignment->value));
  const auto* fallback =
      cursiv::ast_cast<ast::VarDeclStmt>(body->statements[4]);
  CHECK(fallback && fallback->annotations.size() == 1 &&
        fallback->annotations[0]->name == "deprecated");
  const auto* conditional = fallback && fallback->spec->vars.size() == 1
                                ? cursiv::ast_cast<ast::ConditionalExpr>(
                                      fallback->spec->vars[0]->init)
                                : nullptr;
  CHECK(conditional &&
        cursiv::ast_cast<ast::ThrowExpr>(conditional->thenValue));
  const std::string abstractSource = "abstract class A { void f(); }";
  const auto abstractResult =
      cursiv::test::expectCleanParse(engine(), abstractSource);

  bool abstractMethod = false;
  for (const auto* node : abstractResult.nodes())
    if (const auto* method = cursiv::ast_cast<ast::MethodDecl>(node))
      abstractMethod |= method->name == "f" && method->isAbstract;
  CHECK(abstractMethod);
}

// `{` opens a block at the start of a statement, a set or a map elsewhere.
// Type arguments belong to the call that follows them, if there is one.
void braces_and_type_arguments() {
  const auto result = cursiv::test::expectCleanParse(engine(), R"dart(
    void f() {
      {}
      if (a) { b; }
      l: { ({c}).d(); }
      g(a < b, c > d, h<int>.i, j<T>(k));
      j<T, U>();
      var s = {if (a) b}, m = <int, T>{1: a<b};
      () { return {}; }();
    }
  )dart");
  std::string nodes;
  for (const auto* node : result.nodes()) {
    if (cursiv::ast_cast<ast::BlockStmt>(node)) nodes += "block ";
    if (const auto* set = cursiv::ast_cast<ast::SetOrMapLit>(node))
      nodes += "set" + std::to_string(set->elements.size()) + " ";
    if (const auto* call = cursiv::ast_cast<ast::CallExpr>(node))
      nodes += "call" + std::to_string(call->typeArguments.size()) +
               std::to_string(call->args->items.size()) + " ";
    if (const auto* apply = cursiv::ast_cast<ast::TypeApplyExpr>(node))
      nodes += "apply" + std::to_string(apply->typeArguments.size()) + " ";
    if (const auto* binary = cursiv::ast_cast<ast::BinaryExpr>(node))
      nodes += std::string(binary->op) + " ";
  }
  CHECK(nodes ==
        "block block set1 call00 block < > apply1 call11 call04 call20 "
        "set1 < set1 set0 block call00 block ");
  for (const auto invalid :
       {"void f() { {1}; }", "void f() { {1: 2}.a(); }",
        "void f() { if (a) {b}; }", "void f() { {if (a) b}; }",
        "void f() { l: {1}; }", "void f() { {} is; }",
        "void f() { if (a) {} is.b; }"}) {
    const auto bad = engine().parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<dart2::Dart2CoreServices,
                                               dart2::Dart2SharedCoreServices,
                                               dart2::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "'''x $name ${1+2} y'''");

    const auto* unit = r.valueAs<dart2::ast::CompilationUnit>();
    REQUIRE(unit);
    const auto* adjacent =
        cursiv::ast_cast<dart2::ast::AdjacentStrings>(unit->exprEntry);
    REQUIRE(adjacent);
    REQUIRE(adjacent->parts.size() == 1);
    const auto* str = adjacent->parts[0];
    REQUIRE(str);
    REQUIRE(str->multiline);
    REQUIRE(!str->raw);
    REQUIRE(str->parts.size() == 5);
    REQUIRE(std::holds_alternative<std::string_view>(str->parts[0]));
    CHECK(std::get<std::string_view>(str->parts[0]) == "x ");
    REQUIRE(std::holds_alternative<dart2::ast::Expr*>(str->parts[1]));
    const auto* ident = cursiv::ast_cast<dart2::ast::Ident>(
        std::get<dart2::ast::Expr*>(str->parts[1]));
    REQUIRE(ident);
    CHECK(ident->name == "name");
    CHECK(std::get<std::string_view>(str->parts[2]) == " ");
    REQUIRE(std::holds_alternative<dart2::ast::Expr*>(str->parts[3]));
    CHECK(std::get<std::string_view>(str->parts[4]) == " y");
  }
  for (const char* source :
       {R"dart("""a" b"" c $name""")dart", R"dart('''a' b'' c $name''')dart"}) {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  source, source);

    const auto* unit = r.valueAs<dart2::ast::CompilationUnit>();
    const auto* adjacent =
        unit ? cursiv::ast_cast<dart2::ast::AdjacentStrings>(unit->exprEntry)
             : nullptr;
    const auto* str =
        adjacent && adjacent->parts.size() == 1 ? adjacent->parts[0] : nullptr;
    REQUIRE(str);
    REQUIRE(str->multiline);
    std::string text;
    for (const auto& part : str->parts) {
      if (const auto* chunk = std::get_if<std::string_view>(&part))
        text += *chunk;
      else
        text += "{}";
    }
    CHECK(text == (source[0] == '\"' ? "a\" b\"\" c {}" : "a' b'' c {}"));
  }
  for (const char* text : {"\"// text\"", "\"/* text */\"", "\" \""}) {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto* unit = r.valueAs<dart2::ast::CompilationUnit>();
    const auto* adjacent =
        unit ? cursiv::ast_cast<dart2::ast::AdjacentStrings>(unit->exprEntry)
             : nullptr;
    const auto* str =
        adjacent && adjacent->parts.size() == 1 ? adjacent->parts[0] : nullptr;
    const std::string_view expected(text + 1,
                                    std::string_view(text).size() - 2);
    REQUIRE(str);
    REQUIRE(str->parts.size() == 1);
    REQUIRE(std::holds_alternative<std::string_view>(str->parts[0]));
    CHECK(std::get<std::string_view>(str->parts[0]) == expected);
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "\"${ 1 /* comment */ + 2 }\"");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "\"$name\"");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "r'$name'");
  }
  struct RawCase {
    const char* source;
    std::string_view body;
    bool multiline;
  };
  for (const RawCase& raw :
       {RawCase{R"dart(r"""a "" $b""")dart", "a \"\" $b", true},
        RawCase{R"dart(r'''a '' $b''')dart", "a '' $b", true},
        RawCase{R"dart(r"a $b")dart", "a $b", false},
        RawCase{R"dart(r'a $b')dart", "a $b", false}}) {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  raw.source, raw.source);
    std::size_t leaves = 0;
    r.cst().visitLeaves([&](const cursiv::CstLeaf&) { ++leaves; });

    CHECK(leaves == 1);
    const auto* unit = r.valueAs<dart2::ast::CompilationUnit>();
    const auto* adjacent =
        unit ? cursiv::ast_cast<dart2::ast::AdjacentStrings>(unit->exprEntry)
             : nullptr;
    const auto* str =
        adjacent && adjacent->parts.size() == 1 ? adjacent->parts[0] : nullptr;
    REQUIRE(str);
    REQUIRE(str->raw);
    CHECK(str->multiline == raw.multiline);
    REQUIRE(str->parts.size() == 1);
    REQUIRE(std::holds_alternative<std::string_view>(str->parts[0]));
    CHECK(std::get<std::string_view>(str->parts[0]) == raw.body);
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "\"\"\"$name ${1+2}\"\"\"");
  }
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "[...?other]");

    const auto* unit = r.valueAs<dart2::ast::CompilationUnit>();
    const auto* list =
        unit ? cursiv::ast_cast<dart2::ast::ListLit>(unit->exprEntry) : nullptr;
    const auto* spread =
        list && list->elements.size() == 1
            ? cursiv::ast_cast<dart2::ast::SpreadElement>(list->elements[0])
            : nullptr;
    REQUIRE(spread);
    CHECK(spread->nullAware);
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, "a?..foo()");

    const auto* unit = r.valueAs<dart2::ast::CompilationUnit>();
    const auto* cascade =
        unit ? cursiv::ast_cast<dart2::ast::CascadeExpr>(unit->exprEntry)
             : nullptr;
    REQUIRE(cascade);
    REQUIRE(cascade->nullAware);
    CHECK(cascade->sections.size() == 1);
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "/* a /* b */ c */ void main() {}");
  }
}

namespace {

void the_examples_parse() {
  {
    const auto language = cursiv::createLanguage<dart2::Dart2CoreServices,
                                                 dart2::Dart2SharedCoreServices,
                                                 dart2::install_core_module>();
    dart2_uri_adjacency::run(language.language);
  }
  dart2_audit::modern_cases(engine());
  for (const auto source :
       {R"DART(var x = '\x41\u0042\u{10ffff}';)DART",
        R"DART(var x = r'\xZZ';)DART", R"DART(var x = '''\x41''';)DART"}) {
    cursiv::test::expectCleanParse(engine(), source, source);
  }
  for (const auto source :
       {R"DART(var x = '\xZZ';)DART", R"DART(var x = "\u123";)DART",
        R"DART(var x = '''\u{110000}''';)DART"}) {
    const auto parsed = engine().parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(engine(),
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  audit_regression();
  corpus();
  metadata();
  local_declarations();
  arrow_body();
  native_assignment_and_arguments();
  braces_and_type_arguments();
  shift_beside_comparison();
  return cursiv::test::report("dart2_grammar_test");
}
