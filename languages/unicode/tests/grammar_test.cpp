#include "audit_regressions.hpp"
#include "native_regressions.hpp"
// The examples retain the cluster boundaries produced by ICU.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "graphemes/CoreServices.hpp"
#include "graphemes/ast.hpp"

namespace {

graphemes::GraphemesCoreServices& language() {
  static const auto lang =
      cursiv::createLanguage<graphemes::GraphemesCoreServices,
                             graphemes::GraphemesSharedCoreServices,
                             graphemes::install_core_module>();
  return lang.language;
}

// A clean parse: not recovered, no diagnostics -- a value converter that
// refuses leaves the root type right but the diagnostics list non-empty, so
// both are checked, not only `recovered()`.
cursiv::ParseResult parse_clean(const std::string& text, const char* label) {
  return cursiv::test::expectCleanParse(*language().parser, text, label);
}

graphemes::ast::Document* document(cursiv::ParseResult& r) {
  const cursiv::AstNode* const root = r.value;
  if (root == nullptr ||
      root->type != &cursiv::kAstTypeTag<graphemes::ast::Document>)
    return nullptr;
  return static_cast<graphemes::ast::Document*>(
      const_cast<cursiv::AstNode*>(root));
}

void ascii_example() {
  const std::string src = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/ascii.graphemes");
  cursiv::ParseResult r = parse_clean(src, "example/ascii.graphemes");
  graphemes::ast::Document* d = document(r);
  REQUIRE(d != nullptr);
  REQUIRE(d->clusters.size() == 6);
  const char* want[] = {"A", "B", "C", "D", "E", "\n"};
  for (int i = 0; i < 6; ++i)
    CHECK(d->clusters[i] != nullptr && d->clusters[i]->text == want[i]);
}

void emoji_example() {
  const std::string src = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/emoji.graphemes");
  cursiv::ParseResult r = parse_clean(src, "example/emoji.graphemes");
  graphemes::ast::Document* d = document(r);
  REQUIRE(d != nullptr);
  CHECK(d->clusters.size() == 50);

  int zwj_gender = 0, regional_flag = 0, tag_flag = 0;
  for (const graphemes::ast::GraphemeCluster* c : d->clusters) {
    if (c == nullptr) continue;
    if (c->text == "👮‍♀️") ++zwj_gender;  // base + ZWJ + gender + VS16
    if (c->text == "🇨🇨") ++regional_flag;          // two regional indicators
    if (c->text.size() == 28 && c->text.substr(0, 4) == "🏴")
      ++tag_flag;  // an `EmojiTagSequence`: base, six tag chars, terminator
  }
  CHECK(zwj_gender == 1);
  CHECK(regional_flag == 1);
  CHECK(tag_flag == 2);
}

void udhr_example() {
  const std::string src = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/udhr.graphemes");
  cursiv::ParseResult r = parse_clean(src, "example/udhr.graphemes");
  graphemes::ast::Document* d = document(r);
  REQUIRE(d != nullptr);
  CHECK(d->clusters.size() == 561);
}

void react_example() {
  const std::string src = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/thinking-in-react.graphemes");
  CHECK(!src.empty());
  parse_clean(src, "example/thinking-in-react.graphemes");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  native_regressions::run();
  ascii_example();
  emoji_example();
  udhr_example();
  react_example();
  return cursiv::test::report("graphemes_grammar_test");
}
