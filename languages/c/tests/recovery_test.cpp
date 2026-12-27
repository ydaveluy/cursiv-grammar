#include <string>

#include "c/ast.hpp"
#include "c/generated/C/Module.hpp"
#include "cursiv/Check.hpp"

namespace {

void the_examples_parse() {
  const auto parser = c::generated::C::createParser();
  const auto missing =
      parser->parse("int bad = ; int good;", cursiv::kNoCancel);
  const auto* unit = missing.valueAs<c::ast::TranslationUnit>();
  const auto* last = unit && unit->items.size() == 2 ? unit->items[1] : nullptr;
  CHECK(missing.accepted && last &&
        missing.cst().text(last->cstNodeId) == "int good;");
  CHECK(missing.diagnostics.size() == 1 &&
        missing.diagnostics.front().kind == cursiv::DiagnosticKind::Inserted);

  const auto malformed =
      parser->parse("enum{{c t)(e*)t o*o t>w;t(", cursiv::kNoCancel);
  CHECK(malformed.cst().recovered());
  for (const auto& d : malformed.diagnostics)
    CHECK(d.begin <= d.end && d.end <= malformed.cst().text().size());

  // A header or a bound cut before its end leaves the next declaration alone.
  for (const auto* source :
       {"int f(int a, int b\nvoid g();",
        "int f(int a, int b\nint g(void) { return 1; }", "int x[3\nint y;"}) {
    const auto cut = parser->parse(source, cursiv::kNoCancel);
    const auto* items = cut.valueAs<c::ast::TranslationUnit>();
    CHECK(cut.accepted && items && items->items.size() == 2 &&
          cut.diagnostics.size() == 1);
  }

  // A string out of place is one error, whatever it holds.
  const auto stray =
      parser->parse("struct S {\n  int a;\n  \"x } y } z\" int b;\n};\nint d;",
                    cursiv::kNoCancel);
  CHECK(stray.accepted && stray.diagnostics.size() == 1);

  const std::string comment =
      "int f() { int x; /* " + std::string(200'000, 'a');
  const auto open = parser->parse(comment, cursiv::kNoCancel);
  CHECK(open.accepted && open.valueAs<c::ast::TranslationUnit>());
  CHECK(open.diagnostics.size() == 1 &&
        open.diagnostics.front().kind == cursiv::DiagnosticKind::Replaced &&
        open.diagnostics.front().begin == comment.find("/*"));
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("c_recovery_test");
}
