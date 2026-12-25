// Parses every corpus document plus the hand-written ones under example/,
// then reads a few field values back to pin the converters and the STRING
// terminal (its class includes a space, so a description spans words).

#include <cstdint>
#include <string>
#include <string_view>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "native_followup_cases.hpp"
#include "tinymud/CoreServices.hpp"
#include "tinymud/ast.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  return node != nullptr && node->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(node)
             : nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<tinymud::TinymudCoreServices,
                             tinymud::TinymudSharedCoreServices,
                             tinymud::install_core_module>();
  tinymud_native_followup::run(language);

  for (const char* path :
       {CURSIV_EXAMPLE1, CURSIV_LIGHTHOUSE, CURSIV_ADMIN, CURSIV_ACTIONS}) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<tinymud::ast::Session>();
    CHECK(root != nullptr);
  }

  // example1: the four lines Igor's own transcript declares.
  {
    const std::string text = cursiv::test::readFile(CURSIV_EXAMPLE1);
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& session = *result.valueAs<tinymud::ast::Session>();
    REQUIRE(session.lines.size() == 4);

    const auto* desc = as<tinymud::ast::DescribeCommand>(session.lines[0]);
    REQUIRE(desc != nullptr);
    CHECK(desc->object == "me");
    CHECK(desc->description ==
          "Igor is a ferret with an evil glint in his eye.");

    const auto* lock = as<tinymud::ast::LockCommand>(session.lines[1]);
    REQUIRE(lock != nullptr);
    CHECK(lock->object == "me");
    CHECK(lock->key == "me");

    const auto* okfail = as<tinymud::ast::OfailCommand>(session.lines[3]);
    REQUIRE(okfail != nullptr);
    CHECK(okfail->message == "howls in pain as Igor bites them.");
  }

  // admin: a numeric converter, a variant target, a negated flag.
  {
    const std::string text = cursiv::test::readFile(CURSIV_ADMIN);
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& session = *result.valueAs<tinymud::ast::Session>();

    const auto* create = as<tinymud::ast::CreateCommand>(session.lines[2]);
    REQUIRE(create != nullptr);
    REQUIRE(create->cost.has_value());
    CHECK(*create->cost == 10);

    bool sawNumber = false, sawText = false;
    for (const tinymud::ast::Line* line : session.lines) {
      const auto* link = as<tinymud::ast::LinkCommand>(line);
      if (link == nullptr) continue;
      if (std::holds_alternative<std::int64_t>(link->target)) sawNumber = true;
      if (std::holds_alternative<std::string>(link->target)) sawText = true;
    }
    REQUIRE(sawNumber);
    REQUIRE(sawText);

    bool sawNegate = false;
    for (const tinymud::ast::Line* line : session.lines) {
      const auto* set = as<tinymud::ast::SetCommand>(line);
      if (set != nullptr && set->negate) sawNegate = true;
    }
    CHECK(sawNegate);
  }

  // The native network input layer drops an empty line without queuing a
  // command.
  {
    const std::string text = cursiv::test::readFile(CURSIV_NEGATIVE_BLANK_LINE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* session = result.valueAs<tinymud::ast::Session>();

    REQUIRE(session);
    CHECK(session->lines.size() == 2);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("tinymud_grammar_test");
}
