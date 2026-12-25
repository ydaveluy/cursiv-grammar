#include <algorithm>
#include <array>
#include <iterator>
#include <unordered_set>

#include "DataView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "native_cases.hpp"
#include "ply/CoreServices.hpp"
#include "ply/generated/Ply/Module.hpp"
#include "resume_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<ply::PlyCoreServices, ply::PlySharedCoreServices,
                             ply::install_core_module>();
  const auto factory = ply::generated::Ply::createParser();
  unsigned natives = 0, diagnostics = 0;
  std::array<NativeCase, std::size(cases) + std::size(resumeCases)> allCases;
  std::copy_n(cases, std::size(cases), allCases.begin());
  std::copy_n(resumeCases, std::size(resumeCases),
              allCases.begin() + std::size(cases));
  for (const auto& c : allCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native/" + c.file);
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* d = r.valueAs<ply::ast::Document>();

    REQUIRE(d);

    CHECK(r.cst().text() == source);
    CHECK(d->body == std::string_view(source).substr(c.body));
    const auto captured = [&](std::string_view s) {
      return s.empty() ||
             (s.data() >= source.data() &&
              s.data() + s.size() <= source.data() + source.size() &&
              std::string_view(source.data() + (s.data() - source.data()),
                               s.size()) == s);
    };
    REQUIRE(captured(d->magic));
    REQUIRE(captured(d->endHeader));
    REQUIRE(captured(d->body));
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (n.cstNodeId >= r.cst().size()) {
        owned = false;
        return;
      }
      const auto& span = r.cst()[n.cstNodeId];
      owned &= span.begin <= span.end && span.end <= source.size();
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *d);
    REQUIRE(owned);
    REQUIRE(d->parent == nullptr);
    REQUIRE(seen.size() == r.nodes().size());
    for (auto* h : d->header) {
      if (auto* p = cursiv::ast_cast<ply::ast::Element>(h)) {
        REQUIRE(captured(p->name));
        REQUIRE(captured(p->count));
        REQUIRE(captured(p->extra));
      } else if (auto* p = cursiv::ast_cast<ply::ast::Property>(h)) {
        REQUIRE(captured(p->name));
        REQUIRE(captured(p->type));
        REQUIRE(captured(p->countType));
        REQUIRE(captured(p->extra));
      } else if (auto* p = cursiv::ast_cast<ply::ast::Format>(h)) {
        REQUIRE(captured(p->encoding));
        REQUIRE(captured(p->version));
        REQUIRE(captured(p->extra));
      } else if (auto* p = cursiv::ast_cast<ply::ast::Unknown>(h)) {
        REQUIRE(captured(p->keyword));
        REQUIRE(captured(p->text));
      } else if (auto* p = cursiv::ast_cast<ply::ast::Note>(h)) {
        REQUIRE(captured(p->kind));
        REQUIRE(captured(p->text));
      }
    }
    const auto data = ply::read_data(*d);
    if (!c.data.empty()) {
      ++natives;
      CHECK(project(data) == J::parse(c.data));
    }
    REQUIRE(c.metadata.empty() || metadata(data) == J::parse(c.metadata));
    CHECK(bool(data) == c.code.empty());
    for (const auto& e : data.elements) {
      for (const auto& row : e.records) {
        for (const auto& field : row.fields) {
          REQUIRE(captured(field.count));
          for (const auto& v : field.values) CHECK(captured(v.raw));
        }
      }
    }
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    bool found = c.code.empty() && validation.diagnostics.empty();
    for (const auto& issue : data.issues) {
      REQUIRE(captured(issue.raw));
      if (issue.raw.empty()) continue;
      bool located = false;
      for (const auto& diag : validation.diagnostics) {
        if (diag.code && diag.code->isString() &&
            diag.code->string() == issue.code &&
            diag.range.begin == std::size_t(issue.raw.data() - source.data()) &&
            diag.range.end == std::size_t(issue.raw.data() - source.data()) +
                                  issue.raw.size())
          located = true;
      }
      CHECK(located);
    }
    for (const auto& diag : validation.diagnostics)
      if (diag.code && diag.code->isString() && diag.code->string() == c.code) {
        found = true;
        ++diagnostics;
      }
    REQUIRE(found);
    const auto second = cursiv::test::expectCleanParse(*factory, source);
    const auto* other = second.valueAs<ply::ast::Document>();
    REQUIRE(other);

    CHECK(other->body == d->body);
    const auto again = ply::read_data(*other);
    CHECK(project(again) == project(data));
    CHECK(metadata(again) == metadata(data));
  }

  CHECK(natives == 65 + kResumeNativePositive &&
        diagnostics >= 28 + kResumeRuntimeControls);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ply_native_test");
}
