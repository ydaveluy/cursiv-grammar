#include "audit_regressions.hpp"
// The grammar end to end: every document under example/ and tests/ parses
// clean (recovered() false, no diagnostics, the right root type), and a few
// real field values come back out of one document's AST.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "xpath/CoreServices.hpp"
#include "xpath/ast.hpp"

namespace {

namespace fs = std::filesystem;

void the_examples_parse() {
  const auto language = cursiv::createLanguage<xpath::XpathCoreServices,
                                               xpath::XpathSharedCoreServices,
                                               xpath::install_core_module>();

  std::vector<fs::path> docs;
  // `features.xpath` lives beside this test, not in the corpus: it is
  // written here for the constructs the corpus never reaches.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".xpath")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path readback_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, doc.filename().string());

    const auto* const root = result.valueAs<xpath::ast::Document>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "expressions_028.xpath") readback_doc = doc;
  }

  REQUIRE(!readback_doc.empty());

  // Read a few real field values out of one document's AST: a converter or a
  // guard that silently misfires would still leave `recovered()` false and
  // the root type right, so only reading the fields back catches it.
  const std::string text = cursiv::test::readFile(readback_doc.string());
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto& doc = *static_cast<const xpath::ast::Document*>(result.value);
  REQUIRE(!doc.expressions.empty());

  bool found_arrow = false;
  bool found_treat = false;
  // Each top-level entry is `expr;`, and `expr` always builds a
  // SequenceExpr (even for one item), so the interesting node is inside it.
  for (const xpath::ast::Expr* const stmt : doc.expressions) {
    if (stmt->type != &cursiv::kAstTypeTag<xpath::ast::SequenceExpr>) continue;
    for (const xpath::ast::Expr* const expr :
         static_cast<const xpath::ast::SequenceExpr*>(stmt)->items) {
      if (expr->type == &cursiv::kAstTypeTag<xpath::ast::ArrowExpr>)
        found_arrow = true;
      if (expr->type->derivesFrom(&cursiv::kAstTypeTag<xpath::ast::TreatExpr>))
        found_treat = true;
    }
  }
  REQUIRE(found_arrow);
  REQUIRE(found_treat);

  // `text()` must read as a kind test, not a call to a function named
  // "text": ReservedFunctionName in the grammar exists for exactly this.
  {
    const std::string kt = "text();";
    const cursiv::ParseResult ktResult =
        cursiv::test::expectCleanParse(*language.language.parser, kt);

    const auto& ktDoc =
        *static_cast<const xpath::ast::Document*>(ktResult.value);
    REQUIRE(ktDoc.expressions.size() == 1);
    REQUIRE(ktDoc.expressions[0]->type ==
            &cursiv::kAstTypeTag<xpath::ast::SequenceExpr>);
    const auto& seq =
        *static_cast<const xpath::ast::SequenceExpr*>(ktDoc.expressions[0]);
    REQUIRE(seq.items.size() == 1);
    CHECK(seq.items[0]->type == &cursiv::kAstTypeTag<xpath::ast::AxisStep>);
  }

  for (const std::string& source :
       {std::string("\"\xe6\"", 3), std::string("'\x80'", 3),
        std::string("Q{u\xc3}x"), std::string("1(: outer (: \xc3 :) :) +2")}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const auto source : {"\"é😀\"", "Q{urn:é}名", "1(: é (: 😀 :) :)+2"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("xpath_grammar_test");
}
