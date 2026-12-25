#include "audit_regressions.hpp"
#include "interpolation_cases.hpp"
#include "interpolation_targeted_cases.hpp"
#include "native_followup_cases.hpp"
// The smoke test of the language: every document in example/ parses clean
// (no repair, no diagnostic), and one of them is read back for the values
// its declarations actually hold -- a converter that silently drops or
// misreads a value would still pass a structural-only check.

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "v/CoreServices.hpp"
#include "v/ast.hpp"

namespace {

namespace fs = std::filesystem;

template <class T>
const T* as(const cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(n)
             : nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<v::VCoreServices, v::VSharedCoreServices,
                             v::install_core_module>();
  v_followup::run(language);
  v_interpolation::run(language.language);
  v_interpolation_targeted::run(language.language);

  std::vector<fs::path> samples;
  // `features.v` lives beside this test, not in the corpus: the one upstream
  // document is a hello world, so everything else is exercised from here.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : fs::directory_iterator(dir))
      if (entry.path().extension() == ".v") samples.push_back(entry.path());
  REQUIRE(!samples.empty());

  for (const fs::path& path : samples) {
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<v::ast::SourceFile>();
    CHECK(root != nullptr);
  }

  // helloworld.v, read back: `areas := [...]` then `for area in areas {...}`.
  const fs::path hello = fs::path(CURSIV_EXAMPLE_DIR) / "helloworld.v";
  const std::string text = cursiv::test::readFile(hello.string());
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto& file = *result.valueAs<v::ast::SourceFile>();
  REQUIRE(file.decls.size() == 1);

  const auto* const fn = as<v::ast::FunctionDecl>(file.decls[0]);
  REQUIRE(fn != nullptr);
  CHECK(fn->name == "main");
  REQUIRE(fn->body != nullptr);
  REQUIRE(fn->body->stmts.size() == 2);

  const auto* const areas = as<v::ast::VarDecl>(fn->body->stmts[0]);
  REQUIRE(areas != nullptr);
  REQUIRE(areas->names.size() == 1);
  CHECK(areas->names[0] == "areas");
  REQUIRE(areas->values.size() == 1);
  const auto* const list = as<v::ast::ArrayLit>(areas->values[0]);
  REQUIRE(list != nullptr);
  REQUIRE(list->elements.size() == 8);
  const auto* const first = as<v::ast::StringLit>(list->elements[0]);
  REQUIRE(first != nullptr);
  CHECK(first->text == "'game'");

  const auto* const loop = as<v::ast::ForStmt>(fn->body->stmts[1]);
  REQUIRE(loop != nullptr);
  REQUIRE(as<v::ast::Ident>(loop->inIterable));
  CHECK(as<v::ast::Ident>(loop->inIterable)->name == "areas");
  REQUIRE(loop->inTargets.size() == 1);
  const auto* const target = as<v::ast::Ident>(loop->inTargets[0]);
  REQUIRE(target != nullptr);
  CHECK(target->name == "area");
}

// Attributes, generic declarations and literals, `sizeof` and an `unsafe`
// block of statements.
void declarations_of_a_library() {
  const auto language =
      cursiv::createLanguage<v::VCoreServices, v::VSharedCoreServices,
                             v::install_core_module>();
  const auto& parser = *language.language.parser;
  const auto r =
      cursiv::test::expectCleanParse(parser,
                                     "@[deprecated: 'x'; inline\nunsafe]\n"
                                     "fn first[T](x &L[T]) {\n"
                                     "\ta := &m.L[T]{\n\t}\n"
                                     "\tn := sizeof([]int)\n"
                                     "\tunsafe {\n\t\t(*p) = n\n\t\tn++\n\t}\n"
                                     "\tif m.l[Max] {\n\t}\n"
                                     "}\n"
                                     "@[heap]\n"
                                     "struct L[T] {\n\ta T @[json: 'b']\n}\n");
  const auto* const root = r.valueAs<v::ast::SourceFile>();
  REQUIRE(root != nullptr && root->decls.size() == 2);
  const auto* const fn = as<v::ast::FunctionDecl>(root->decls[0]);
  REQUIRE(fn != nullptr && fn->attributes.size() == 3);
  CHECK(fn->attributes[0]->name == "deprecated" &&
        fn->attributes[0]->value == "'x'" &&
        fn->attributes[1]->name == "inline" &&
        fn->attributes[2]->name == "unsafe");
  CHECK(fn->typeParams.size() == 1 && fn->typeParams[0] == "T");
  REQUIRE(fn->body->stmts.size() == 4);
  const auto* const made = as<v::ast::VarDecl>(fn->body->stmts[0]);
  REQUIRE(made != nullptr && made->values.size() == 1);
  const auto* const address = as<v::ast::PrefixExpr>(made->values[0]);
  REQUIRE(address != nullptr && address->op == "&");
  const auto* const literal = as<v::ast::CompositeLit>(address->operand);
  REQUIRE(literal != nullptr);
  const auto* const generic = as<v::ast::GenericType>(literal->type);
  REQUIRE(generic != nullptr && generic->args.size() == 1);
  const auto* const base = as<v::ast::QualifiedType>(generic->base);
  CHECK(base != nullptr && base->pkg == "m" && base->name == "L");
  const auto* const size = as<v::ast::VarDecl>(fn->body->stmts[1]);
  REQUIRE(size != nullptr && size->values.size() == 1);
  const auto* const of = as<v::ast::SizeofExpr>(size->values[0]);
  CHECK(of != nullptr && of->type != nullptr && of->value == nullptr);
  const auto* const block = as<v::ast::UnsafeStmt>(fn->body->stmts[2]);
  CHECK(block != nullptr && block->body->stmts.size() == 2);
  const auto* const test = as<v::ast::IfStmt>(fn->body->stmts[3]);
  CHECK(test != nullptr && as<v::ast::IndexExpr>(test->cond) != nullptr);
  const auto* const type = as<v::ast::StructDecl>(root->decls[1]);
  REQUIRE(type != nullptr && type->fields.size() == 1);
  CHECK(type->typeParams.size() == 1 && type->attributes.size() == 1 &&
        type->fields[0]->attributes.size() == 1);

  for (const std::string_view refused :
       {"struct L[Foo] {\n}\n", "struct L[t] {\n}\n",
        "@[inline\n]\nfn f() {\n}\n", "@[inline] @[unsafe]\nfn f() {\n}\n",
        "fn f[T\n](a T) {\n}\n", "fn f() {\n\ta := sizeof([1, 2])\n}\n"})
    CHECK(!parser.parse(refused, cursiv::kNoCancel).diagnostics.empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  declarations_of_a_library();
  return cursiv::test::report("v_grammar_test");
}
