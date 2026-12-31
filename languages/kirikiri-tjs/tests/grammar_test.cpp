// The smoke test of the language: parse every file under example/ (the
// upstream corpus), the way a workspace would build one, and read a few real
// field values back out of one document so a converter that quietly drops a
// value would still be caught.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "kirikiritjs/CoreServices.hpp"
#include "kirikiritjs/ast.hpp"
#include "lexical_cases.hpp"
#include "octet_regexp_cases.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<kirikiritjs::KirikiriTjsCoreServices,
                               kirikiritjs::KirikiriTjsSharedCoreServices,
                               kirikiritjs::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "f(,x); g(,); h(x,); var a=[,,]; var b=[];");

    bool args = false, array = false, trailing = false, empty = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* a = cursiv::ast_cast<kirikiritjs::ast::ArrayLit>(node)) {
        array = array || (a->elements.size() == 3 && !a->elements[0]->value &&
                          !a->elements[1]->value && !a->elements[2]->value);
        empty = empty || a->elements.empty();
      }
      if (const auto* a = cursiv::ast_cast<kirikiritjs::ast::CallExpr>(node)) {
        args = args ||
               (a->args.size() == 2 && !a->args[0]->value && a->args[1]->value);
        trailing = trailing || (a->args.size() == 2 && a->args[0]->value &&
                                !a->args[1]->value);
      }
    }
    REQUIRE(args);
    REQUIRE(array);
    REQUIRE(trailing);
    CHECK(empty);
  }

  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const fs::directory_entry& entry :
       fs::recursive_directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file() && entry.path().extension() == ".tjs")
      files.push_back(entry.path());
  REQUIRE(!files.empty());

  // Constructs the corpus alone does not exercise (see the file's header).
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_TEST_DIR))
    if (entry.is_regular_file() && entry.path().extension() == ".tjs")
      files.push_back(entry.path());

  const auto language =
      cursiv::createLanguage<kirikiritjs::KirikiriTjsCoreServices,
                             kirikiritjs::KirikiriTjsSharedCoreServices,
                             kirikiritjs::install_core_module>();
  tjs_lexical_cases::run(*language.language.parser);
  tjs_octet_regexp_cases::run(language.language);

  {
    namespace ast = kirikiritjs::ast;
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "new factory(1)(...);");
    const auto* root = r.valueAs<ast::Program>();
    const auto* stmt = root && root->body.size() == 1
                           ? cursiv::ast_cast<ast::ExprStmt>(root->body[0])
                           : nullptr;
    const auto* ctor =
        stmt && stmt->expressions.size() == 1
            ? cursiv::ast_cast<ast::NewExpr>(stmt->expressions[0])
            : nullptr;
    const auto* call =
        ctor ? cursiv::ast_cast<ast::CallExpr>(ctor->callee) : nullptr;

    REQUIRE(ctor);
    REQUIRE(ctor->spreadArgs);
    CHECK(ctor->args.empty());
    REQUIRE(call);
    REQUIRE(!call->spreadArgs);
    CHECK(call->args.size() == 1);
  }
  {
    // Every step of a `new` belongs to its callee, up to the last call.
    namespace ast = kirikiritjs::ast;
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "-new a.b(1)[2](,3*) != new this();");
    const auto* root = r.valueAs<ast::Program>();
    const auto* stmt = root && root->body.size() == 1
                           ? cursiv::ast_cast<ast::ExprStmt>(root->body[0])
                           : nullptr;
    const auto* test =
        stmt ? cursiv::ast_cast<ast::BinaryExpr>(stmt->expressions[0])
             : nullptr;
    const auto* minus =
        test ? cursiv::ast_cast<ast::UnaryExpr>(test->left) : nullptr;
    const auto* ctor =
        minus ? cursiv::ast_cast<ast::NewExpr>(minus->operand) : nullptr;
    REQUIRE(ctor && ctor->args.size() == 2);
    CHECK(!ctor->spreadArgs && !ctor->args[0]->value && ctor->args[1]->star);
    CHECK(r.cst().text(ctor->cstNodeId) == "new a.b(1)[2](,3*)");
    CHECK(r.cst().text(ctor->callee->cstNodeId) == "a.b(1)[2]");
    const auto* item = cursiv::ast_cast<ast::MemberExpr>(ctor->callee);
    REQUIRE(item && item->computed);
    const auto* call = cursiv::ast_cast<ast::CallExpr>(item->object);
    CHECK(call && call->args.size() == 1);
    const auto* plain = cursiv::ast_cast<ast::NewExpr>(test->right);
    CHECK(plain && plain->args.empty() &&
          cursiv::ast_cast<ast::ThisExpr>(plain->callee));
  }
  for (const auto source :
       {"var x:int=1; function f(a:real=2,rest:string*):void{return;} ",
        "try f(); catch(e) g();",
        "property p{getter:int{return 1;} setter(v:int){x=v;}}", "var ́wide=1;",
        "var v=global; var n=NaN; var i=Infinity;", "#! /usr/bin/tjs\nvar x=1;",
        "var x=$65;", "var d=%[x:1,];", "var d=%[,];",
        "switch(x){var y=1;case 1:y=2;}", "var x=(int)-a;",
        "var x=0x.8p2; var y=0b1.p+ 2; var z=1e+ 3;"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source :
       {"var if=1;", "var property=1;", "function getter(){}", "var $name=1;",
        "var \\u0061=1;", "var x=0o12;", "var x=1p2;", "var x=a if b;",
        "new f;", "new f() incontextof c;", "new f().value;", "new f()++;",
        "new new f()();", "var d=%[,,];"}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "a <-> b = c; -f incontextof x incontextof y; a instanceof b * c; var "
        "x=$65; var g=global;");
    const auto* root = r.valueAs<kirikiritjs::ast::Program>();
    namespace a = kirikiritjs::ast;
    const auto expr = [&](unsigned i) -> const a::Expr* {
      const auto* s = root && root->body.size() > i
                          ? cursiv::ast_cast<a::ExprStmt>(root->body[i])
                          : nullptr;
      return s && s->expressions.size() == 1 ? s->expressions[0] : nullptr;
    };
    const auto* swap = cursiv::ast_cast<a::AssignExpr>(expr(0));
    const auto* unary = cursiv::ast_cast<a::UnaryExpr>(expr(1));
    const auto* context =
        unary ? cursiv::ast_cast<a::BinaryExpr>(unary->operand) : nullptr;
    const auto* mul = cursiv::ast_cast<a::BinaryExpr>(expr(2));
    bool dollar = false, global = false;
    for (const auto* n : r.nodes()) {
      dollar |= cursiv::ast_cast<a::CharFromCodeExpr>(n) != nullptr;
      global |= cursiv::ast_cast<a::GlobalExpr>(n) != nullptr;
    }

    REQUIRE(swap);
    CHECK(swap->op == "<->");
    REQUIRE(cursiv::ast_cast<a::AssignExpr>(swap->value));
    REQUIRE(context);
    CHECK(context->op == "incontextof");
    REQUIRE(cursiv::ast_cast<a::BinaryExpr>(context->right));
    REQUIRE(mul);
    CHECK(mul->op == "*");
    REQUIRE(cursiv::ast_cast<a::BinaryExpr>(mul->left));
    REQUIRE(dollar);
    CHECK(global);
  }
  // A line comment reads any bytes, UTF-8 or not, up to a line end. A NUL ends
  // it too, and is no token.
  const std::string nul(1, '\0');
  for (const std::string comment :
       {"//", "// \u8868\u793a \u2028\u0085 //", "//\xE2\x80 \xFF\xC3"})
    for (const std::string& end : {std::string("\n"), std::string("\r"),
                                   std::string("\r\n"), std::string(), nul}) {
      const std::string source = "a;" + comment + end + "b;";
      const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
      std::string read;
      for (cursiv::NodeId id = 0; id < r.cst().size(); ++id)
        if (r.cst()[id].isHidden()) read += r.cst().text(id);
      CHECK(read == (end.empty() ? comment + "b;" : comment));
      const auto* root = r.valueAs<kirikiritjs::ast::Program>();
      CHECK(root && root->body.size() == (end.empty() ? 1u : 2u));
      CHECK(r.diagnostics.empty() == (end != nul));
    }
  for (const auto source :
       {"function f(a*,b){}", "var f=function(a*,b){};", "property p{}",
        "property p{getter{} getter{}}", "property p{setter(v=1){}}"}) {
    const auto r = cursiv::test::validationHelper(language.language, source);
    CHECK(!r.diagnostics.empty());
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "var x=%[,bare:1,dynamic,2,];");
    unsigned fixed = 0, dynamic = 0;
    for (const auto* n : r.nodes())
      if (const auto* p = cursiv::ast_cast<kirikiritjs::ast::Prop>(n)) {
        fixed += p->identifierKey;
        dynamic += !p->identifierKey;
      }

    CHECK(fixed == 1);
    CHECK(dynamic == 1);
  }
  bool readback_done = false;
  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    REQUIRE(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<kirikiritjs::ast::Program>();
    REQUIRE(root != nullptr);

    const auto& program = *root;
    if (path.filename() == "test_class.tjs") {
      readback_done = true;
      bool sawFunctionDecl = false;
      bool sawClassDecl = false;
      for (const kirikiritjs::ast::Stmt* const stmt : program.body) {
        if (stmt == nullptr) continue;
        if (stmt->type ==
            &cursiv::kAstTypeTag<kirikiritjs::ast::FunctionDecl>) {
          const auto& fn =
              *static_cast<const kirikiritjs::ast::FunctionDecl*>(stmt);
          if (!fn.name.empty()) sawFunctionDecl = true;
        }
        if (stmt->type == &cursiv::kAstTypeTag<kirikiritjs::ast::ClassDecl>) {
          const auto& cls =
              *static_cast<const kirikiritjs::ast::ClassDecl*>(stmt);
          if (!cls.name.empty()) sawClassDecl = true;
        }
      }
      REQUIRE(sawFunctionDecl);
      REQUIRE(sawClassDecl);
    }
  }
  REQUIRE(readback_done);

  // Two precedence findings from TJS2's own documentation,
  // not visible from a structural parse-clean check alone.
  {
    const std::string text = "a = b = c;";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto& program =
        *static_cast<const kirikiritjs::ast::Program*>(result.value);
    const auto& stmt =
        *static_cast<const kirikiritjs::ast::ExprStmt*>(program.body[0]);
    const cursiv::AstNode* const outer = stmt.expressions[0];
    REQUIRE(outer->type == &cursiv::kAstTypeTag<kirikiritjs::ast::AssignExpr>);
    const auto& outerAssign =
        *static_cast<const kirikiritjs::ast::AssignExpr*>(outer);
    REQUIRE(outerAssign.value->type ==
            &cursiv::kAstTypeTag<kirikiritjs::ast::AssignExpr>);
    const auto& innerAssign =
        *static_cast<const kirikiritjs::ast::AssignExpr*>(outerAssign.value);
    const auto& innerTarget =
        *static_cast<const kirikiritjs::ast::Ident*>(innerAssign.target);
    CHECK(innerTarget.name == "b");
  }
  {
    const std::string text = "w = (int) a + 1;";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto& program =
        *static_cast<const kirikiritjs::ast::Program*>(result.value);
    const auto& stmt =
        *static_cast<const kirikiritjs::ast::ExprStmt*>(program.body[0]);
    const auto& assign =
        *static_cast<const kirikiritjs::ast::AssignExpr*>(stmt.expressions[0]);
    REQUIRE(assign.value->type ==
            &cursiv::kAstTypeTag<kirikiritjs::ast::BinaryExpr>);
    const auto& plus =
        *static_cast<const kirikiritjs::ast::BinaryExpr*>(assign.value);
    REQUIRE(plus.left->type ==
            &cursiv::kAstTypeTag<kirikiritjs::ast::TypeConvertExpr>);
    const auto& cast =
        *static_cast<const kirikiritjs::ast::TypeConvertExpr*>(plus.left);
    CHECK(cast.operand->type == &cursiv::kAstTypeTag<kirikiritjs::ast::Ident>);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("kirikiritjs_grammar_test");
}
