

#include "code_audit.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "newick/CoreServices.hpp"
#include "newick/LengthValue.hpp"
#include "newick/ast.hpp"
// Newick end to end: the tree accepted (and refused) at the CST, the AST a
// clade builds -- name, length, children -- and every corpus file in
// example/, parsed clean.

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/syntax-tree/CstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "newick/generated/Newick/Module.hpp"

namespace {

namespace ast = newick::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      newick::generated::Newick::createParser();
  return *p;
}

bool accepts(std::string_view text) {
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  return r.accepted && !r.cst().recovered();
}

void accepted_texts() {
  CHECK(accepts("A;"));        // a bare leaf, no enclosing parens
  CHECK(accepts(";"));         // the fully anonymous single leaf
  CHECK(accepts("A:1.5;"));    // a bare leaf with a length
  CHECK(accepts("(,,(,));"));  // anonymous leaves throughout
  CHECK(accepts("(A,B);"));
  CHECK(accepts("(A,B)C;"));
  CHECK(accepts("((A,B),C);"));
  CHECK(accepts(" \t\r\n (A,B) ; \r\n"));  // trivia around the whole text
}

void refused_texts() {
  CHECK(!accepts(""));          // no terminating ';' at all
  CHECK(!accepts("A"));         // missing the terminating ';'
  CHECK(!accepts("(A,B;"));     // unbalanced
  CHECK(!accepts("(A,B))C;"));  // unbalanced the other way
  CHECK(accepts("1A;"));        // labels may start with a digit
  CHECK(!accepts("A::1.5;"));   // one colon only
  CHECK(!accepts("(A B);"));    // siblings need a comma between them
}

void ast_shape() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), "(A:0.1,B:0.2,(C:0.3,D:0.4)E:0.5)F;");

  ast::Clade* const root = r.valueAs<ast::Forest>()->trees[0];
  REQUIRE(root != nullptr);
  // A tree adopts its clade: its record includes the `;`.
  CHECK(r.cst()[root->cstNodeId].begin == 0 &&
        r.cst()[root->cstNodeId].end == 34);
  CHECK(root->name == "F");
  CHECK(!root->length.has_value());
  REQUIRE(root->children.size() == 3);

  CHECK(root->children[0]->name == "A");
  CHECK(root->children[0]->length.has_value() &&
        newick::length_value(*root->children[0]->length) == 0.1);
  CHECK(root->children[0]->children.empty());
  CHECK(root->children[0]->parent == root);

  ast::Clade* const internal = root->children[2];
  CHECK(internal->name == "E");
  CHECK(internal->length.has_value() &&
        newick::length_value(*internal->length) == 0.5);
  CHECK(internal->children.size() == 2);
  CHECK(internal->children.size() == 2 && internal->children[0]->name == "C");
}

// The textbook Newick example: `(,)` is one comma, so two anonymous leaves.
void ast_anonymous_leaves() {
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(engine(), "(,,(,));");

  ast::Clade* const root = r.valueAs<ast::Forest>()->trees[0];
  REQUIRE(root != nullptr && root->children.size() == 3);
  CHECK(root->children[0]->name.empty() && root->children[0]->children.empty());
  CHECK(root->children[1]->name.empty());
  CHECK(root->children[2]->children.size() == 2);
  CHECK(root->children[2]->children.size() == 2 &&
        root->children[2]->children[0]->name.empty() &&
        root->children[2]->children[1]->name.empty());
}

// A file may hold several trees, one after the other.
void ast_several_trees() {
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(engine(), "(A,B)x;\n(C,(D,E))y;\n");

  const auto* const forest = r.valueAs<ast::Forest>();
  REQUIRE(forest != nullptr && forest->trees.size() == 2);
  CHECK(forest->trees[0]->name == "x");
  CHECK(forest->trees[1]->name == "y");
  CHECK(forest->trees[1]->children.size() == 2);
}

void corpus() {
  namespace fs = std::filesystem;
  int seen = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".nwk")
        continue;
      ++seen;
      const std::string path = entry.path().string();
      const std::string text = cursiv::test::readFile(path);
      const cursiv::ParseResult r =
          cursiv::test::expectCleanParse(engine(), text, path);

      CHECK(r.valueAs<ast::Forest>() != nullptr);
    }
  }
  CHECK(seen == 11);
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<newick::NewickCoreServices,
                                               newick::NewickSharedCoreServices,
                                               newick::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "('Homo sapiens':-1e-2,Pan_troglodytes[comment]);");

    const auto* c = r.valueAs<newick::ast::Forest>()->trees[0];
    REQUIRE(c);
    REQUIRE(c->children.size() == 2);
    CHECK(c->children[0]->name == "Homo sapiens");
    CHECK(c->children[1]->name == "Pan troglodytes");
    REQUIRE(c->children[0]->length);
    CHECK(newick::length_value(*c->children[0]->length) == -0.01);
  }
}

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  code_audit::run();
  accepted_texts();
  refused_texts();
  ast_shape();
  ast_anonymous_leaves();
  ast_several_trees();
  corpus();
  return cursiv::test::report("newick_grammar_test");
}
