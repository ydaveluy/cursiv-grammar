#include <algorithm>
#include <unordered_set>

#include "NumberView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "number_cases.hpp"
#include "protobuf/CoreServices.hpp"
#include "protobuf/generated/Protobuf/Module.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<protobuf::ProtobufCoreServices,
                             protobuf::ProtobufSharedCoreServices,
                             protobuf::install_core_module>();
  const auto factory = protobuf::generated::Protobuf::createParser();
  unsigned natives = 0;
  for (const auto& c : cases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/numbers/" + c.file);
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(r.cst().text() == source);
    J::Array numbers;
    std::vector<std::string_view> raw;
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto capture = [&](std::string_view s) {
      if (s.data() < source.data() ||
          s.data() + s.size() > source.data() + source.size() || s.empty())
        owned = false;
      raw.push_back(s);
    };
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      append_numbers(n, numbers);
      if (auto* p = cursiv::ast_cast<protobuf::ast::Field>(&n))
        capture(p->number);
      if (auto* p = cursiv::ast_cast<protobuf::ast::OneofField>(&n))
        capture(p->number);
      if (auto* p = cursiv::ast_cast<protobuf::ast::MapField>(&n))
        capture(p->number);
      if (auto* p = cursiv::ast_cast<protobuf::ast::EnumField>(&n))
        capture(p->value);
      if (auto* p = cursiv::ast_cast<protobuf::ast::ReservedRange>(&n)) {
        capture(p->from);
        if (p->to) capture(*p->to);
      }
      if (auto* p = cursiv::ast_cast<protobuf::ast::NumberLiteral>(&n))
        capture(p->text);
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *r.value);
    REQUIRE(owned);
    REQUIRE(seen.size() == r.nodes().size());
    std::sort(raw.begin(), raw.end(),
              [](auto a, auto b) { return a.data() < b.data(); });
    CHECK(raw == c.raw);
    if (!c.native.empty()) {
      ++natives;
      CHECK(J(numbers) == J::parse(c.native));
    }
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    bool found = c.code.empty() && validation.diagnostics.empty();
    for (auto& d : validation.diagnostics) {
      if (d.code && d.code->isString() && d.code->string() == c.code) {
        found = true;
        auto text = std::string_view(source).substr(
            d.range.begin, d.range.end - d.range.begin);
        REQUIRE(std::find(raw.begin(), raw.end(), text) != raw.end());
      }
    }
    REQUIRE(found);
    const auto second = cursiv::test::expectCleanParse(*factory, source);

    CHECK(second.cst().text() == source);
  }

  CHECK(natives == 28);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("protobuf_number_test");
}
