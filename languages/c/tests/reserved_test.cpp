// A reserved word is never a declarator's name. Anywhere else a state that
// reads names alone reads it as one, and the validator refuses it there,
// leaving keywords, strings and comments alone.

#include <string>
#include <string_view>

#include "c/CoreServices.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/validation/Diagnostic.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace {

// The error diagnostics a document ends the build with: the parse's and the
// validator's alike.
std::size_t errors(std::string_view text) {
  static const auto language =
      cursiv::createLanguage<c::CCoreServices, c::CSharedCoreServices,
                             c::install_core_module>();
  static unsigned n = 0;
  auto document = language.shared->documentFactory->fromString(
      std::string(text), "file:///reserved" + std::to_string(n++) + ".c",
      cursiv::kNoCancel);
  cursiv::Document* const raw = document.get();
  language.shared->documents->addDocument(std::move(document));
  cursiv::Document* const set[] = {raw};
  language.shared->documentBuilder->build(set, cursiv::kNoCancel);
  std::size_t count = 0;
  for (const cursiv::Diagnostic& d : raw->diagnostics)
    if (d.severity == cursiv::DiagnosticSeverity::Error) ++count;
  return count;
}

void expect(std::string_view text, std::size_t want) {
  const std::size_t got = errors(text);
  CHECK(got == want);
}

// Refused by the grammar: how many errors the repair adds is its own.
void expect_refused(std::string_view text) { CHECK(errors(text) != 0); }

void the_sample_parses() {
  expect("int x;\n", 0);
  expect("typedef int T;\nT y;\n", 0);
  expect("int main(void) { return sizeof(int); }\n", 0);
  expect("char *s = \"while\"; /* for */\n", 0);
  expect("int f(void);\nint g(void) { return f(); }\n", 0);
  expect("enum e { A };\nextern enum e f(void);\n", 0);
  expect("enum E : unsigned int { A };\n", 0);
  expect("enum E unsigned int { A };\n", 1);
  expect("__attribute__((const)) int f(void);\n", 0);
  expect("[[gnu::const]] int f(void);\n", 0);
  expect("[[v::tokens(const, return, if)]] int n;\n", 0);
  expect("struct alignas { int value; };\n", 1);
  expect_refused("int while;\n");
  expect("struct if { int a; };\n", 1);
  expect("enum E { for };\n", 1);
  expect("enum F { const };\n", 1);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_sample_parses();
  return cursiv::test::report("c_reserved_test");
}
