

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "rcs/CoreServices.hpp"
#include "rcs/ast.hpp"
// The grammar's end to end check: every sample under tests/ and example/
// parses clean, with no recovery and no diagnostics, and builds a File root; a
// dedicated check on full.rcs reads the fields back, since a converter that
// refuses (out of range, unparsable) would still leave recovered() false and
// the root type right.

#include <filesystem>
#include <string>

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<rcs::RcsCoreServices, rcs::RcsSharedCoreServices,
                             rcs::install_core_module>();
  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "head;\naccess;\nsymbols;\nlocks user:1.1;\ndesc\n@@\n");
  }
  {
    const auto r = language.language.parser->parse(
        "head; access; symbols; desc @@", cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  {
    const std::string compact =
        "head1.1;access;symbols;locks;"
        "1.1 date2026.01.01.00.00.00;authorbob;stateExp;branches;next;"
        "desc@@1.1 log@@text@@\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, compact);
    const auto* file = result.valueAs<rcs::ast::File>();

    REQUIRE(file);
    REQUIRE(file->admin);
    CHECK(file->admin->head == "1.1");
    REQUIRE(file->deltas.size() == 1);
    CHECK(file->deltas[0]->author == "bob");
    CHECK(file->deltas[0]->state == "Exp");
    REQUIRE(file->deltatexts.size() == 1);
    REQUIRE(file->deltatexts[0]->hasText);
    for (unsigned kind = 0; kind < 3; ++kind) {
      std::string source = compact;
      if (kind == 0)
        source.erase(source.find("1.1 date") + 3, 1);
      else if (kind == 1)
        source.insert(source.find("bob") + 1, 1, '\x01');
      else
        source.insert(source.find("access") + 6, " user\x7f");
      const auto invalid =
          language.language.parser->parse(source, cursiv::kNoCancel);
      CHECK(!invalid.accepted || invalid.cst().recovered() ||
            !invalid.diagnostics.empty());
    }
  }
}

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;

  const auto language =
      cursiv::createLanguage<rcs::RcsCoreServices, rcs::RcsSharedCoreServices,
                             rcs::install_core_module>();

  int count = 0;
  for (const char* dir : {CURSIV_TEST_DIR, CURSIV_EXAMPLE_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".rcs")
        continue;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<rcs::ast::File>();
      REQUIRE(root != nullptr);
      ++count;
    }
  }
  REQUIRE(count != 0);

  // full.rcs exercises every field: read them back to prove the STRING
  // converter unescapes `@@` and the record shape holds together.
  const std::string text =
      cursiv::test::readFile((fs::path(CURSIV_TEST_DIR) / "full.rcs").string());
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto* const file = result.valueAs<rcs::ast::File>();
  REQUIRE(file != nullptr);

  const rcs::ast::Admin* const admin = file->admin;
  REQUIRE(admin != nullptr);
  CHECK(admin->head == "1.3");
  REQUIRE(admin->branch.has_value());
  CHECK(*admin->branch == "1.1.1");
  REQUIRE(admin->access.size() == 2);
  CHECK(admin->access[0] == "joe");
  CHECK(admin->access[1] == "mary");
  REQUIRE(admin->symbols.size() == 2);
  CHECK(admin->symbols[0]->name == "release-2_0");
  CHECK(admin->symbols[0]->revision == "1.3");
  CHECK(admin->symbols[1]->name == "release-1_0");
  CHECK(admin->symbols[1]->revision == "1.1");
  REQUIRE(admin->locks.size() == 2);
  REQUIRE(admin->strict);
  REQUIRE(admin->comment.has_value());
  CHECK(*admin->comment == "# ");
  REQUIRE(admin->expand.has_value());
  CHECK(*admin->expand == "o");
  REQUIRE(admin->newphrases.size() == 2);
  REQUIRE(admin->newphrases[0]->words.size() == 2);
  CHECK(admin->newphrases[0]->words[0] == "vendor-tag");
  CHECK(admin->newphrases[0]->words[1] == "SUN");

  REQUIRE(file->deltas.size() == 3);
  const rcs::ast::Delta& d13 = *file->deltas[0];
  CHECK(d13.revision == "1.3");
  CHECK(d13.author == "joe");
  CHECK(d13.state == "Exp");
  CHECK(d13.branches.empty());
  REQUIRE(d13.next.has_value());
  CHECK(*d13.next == "1.2");
  const rcs::ast::Delta& d12 = *file->deltas[1];
  REQUIRE(d12.branches.size() == 1);
  CHECK(d12.branches[0] == "1.1.1.1");
  REQUIRE(d12.newphrases.size() == 1);
  CHECK(d12.newphrases[0]->words[0] == "merge-source");
  const rcs::ast::Delta& d11 = *file->deltas[2];
  REQUIRE(!d11.next.has_value());

  REQUIRE(!file->desc.empty());

  REQUIRE(file->deltatexts.size() == 3);
  const rcs::ast::DeltaText& t13 = *file->deltatexts[0];
  CHECK(t13.log == "Fixed the off-by-one bug in the @ handler.");
  REQUIRE(t13.newphrases.size() == 1);
  CHECK(t13.newphrases[0]->words[0] == "review-status");
  CHECK(t13.text.find("return 0;") != std::string_view::npos);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("rcs_grammar_test");
}
