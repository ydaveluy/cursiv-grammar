

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_followup.hpp"
#include "native_regressions.hpp"
#include "objc/CoreServices.hpp"
#include "objc/ast.hpp"
#include "resume_regressions.hpp"
// The smoke test of the language: parse every file under example/, the way a
// workspace would build one.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"

static void audit_regression() {
  const auto language = cursiv::createLanguage<objc::ObjcCoreServices,
                                               objc::ObjcSharedCoreServices,
                                               objc::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "int f(int);");

    const auto* unit = r.valueAs<objc::ast::TranslationUnit>();
    const auto* declaration =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<objc::ast::Declaration>(unit->items[0])
            : nullptr;
    const auto* declarator = declaration && declaration->declarators.size() == 1
                                 ? declaration->declarators[0]->declarator
                                 : nullptr;
    const auto* function = declarator && declarator->suffixes.size() == 1
                               ? cursiv::ast_cast<objc::ast::FunctionSuffix>(
                                     declarator->suffixes[0])
                               : nullptr;
    REQUIRE(declarator);
    CHECK(declarator->name == "f");
    REQUIRE(function);
    REQUIRE(function->params.size() == 1);
    REQUIRE(function->params[0]->specifiers);
    CHECK(!function->params[0]->declarator);
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "IBOutlet IBOutletCollection(View) IBOutlet id views;"
        "void f(int a[const static volatile 4]);");
    const objc::ast::Specifiers* outlets = nullptr;
    const objc::ast::ArraySuffix* array = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* n = cursiv::ast_cast<objc::ast::Specifiers>(node);
          n && !n->ibOutlets.empty())
        outlets = n;
      if (const auto* n = cursiv::ast_cast<objc::ast::ArraySuffix>(node))
        array = n;
    }

    REQUIRE(outlets);
    REQUIRE(outlets->ibOutlets.size() == 2);
    REQUIRE(outlets->ibOutlet());
    REQUIRE(outlets->ibOutletCollection());
    REQUIRE(outlets->ibOutletCollectionTypes.size() == 1);
    CHECK(outlets->ibOutletCollectionTypes[0] == "View");
    REQUIRE(array);
    REQUIRE(array->isStatic);
    CHECK(array->qualifiers.size() == 2);
  }
}

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.path().extension() == ".m") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language = cursiv::createLanguage<objc::ObjcCoreServices,
                                               objc::ObjcSharedCoreServices,
                                               objc::install_core_module>();

  objc_native::run(language.language);
  objc_resume::run(language.language);
  objc_followup::run(language.language);

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<objc::ast::TranslationUnit>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("objc_grammar_test");
}
