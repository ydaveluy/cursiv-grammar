#include <string>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "recfile/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<recfile::RecfileCoreServices,
                             recfile::RecfileSharedCoreServices,
                             recfile::install_core_module>();
  unsigned native = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = cursiv::ast_cast<recfile::ast::Document>(result.value);
    REQUIRE(doc);

    CHECK(result.cst().text() == source);
    if (!c.native.empty()) {
      ++native;
      CHECK(sets_view(*doc) == cursiv::JsonValue::parse(c.native));
    }
    auto checkLine = [&](const recfile::ast::Line& line) {
      if (const auto* field = cursiv::ast_cast<recfile::ast::Field>(&line)) {
        std::string spelling =
            std::string(field->indentation) + std::string(field->key) + ":";
        for (const auto* part : field->parts) {
          std::string raw = part->join == recfile::ast::Join::newline  ? "\n+"
                            : part->join == recfile::ast::Join::splice ? "\\\n"
                                                                       : "";
          raw += part->text;
          if (raw != result.cst().text(part->cstNodeId)) return false;
          spelling += raw;
        }
        if (field->terminated) spelling += '\n';
        return spelling == result.cst().text(field->cstNodeId);
      }
      if (const auto* comment =
              cursiv::ast_cast<recfile::ast::Comment>(&line)) {
        std::string spelling = std::string(comment->indentation) + "#";
        for (std::size_t i = 0; i < comment->lines.size(); ++i) {
          if (i) spelling += "\n#";
          spelling += comment->lines[i];
        }
        auto raw = result.cst().text(comment->cstNodeId);
        if (raw.ends_with('\n')) raw.remove_suffix(1);
        return raw == spelling;
      }
      if (const auto* invalid =
              cursiv::ast_cast<recfile::ast::RawLine>(&line)) {
        auto raw = result.cst().text(invalid->cstNodeId);
        if (raw.ends_with('\n')) raw.remove_suffix(1);
        return raw == invalid->text;
      }
      return false;
    };
    for (const auto& entry : doc->entries) {
      if (const auto* record = std::get_if<recfile::ast::Record*>(&entry);
          record && *record) {
        REQUIRE(!(*record)->lines.empty());
        REQUIRE(cursiv::ast_cast<recfile::ast::Field>((*record)->lines[0]));
        for (const auto* line : (*record)->lines) CHECK(checkLine(*line));
      } else if (const auto* comment =
                     std::get_if<recfile::ast::Comment*>(&entry);
                 comment && *comment) {
        REQUIRE(checkLine(**comment));
      } else if (const auto* raw = std::get_if<recfile::ast::RawLine*>(&entry);
                 raw && *raw) {
        REQUIRE(checkLine(**raw));
      } else {
        CHECK(!"entry kind");
        return;
      }
    }
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(validation.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    REQUIRE(c.error.empty() ||
            (validation.diagnostics[0].code == c.error &&
             validation.diagnostics[0].range.begin <
                 validation.diagnostics[0].range.end &&
             validation.diagnostics[0].range.end <= source.size()));
    bool owned = doc->parent == nullptr;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *doc);
    REQUIRE(owned);
    CHECK(seen.size() == result.nodes().size());
  }

  CHECK(native == 34);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("recfile_native_test");
}
